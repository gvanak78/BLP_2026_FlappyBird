/*#include <stdio.h>

int main(int argc, char *argv[])
{
    printf("Mukszik faintos\n");
    return 0;
}*/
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
#include "ui.h"

static volatile sig_atomic_t running = 1;

/* Biztonsagos leallas Ctrl+C (SIGINT) vagy SIGTERM eseten */
static void handle_signal(int sig)
{
    (void)sig;
    running = 0;
}

/* Monoton ora lekerdezese milliszekundumban az egyenletes jatekidomeziteshez */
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

    /* 1. Parancssori kapcsolok feldolgozasa */
    CliStatus_t cli_res = CLI_Args(argc, argv, &cfg, &data);
    if (cli_res == CLI_HELP) {
        return EXIT_SUCCESS;
    }
    if (cli_res == CLI_ERROR) {
        return EXIT_FAILURE;
    }

    srand((unsigned int)time(NULL));

    /* Jelzeskezeles beallitasa, hogy a terminal ne maradjon torott allapotban */
    struct sigaction sa = {0};
    sa.sa_handler = handle_signal;
    sigaction(SIGINT, &sa, NULL);
    sigaction(SIGTERM, &sa, NULL);

    /* 2. Mikrokontroller soros port inicializalasa (ha nincs csatlakoztatva, billentyuzetrol megy tovabb) */
    bool mcu_connected = MCU_Init(data.serial_port);

    /* 3. Terminal UI (ncurses) inicializalasa */
    if (!UI_Init()) {
        fprintf(stderr, "Hiba: Nem sikerult inicializalni az ncurses feluletet.\n");
        if (mcu_connected) {
            MCU_Close();
        }
        return EXIT_FAILURE;
    }

    /* 4. Jatekter meretenek lekerdezese es jatek inicializalasa */
    int play_w = 60;
    int play_h = 20;
    UI_GetPlayDimensions(&play_w, &play_h);

    Game game;
    game_init(&game, play_w, play_h, &cfg, 0);

    /* Kezdeti allapot es pontszam szinkronizalasa az STK3700 fele */
    if (mcu_connected) {
        MCU_SendGamemode(game.state);
        MCU_SendScore((uint16_t)game.score);
        game.state_changed = false;
        game.score_changed = false;
    }

    /* 5. Pszeudo-parhuzamos foprogram-ciklus poll() hasznalataval */
    struct pollfd pfd;
    pfd.fd = STDIN_FILENO;
    pfd.events = POLLIN;

    long long last_tick_ms = get_time_ms();

    while (running) {
        long long now_ms = get_time_ms();
        long long elapsed_ms = now_ms - last_tick_ms;
        int timeout_ms = game.cfg.tick_ms - (int)elapsed_ms;
        if (timeout_ms < 0) {
            timeout_ms = 0;
        }

        /* Varakozas billentyuzet esemenyre vagy a kovetkezo tick idopontjaig */
        int poll_ret = poll(&pfd, 1, timeout_ms);

        /* Terminal bemenet kezelese */
        if (poll_ret > 0 && (pfd.revents & POLLIN)) {
            UiEvent ev = UI_HandleInput(&game, &data);
            if (ev == UI_EVENT_QUIT) {
                running = 0;
                break;
            } else if (ev == UI_EVENT_FLAP) {
                game_start_or_flap(&game);
            } else if (ev == UI_EVENT_RESTART) {
                game_restart(&game);
            } else if (ev == UI_EVENT_CONFIG_CHANGED) {
                /* Elonezeti palya frissitese a menuben modositott parameterekkel */
                game_restart(&game);
            }
        }

        /* Mikrokontroller (STK3700) gombnyomasanak figyelese */
        if (mcu_connected && MCU_Jump()) {
            game_start_or_flap(&game);
        }

        /* Jateklogika leptetese tick_ms idokozonkent */
        now_ms = get_time_ms();
        if ((now_ms - last_tick_ms) >= game.cfg.tick_ms) {
            last_tick_ms = now_ms;
            if (game.state == STATE_PLAYING) {
                game_step(&game);
            }
        }

        /* Allapot- es pontszamvaltozasok kuldese a mikrokontrollernek */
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

        /* Kepernyo ujrarajzolasa */
        UI_Render(&game, &data, mcu_connected);
    }

    /* 6. Eroforrasok felszabaditasa */
    UI_Cleanup();
    if (mcu_connected) {
        MCU_Close();
    }

    return EXIT_SUCCESS;
}