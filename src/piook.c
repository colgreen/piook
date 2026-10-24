/**
 * @file piook.c
 * @brief Main program for piook OOK decoder.
 *
 * This is the main entry point for the piook application. It sets up GPIO
 * monitoring using libgpiod, processes command-line arguments, and runs
 * the event loop to decode OOK signals from a CliMET weather station.
 */

#include <stdlib.h>
#include <stdio.h>
#include <stdint.h>
#include <errno.h>
#include <limits.h>
#include <time.h>
#include <gpiod.h>
#include <unistd.h>
#include <signal.h>
#include <getopt.h>
#include <string.h>
#include "piook.h"

// The receiver generates thousands of edges per second even when idle. Batch
// userspace reads and provide enough kernel queueing to tolerate scheduler
// latency without losing the precise event timestamps used by the decoder.
#define EVENT_BUFFER_SIZE 64
#define KERNEL_EVENT_BUFFER_SIZE 256

/** GPIO pin number to monitor (kernel/BCM offset for gpiochip0) */
int g_pinNumber = 7;
/** Output filename for decoded weather data */
char* g_outputFilename;
/** GPIO chip name to use */
const char* g_chipName = "/dev/gpiochip0";
/** Verbose output flag */
int g_verbose = 0;

/** Global flag for graceful shutdown */
volatile sig_atomic_t g_keepRunning = 1;

/**
 * @brief Signal handler for graceful shutdown.
 *
 * Sets the global flag to stop the main event loop.
 *
 * @param signum Signal number (unused)
 */
void signalHandler(int signum)
{
    (void)signum; // Suppress unused parameter warning
    g_keepRunning = 0;
}

/**
 * @brief Main entry point for the piook application.
 *
 * Initializes GPIO monitoring, sets up event handling, and runs the main
 * event loop to process OOK signals from the weather station.
 *
 * @param argc Number of command-line arguments
 * @param argv Array of command-line argument strings
 * @return Exit status (0 on success, 1 on error)
 */
int main(int argc, char *argv[])
{
    struct gpiod_chip *chip = NULL;
    struct gpiod_line_settings *settings = NULL;
    struct gpiod_line_config *lineConfig = NULL;
    struct gpiod_request_config *requestConfig = NULL;
    struct gpiod_line_request *request = NULL;
    struct gpiod_edge_event_buffer *eventBuffer = NULL;
    char chipPath[PATH_MAX];
    unsigned int lineOffset;
    unsigned long lastSequence = 0;
    unsigned long long eventCount = 0;
    unsigned long long droppedEventCount = 0;
    int exitStatus = EXIT_FAILURE;

    // Set up signal handlers for graceful shutdown
    signal(SIGINT, signalHandler);  // Ctrl+C
    signal(SIGTERM, signalHandler); // kill command

    // Parse command-line arguments to get GPIO pin and output file
    parseOptions(argc, argv);

    // libgpiod 2.x opens GPIO chips by device path. Retain compatibility with
    // the previous CLI by accepting either gpiochip0 or /dev/gpiochip0.
    int charsWritten = snprintf(chipPath, sizeof(chipPath), "%s%s",
                                g_chipName[0] == '/' ? "" : "/dev/",
                                g_chipName);
    if (charsWritten < 0 || (size_t)charsWritten >= sizeof(chipPath)) {
        fprintf(stderr, "GPIO chip path is too long: %s\n", g_chipName);
        goto cleanup;
    }

    chip = gpiod_chip_open(chipPath);
    if (!chip) {
        perror("gpiod_chip_open");
        goto cleanup;
    }
    if (g_verbose) {
        printf("Opened GPIO chip %s\n", chipPath);
    }

    settings = gpiod_line_settings_new();
    if (!settings) {
        perror("gpiod_line_settings_new");
        goto cleanup;
    }
    if (gpiod_line_settings_set_direction(
            settings, GPIOD_LINE_DIRECTION_INPUT) < 0 ||
        gpiod_line_settings_set_edge_detection(
            settings, GPIOD_LINE_EDGE_BOTH) < 0 ||
        gpiod_line_settings_set_event_clock(
            settings, GPIOD_LINE_CLOCK_MONOTONIC) < 0) {
        perror("Failed to configure GPIO line settings");
        goto cleanup;
    }

    lineConfig = gpiod_line_config_new();
    if (!lineConfig) {
        perror("gpiod_line_config_new");
        goto cleanup;
    }
    lineOffset = (unsigned int)g_pinNumber;
    if (gpiod_line_config_add_line_settings(
            lineConfig, &lineOffset, 1, settings) < 0) {
        perror("gpiod_line_config_add_line_settings");
        goto cleanup;
    }

    requestConfig = gpiod_request_config_new();
    if (!requestConfig) {
        perror("gpiod_request_config_new");
        goto cleanup;
    }
    gpiod_request_config_set_consumer(requestConfig, "piook");
    gpiod_request_config_set_event_buffer_size(
        requestConfig, KERNEL_EVENT_BUFFER_SIZE);

    request = gpiod_chip_request_lines(chip, requestConfig, lineConfig);
    if (!request) {
        perror("gpiod_chip_request_lines");
        goto cleanup;
    }

    eventBuffer = gpiod_edge_event_buffer_new(EVENT_BUFFER_SIZE);
    if (!eventBuffer) {
        perror("gpiod_edge_event_buffer_new");
        goto cleanup;
    }
    if (g_verbose) {
        printf("Requested events on GPIO line %d\n", g_pinNumber);
    }

    // Main event loop: wait for and process GPIO events
    if (g_verbose) {
        printf("Starting event loop, waiting for GPIO events...\n");
    }
    printf("Press Ctrl+C to exit\n");
    exitStatus = EXIT_SUCCESS;
    while (g_keepRunning) {
        // A finite wait allows shutdown even if signal() restarts syscalls.
        int rv = gpiod_line_request_wait_edge_events(request, 1000000000LL);
        if (rv < 0) {
            if (errno == EINTR) {
                continue;
            }
            perror("gpiod_line_request_wait_edge_events");
            exitStatus = EXIT_FAILURE;
            break;
        }
        if (rv == 0) {
            continue;
        }

        int numEvents = gpiod_line_request_read_edge_events(
            request, eventBuffer, EVENT_BUFFER_SIZE);
        if (numEvents < 0) {
            perror("gpiod_line_request_read_edge_events");
            exitStatus = EXIT_FAILURE;
            break;
        }

        for (int i = 0; i < numEvents; i++) {
            struct gpiod_edge_event *event =
                gpiod_edge_event_buffer_get_event(eventBuffer, (unsigned long)i);
            if (!event) {
                perror("gpiod_edge_event_buffer_get_event");
                exitStatus = EXIT_FAILURE;
                g_keepRunning = 0;
                break;
            }

            if (g_verbose) {
                unsigned long sequence =
                    gpiod_edge_event_get_line_seqno(event);
                if (lastSequence != 0 && sequence > lastSequence + 1) {
                    droppedEventCount += sequence - lastSequence - 1;
                }
                lastSequence = sequence;
                eventCount++;
            }

            // Convert event type to high/low signal level
            int highLow =
                (gpiod_edge_event_get_event_type(event) ==
                 GPIOD_EDGE_EVENT_RISING_EDGE) ? 1 : 0;
            // Convert timestamp to microseconds
            uint64_t timeMicros =
                gpiod_edge_event_get_timestamp_ns(event) / 1000U;
            // Forward to decoder
            handleEvent(highLow, timeMicros);
        }
    }

cleanup:
    if (g_verbose) {
        printf("Processed %llu GPIO edges; detected %llu sequence gaps.\n",
               eventCount, droppedEventCount);
    }
    if (eventBuffer) {
        gpiod_edge_event_buffer_free(eventBuffer);
    }
    if (request) {
        gpiod_line_request_release(request);
    }
    if (requestConfig) {
        gpiod_request_config_free(requestConfig);
    }
    if (lineConfig) {
        gpiod_line_config_free(lineConfig);
    }
    if (settings) {
        gpiod_line_settings_free(settings);
    }
    if (chip) {
        gpiod_chip_close(chip);
    }
    printf("GPIO resources cleaned up. Exiting.\n");
    return exitStatus;
}

/**
 * @brief Parses command-line arguments using getopt.
 *
 * Supports both short and long options for flexible command-line interface.
 * Options include help, verbose mode, GPIO pin, output file, and GPIO chip.
 *
 * @param argc Number of arguments
 * @param argv Argument array
 */
void parseOptions(int argc, char *argv[])
{
    int opt;
    int option_index = 0;

    // Define long options
    static struct option long_options[] = {
        {"help",    no_argument,       0, 'h'},
        {"verbose", no_argument,       0, 'v'},
        {"pin",     required_argument, 0, 'p'},
        {"output",  required_argument, 0, 'o'},
        {"chip",    required_argument, 0, 'c'},
        {0,         0,                 0,  0 }
    };

    // Parse options
    while ((opt = getopt_long(argc, argv, "hvp:o:c:", long_options, &option_index)) != -1) {
        switch (opt) {
            case 'h':
                printHelp();
                exit(0);
                break;
            case 'v':
                g_verbose = 1;
                break;
            case 'p':
                {
                    char *endptr;
                    long pin_val = strtol(optarg, &endptr, 10);
                    if (*endptr != '\0' || pin_val < 0 || pin_val > 63) {
                        fprintf(stderr, "Invalid GPIO pin number: %s (must be 0-63)\n", optarg);
                        exit(1);
                    }
                    g_pinNumber = (int)pin_val;
                }
                break;
            case 'o':
                if (!optarg || strlen(optarg) == 0) {
                    fprintf(stderr, "Error: Output filename cannot be empty\n");
                    exit(1);
                }
                g_outputFilename = optarg;
                break;
            case 'c':
                if (!optarg || strlen(optarg) == 0) {
                    fprintf(stderr, "Error: GPIO chip name cannot be empty\n");
                    exit(1);
                }
                g_chipName = optarg;
                break;
            case '?':
                // getopt_long already printed an error message
                printHelp();
                exit(1);
                break;
            default:
                printHelp();
                exit(1);
                break;
        }
    }

    // Check for required arguments
    if (g_outputFilename == NULL) {
        fprintf(stderr, "Error: Output filename is required (use -o or --output)\n");
        printHelp();
        exit(1);
    }

    // Check for unexpected non-option arguments
    if (optind < argc) {
        fprintf(stderr, "Error: Unexpected argument: %s\n", argv[optind]);
        printHelp();
        exit(1);
    }
}

/**
 * @brief Displays usage information and help text.
 *
 * Prints detailed information about command-line usage, requirements,
 * and program functionality with all available options.
 */
void printHelp()
{
    printf("piook %s\n", PIOOK_VERSION);
    printf("%s\n", PIOOK_DESCRIPTION);
    printf("\nUsage:\n");
    printf("  piook [OPTIONS]\n");
    printf("\nOptions:\n");
    printf("  -h, --help                 Show this help message\n");
    printf("  -v, --verbose              Enable verbose output\n");
    printf("  -p, --pin PIN              GPIO line number (0-63, default: 7)\n");
    printf("  -o, --output FILE          Output filename (required)\n");
    printf("  -c, --chip CHIP            GPIO chip name or path (default: /dev/gpiochip0)\n");
    printf("\nExamples:\n");
    printf("  piook -p 17 -o weather.txt\n");
    printf("  piook --verbose --chip gpiochip1 -p 23 -o data.txt\n");
    printf("  piook -o weather.txt  (use default pin 7)\n");
    printf("\nNotes:\n");
    printf(" * Must be called with privileges to access /dev/gpiochip* (usually root or gpio group).\n");
    printf(" * piook will listen on the specified gpio line for valid OOK sequences from the cliMET weather station.\n");
    printf(" * Valid sequences are decoded to a temperature in Centigrade, and a relative humidity (RH%%) value.\n");
    printf(" * Decoded data is written to the output file in the format: temp,RH\n");
    printf(" * Each update overwrites the previous file; the file will contain the most recent reading.\n");
    printf(" * Example output: 23.45,65\n");
    printf(" * Project URL: http://github.com/colgreen/piook\n");
}
