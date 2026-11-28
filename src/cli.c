#include "cli.h"
#include "game.h"

#include <bits/getopt_core.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>


/**
 * @brief Read int value in a range
 * @param str Input string
 * @param min_val Minimum value
 * @param max_val Maximum value
 * @param out_val Output value
 * @return Returns true if the value is valid and in range
 */
static bool ReadInt(const char *str, int min_val, int max_val, int* out_val)
{
    if (str == NULL || *str == '\0' || out_val == NULL) {
        return false;
    }

    char *endptr = NULL;
    errno = 0;
    long val = strtol(str, &endptr, 10);

    if (errno == ERANGE || endptr == str || *endptr != '\0') {
        return false;
    }

    if (val < (long)min_val || val > (long)max_val) {
        return false;
    }

    *out_val = (int)val;
    return true;
}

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
CliStatus_t CLI_Args(int argc, char *const argv[], GameConfig *cfg, GameData *data)
{
    if (cfg == NULL) {
        return CLI_ERROR;
    }

    *cfg = game_default_config();
    snprintf(data->serial_port, sizeof(data->serial_port), "%s", CLI_DEFAULT_PORT);
    snprintf(data->player_name, sizeof(data->player_name), "%s", CLI_DEFAULT_PLAYER);

    opterr = 0;
    optind = 0;

    int opt;
    while ((opt = getopt(argc, argv, "p:s:g:n:h")) != -1) {
        switch (opt) {
            case 'p':
                if (optarg[0] == '\0' || strlen(optarg) >= CLI_MAX_PORT_LEN) {
                    fprintf(stderr, "Error: Invalid or too long serial port path.\n");
                    return CLI_ERROR;
                }
                snprintf(data->serial_port, sizeof(data->serial_port), "%s", optarg);
                break;

            case 's':
                if (!ReadInt(optarg, CLI_MIN_TICK_MS, CLI_MAX_TICK_MS, &cfg->tick_ms)) {
                    fprintf(stderr, "Error: Tick value (-s) must be between %d and %d.\n", CLI_MIN_TICK_MS, CLI_MAX_TICK_MS);
                    return CLI_ERROR;
                }
                break;

            case 'g':
                if (!ReadInt(optarg, CLI_MIN_GAP, CLI_MAX_GAP, &cfg->pipe_gap)) {
                    fprintf(stderr, "Error: Pipe gap (-g) value must be between %d and %d.\n", CLI_MIN_GAP, CLI_MAX_GAP);
                    return CLI_ERROR;
                }
                break;

            case 'n':
                if (optarg[0] == '\0' || strlen(optarg) >= CLI_MAX_NAME_LEN) {
                    fprintf(stderr, "Error: Player name's (-n) length must be between 1 and %d characters.\n", CLI_MAX_NAME_LEN);
                    return CLI_ERROR;
                }
                if (strchr(optarg, ';') != NULL || strchr(optarg, '\n') != NULL) {
                    fprintf(stderr, "Error: Player name must not contain ';' or '\\n' characters.\n");
                    return CLI_ERROR;
                }
                snprintf(data->player_name, sizeof(data->player_name), "%s", optarg);
                break;

            case 'h':
                CLI_PrintHelp(argv[0]);
                return CLI_HELP;
                break;

            case '?':
            default:
                if (optopt == 'p' || optopt == 's' || optopt == 'g' || optopt == 'n' || optopt == 'h') {
                    fprintf(stderr, "Error: '-%c' waits a parameter.\n", optopt);
                } else {
                    fprintf(stderr, "Error: invalid opt: '-%c'.\n", optopt);
                }
                return CLI_ERROR;
        }
    }

    if (optind < argc) {
        fprintf(stderr, "Error: invalid argument: '%s'\n", argv[optind]);
        return CLI_ERROR;
    }

    return CLI_OK;
}

/**
 * @brief Prints the user manual
 * @param prog_name The name of the program
 */
void CLI_PrintHelp(const char *prog_name)
{
    printf("Hasznalat: %s [kapcsolok]\n\n", prog_name);
    printf("Flappy Bird jatek mikrokontrolleres vezerlessel.\n\n");
    printf("  -p <eszkoz>   Soros port utvonala (alapertelmezett: %s)\n", CLI_DEFAULT_PORT);
    printf("  -s <ms>       Jateksebesseg ms-ban [%d...%d]\n", CLI_MIN_TICK_MS, CLI_MAX_TICK_MS);
    printf("  -g <sor>      Csovek kozti tavolsag sorokban [%d...%d]\n", CLI_MIN_GAP, CLI_MAX_GAP);
    printf("  -n <nev>      Jatekosnev a scoreboardhoz (alapertelmezett: %s)\n", CLI_DEFAULT_PLAYER);
    printf("  -h            Sugo megjelenitese\n\n");
    printf("Iranyitas jatek kozben:\n");
    printf("  SPACE / W     Ugras szamitogepen\n");
    printf("  PB0           EFM Giant Gecko mikrokontrolleren\n");
    printf("  Q             Kilepes\n");
}