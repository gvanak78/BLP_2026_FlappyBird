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
#include "game.h"

#define CLI_DEFAULT_PORT                "/dev/ttyACM0"
#define CLI_MAX_PORT_LEN                128

#define CLI_DEFAULT_TICK_MS             65
#define CLI_MIN_TICK_MS                 25
#define CLI_MAX_TICK_MS                 250

#define CLI_DEFAULT_GRAVITY             0.22
#define CLI_MIN_GRAVITY                 0.1
#define CLI_MAX_GRAVITY                 0.5

#define CLI_DEFAULT_VY                  -1.55
#define CLI_MIN_VY                      -1.0
#define CLI_MAX_VY                      -2.0

#define CLI_DEFAULT_GAP                 7
#define CLI_MIN_GAP                     4
#define CLI_MAX_GAP                     12

#define CLI_DEFAULT_SPACING             22
#define CLI_MIN_SPACING                 15
#define CLI_MAX_SPACING                 30

#define CLI_DEFAULT_WIDTH               4
#define CLI_MIN_WIDTH                   2
#define CLI_MAX_WIDTH                   6

#define CLI_DEFAULT_BIRDX               10
#define CLI_MIN_BIRDX                   5
#define CLI_MAX_BIRDX                   20

#define CLI_DEFAULT_PLAYER              "Player"
#define CLI_MAX_NAME_LEN                32

typedef enum {
    CLI_OK,
    CLI_HELP,
    CLI_ERROR
} CliStatus_t;

typedef struct {
    char serial_port[CLI_MAX_PORT_LEN];
    char player_name[CLI_MAX_NAME_LEN];
} GameData;

/**
 * @brief Handle command line arguments
 * 
 * Arguments:
 * - '-p <device>'      : serial port
 * - '-s <ms>'          : game speed in ms
 * - '-g <row>'         : pipe gap
 * - '-n <name>'        : players name
 * - '-h'               : user manual
 * 
 * @param argc Number of arguments
 * @param argv Array of argumants
 * @param cfg Game config to modify
 * @return Returns with the success
 */
CliStatus_t CLI_Args(int argc, char *const argv[], GameConfig *cfg, GameData *data);

/**
 * @brief Prints the user manual
 * @param prog_name The name of the program
 */
void CLI_PrintHelp(const char *prog_name);


#endif