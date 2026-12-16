#define _POSIX_C_SOURCE 200809L

#include <poll.h>
#include <signal.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <unistd.h>

#include "cli.h"
#include "game.h"
#include "mcu.h"
#include "score.h"
#include "ui.h"

static volatile sig_atomic_t running = 1;

static void handle_signal(int sig)
{
    (void)sig;
    running = 0;
}

static long long get_time_ms(void)
{
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (long long)ts.tv_sec * 1000LL + (long long)(ts.tv_nsec / 1000000L);
}

int main(int argc, char *argv[])
{
    GameConfig cfg;
    GameData data;

    CliStatus_t cli_res = CLI_Args(argc, argv, &cfg, &data);
    if (cli_res == CLI_HELP) {
        return EXIT_SUCCESS;
    }
    if (cli_res == CLI_ERROR) {
        return EXIT_FAILURE;
    }

    srand((unsigned int)time(NULL));

    struct sigaction sa = {0};
    sa.sa_handler = handle_signal;
    sigaction(SIGINT, &sa, NULL);
    sigaction(SIGTERM, &sa, NULL);

    bool mcu_connected = MCU_Init(data.serial_port);

    if (!UI_Init()) {
        fprintf(stderr, "Hiba: Nem sikerult inicializalni az ncurses feluletet.\n");
        if (mcu_connected) {
            MCU_Close();
        }
        return EXIT_FAILURE;
    }

    int play_w = 60;
    int play_h = 20;
    UI_GetPlayDimensions(&play_w, &play_h);

    /* Toplista es eddigi rekord betoltese a score modul fuggvenyeivel */
    Score_t top_scores[10];
    size_t top_count = score_load_sorted(SCORE_DEFAULT_FILE, top_scores, 10);
    int best_score = score_get_best(SCORE_DEFAULT_FILE);

    Game game;
    game_init(&game, play_w, play_h, &cfg, best_score);

    if (mcu_connected) {
        MCU_SendGamemode(game.state);
        MCU_SendScore((uint16_t)game.score);
        game.state_changed = false;
        game.score_changed = false;
    }

    struct pollfd pfd[2];
    pfd[0].fd = STDIN_FILENO;
    pfd[0].events = POLLIN;

    pfd[1].fd = MCU_GetFd();
    pfd[1].events = POLLIN;

    long long last_tick_ms = get_time_ms();
    bool score_saved_this_round = false;

    while (running) {
        long long now_ms = get_time_ms();
        long long elapsed_ms = now_ms - last_tick_ms;
        int timeout_ms = game.cfg.tick_ms - (int)elapsed_ms;
        if (timeout_ms < 0) {
            timeout_ms = 0;
        }

        int poll_ret = poll(pfd, 2, timeout_ms);

        if (poll_ret > 0) {
            if (pfd[0].revents & POLLIN) {
                UiEvent ev = UI_HandleInput(&game, &data);
                if (ev == UI_EVENT_QUIT) {
                    running = 0;
                    break;
                } else if (ev == UI_EVENT_FLAP) {
                    game_start_or_flap(&game);
                } else if (ev == UI_EVENT_RESTART) {
                    game_restart(&game);
                } else if (ev == UI_EVENT_CONFIG_CHANGED) {
                    game_restart(&game);
                }
            }

            if (pfd[1].revents & POLLIN) {
                if (MCU_Jump()) {
                    game_start_or_flap(&game);
                }
            }

            if (pfd[1].revents & (POLLERR | POLLHUP | POLLNVAL)) {
                MCU_Close();
                mcu_connected = false;
                pfd[1].fd = -1;
            }
        }

        now_ms = get_time_ms();
        if ((now_ms - last_tick_ms) >= game.cfg.tick_ms) {
            last_tick_ms = now_ms;
            if (game.state == STATE_PLAYING) {
                score_saved_this_round = false;
                game_step(&game);
            }
        }

        /* Pontszam mentese Game Over eseten a score_append() segitsegevel */
        if (game.state == STATE_GAME_OVER && !score_saved_this_round) {
            score_append(SCORE_DEFAULT_FILE, data.player_name, game.score);
            top_count = score_load_sorted(SCORE_DEFAULT_FILE, top_scores, 10);
            score_saved_this_round = true;
        }

        if (mcu_connected) {
            if (game.state_changed) {
                MCU_SendGamemode(game.state);
                game.state_changed = false;
            }
            if (game.score_changed) {
                MCU_SendScore((uint16_t)game.score);
                game.score_changed = false;
            }
        }

        UI_Render(&game, &data, mcu_connected, top_scores, top_count);
    }

    UI_Cleanup();
    if (mcu_connected) {
        MCU_Close();
    }

    /* Kilepes utan a terminalba is kiiratjuk a rendezett toplistat */
    score_print_table(SCORE_DEFAULT_FILE, 10);

    return EXIT_SUCCESS;
}