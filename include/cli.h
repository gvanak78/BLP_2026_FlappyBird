/**
 * @file cli.h
 * @brief Handle command line arguments
 * 
 * Handles -p, -s, -g, -d, -n, -h and handles inputs
 */


#ifndef CLI_H
#define CLI_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define CLI_DEFAULT_PORT                "/dev/ttyACM0"
#define CLI_DEFAULT_TICK_MS             70
#define CLI_DEFAULT_GAP                 6
#define CLI_DEFAULT_PLAYER              "Player"
#define CLI_MIN_TICK_MS                 25
#define CLI_MAX_TICK_MS                 250
#define CLI_MIN_GAP                     4
#define CLI_MAX_GAP                     12

typedef enum {
    CLI_OK,
    CLI_HELP,
    CLI_ERROR
} CliStatus_t;

/**
 * @brief Handle command line arguments
 * 
 * Arguments:
 * - '-p <device>'  : serial port
 * - '-s <ms>'      : game speed in ms
 * - '-g <row>'     : pipe gap
 * - '-n <name>'    : players name
 * - '-h'           : user manual
 * 
 * @param argc Number of arguments
 * @param argv Array of argumants
 * @return Returns with the success
 */
CliStatus_t CLI_Args(int argc, char *const argv[]);

/**
 * @brief Prints the user manual
 * @param prog_name The name of the program
 */
void CLI_PrintHelp(const char *prog_name);


#endif