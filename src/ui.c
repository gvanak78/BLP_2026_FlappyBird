#include "ui.h"
#include <ncurses.h>
#include <string.h>

/* Szinparok azonositoi */
enum {
    CP_DEFAULT = 1,
    CP_BORDER,
    CP_BIRD,
    CP_PIPE,
    CP_HEADER,
    CP_HIGHLIGHT,
    CP_GAMEOVER
};

/* Menupontok indexei */
enum {
    MENU_START = 0,
    MENU_SPEED,
    MENU_GAP,
    MENU_GRAVITY,
    MENU_QUIT,
    MENU_ITEM_COUNT
};

static int selected_menu_item = MENU_START;

/* Ertekek korlatozasa */
static int clamp_int(int val, int min_v, int max_v)
{
    if (val < min_v) return min_v;
    if (val > max_v) return max_v;
    return val;
}

static double clamp_double(double val, double min_v, double max_v)
{
    if (val < min_v) return min_v;
    if (val > max_v) return max_v;
    return val;
}

bool UI_Init(void)
{
    if (initscr() == NULL) {
        return false;
    }

    cbreak();               /* Azonnali karakterbeolvasas Enter nelkul */
    noecho();               /* Ne jelenjenek meg a leutott karakterek */
    curs_set(0);            /* Kurzor elrejtese */
    keypad(stdscr, TRUE);   /* Nyilbillentyuk engedelyezese */
    nodelay(stdscr, TRUE);  /* Nem blokkolo getch() a poll() ciklus miatt */

    if (has_colors()) {
        start_color();
        use_default_colors();

        init_pair(CP_DEFAULT,   COLOR_WHITE,   -1);
        init_pair(CP_BORDER,    COLOR_CYAN,    -1);
        init_pair(CP_BIRD,      COLOR_YELLOW,  -1);
        init_pair(CP_PIPE,      COLOR_GREEN,   -1);
        init_pair(CP_HEADER,    COLOR_BLACK,   COLOR_CYAN);
        init_pair(CP_HIGHLIGHT, COLOR_BLACK,   COLOR_YELLOW);
        init_pair(CP_GAMEOVER,  COLOR_RED,     -1);
    }

    erase();
    refresh();
    return true;
}

void UI_Cleanup(void)
{
    if (!isendwin()) {
        endwin();
    }
}

void UI_GetPlayDimensions(int *out_width, int *out_height)
{
    int max_y = 24;
    int max_x = 80;
    getmaxyx(stdscr, max_y, max_x);

    /* 2 sor a fejlecnek + 2 sor a keretnek (fent/lent) */
    int h = max_y - 4;
    /* 2 oszlop a keretnek (bal/jobb) */
    int w = max_x - 2;

    if (w < 30) w = 30;
    if (h < 12) h = 12;

    if (out_width)  *out_width = w;
    if (out_height) *out_height = h;
}

UiEvent UI_HandleInput(Game *game, GameData *data)
{
    (void)data;
    if (!game) {
        return UI_EVENT_NONE;
    }

    int ch = getch();
    if (ch == ERR) {
        return UI_EVENT_NONE;
    }

    /* Globalis kilepes */
    if (ch == 'q' || ch == 'Q') {
        return UI_EVENT_QUIT;
    }

    if (game->state == STATE_MENU) {
        switch (ch) {
            case KEY_UP:
            case 'w':
            case 'W':
                selected_menu_item = (selected_menu_item - 1 + MENU_ITEM_COUNT) % MENU_ITEM_COUNT;
                break;

            case KEY_DOWN:
            case 's':
            case 'S':
                selected_menu_item = (selected_menu_item + 1) % MENU_ITEM_COUNT;
                break;

            case KEY_LEFT:
                if (selected_menu_item == MENU_SPEED) {
                    /* Kisebb tick_ms = gyorsabb jatek, balra lassitunk (+5 ms) */
                    game->cfg.tick_ms = clamp_int(game->cfg.tick_ms + 5, CLI_MIN_TICK_MS, CLI_MAX_TICK_MS);
                    return UI_EVENT_CONFIG_CHANGED;
                } else if (selected_menu_item == MENU_GAP) {
                    game->cfg.pipe_gap = clamp_int(game->cfg.pipe_gap - 1, CLI_MIN_GAP, CLI_MAX_GAP);
                    return UI_EVENT_CONFIG_CHANGED;
                } else if (selected_menu_item == MENU_GRAVITY) {
                    game->cfg.gravity = clamp_double(game->cfg.gravity - 0.02, CLI_MIN_GRAVITY, CLI_MAX_GRAVITY);
                    return UI_EVENT_CONFIG_CHANGED;
                }
                break;

            case KEY_RIGHT:
                if (selected_menu_item == MENU_SPEED) {
                    /* Jobbra gyorsitunk (-5 ms) */
                    game->cfg.tick_ms = clamp_int(game->cfg.tick_ms - 5, CLI_MIN_TICK_MS, CLI_MAX_TICK_MS);
                    return UI_EVENT_CONFIG_CHANGED;
                } else if (selected_menu_item == MENU_GAP) {
                    game->cfg.pipe_gap = clamp_int(game->cfg.pipe_gap + 1, CLI_MIN_GAP, CLI_MAX_GAP);
                    return UI_EVENT_CONFIG_CHANGED;
                } else if (selected_menu_item == MENU_GRAVITY) {
                    game->cfg.gravity = clamp_double(game->cfg.gravity + 0.02, CLI_MIN_GRAVITY, CLI_MAX_GRAVITY);
                    return UI_EVENT_CONFIG_CHANGED;
                }
                break;

            case ' ':
            case '\n':
            case '\r':
            case KEY_ENTER:
                if (selected_menu_item == MENU_QUIT) {
                    return UI_EVENT_QUIT;
                }
                return UI_EVENT_FLAP;

            default:
                break;
        }
    } else if (game->state == STATE_PLAYING) {
        if (ch == ' ' || ch == 'w' || ch == 'W' || ch == KEY_UP) {
            return UI_EVENT_FLAP;
        }
    } else if (game->state == STATE_GAME_OVER) {
        if (ch == ' ' || ch == 'w' || ch == 'W' || ch == '\n' || ch == '\r') {
            return UI_EVENT_FLAP; /* Azonnali ujrajatszas */
        } else if (ch == 'r' || ch == 'R' || ch == 'm' || ch == 'M') {
            return UI_EVENT_RESTART; /* Vissza a menube */
        }
    }

    return UI_EVENT_NONE;
}

/* Segedfuggveny a keret es fejlec kirajzolasahoz */
static void draw_frame_and_header(const Game *game, const GameData *data, bool mcu_connected)
{
    int frame_w = game->play_width + 2;
    int frame_h = game->play_height + 2;
    int offset_y = 2; /* Felso 2 sor a fejlecnek */

    /* Fejlec sav */
    attron(COLOR_PAIR(CP_HEADER) | A_BOLD);
    for (int x = 0; x < frame_w; x++) {
        mvaddch(0, x, ' ');
    }
    mvprintw(0, 1, "FLAPPY BIRD | Jatekos: %-12s | Pont: %04d | Rekord: %04d | MCU: %s",
             data ? data->player_name : "Player",
             game->score,
             game->best_score,
             mcu_connected ? "OK" : "OFF");
    attroff(COLOR_PAIR(CP_HEADER) | A_BOLD);

    /* Jatekter keret */
    attron(COLOR_PAIR(CP_BORDER));
    mvaddch(offset_y, 0, ACS_ULCORNER);
    mvaddch(offset_y, frame_w - 1, ACS_URCORNER);
    mvaddch(offset_y + frame_h - 1, 0, ACS_LLCORNER);
    mvaddch(offset_y + frame_h - 1, frame_w - 1, ACS_LRCORNER);

    for (int x = 1; x < frame_w - 1; x++) {
        mvaddch(offset_y,  x, ACS_HLINE);
        mvaddch(offset_y +  frame_h - 1, x, ACS_HLINE);
    }
    for (int y = 1; y < frame_h - 1; y++) {
        mvaddch( offset_y + y, 0, ACS_VLINE);
        mvaddch(offset_y + y, frame_w - 1, ACS_VLINE);
    }
    attroff(COLOR_PAIR(CP_BORDER));
}

/* Jatekter (csovek es madar) kirajzolasa */
static void draw_playfield(const Game *game)
{
    int offset_x = 1;
    int offset_y = 3; /* 2 sor fejlec + 1 sor felso keret */

    /* 1. Csovek/akadályok kirajzolas */
    attron(COLOR_PAIR(CP_PIPE) | A_BOLD);
    for (int i = 0; i < game->pipe_count; i++) {
        const Pipe *p = &game->pipes[i];
        if (!p->active) {
            continue;
        }

        for (int  dx = 0; dx < game-> cfg.pipe_width; dx++) {
            int px = p->x + dx;
            if (px < 0 || px >= game->play_width) {
                continue;
            }

            /* Felso cso */
            for (int py = 0; py < p->gap_top && py < game->play_height; py++) {
                char ch = (py == p->gap_top - 1) ? '=' : '#';
                mvaddch(offset_y + py, offset_x + px, ch);
            }

            /* Also cso */
            for (int py = p->gap_bottom; py < game->play_height; py++) {
                char ch = (py == p->gap_bottom) ? '=' : '#';
                mvaddch(offset_y + py, offset_x + px, ch);
            }
        }
    }
    attroff(COLOR_PAIR(CP_PIPE) | A_BOLD);

    /* 2. Madar kirajzolas */
    int by = (int)(game->bird.y + (game->bird.y >= 0.0 ? 0.5 : -0.5));
    int bx = game->cfg.bird_x;

    if (by >= 0 && by < game->play_height && bx >= 0 && bx < game->play_width) {
        attron(COLOR_PAIR(CP_BIRD) | A_BOLD);
        /* Szarny animacio sebesseg alapjan */
        const char *sprite = (game->bird.vy < 0.0) ? "\\o>" : "/o>";
        for (int i = 0; sprite[i] != '\0'; i++) {
            if (bx + i < game->play_width) {
                mvaddch(offset_y + by, offset_x + bx + i, sprite[i]);
            }
        }
        attroff(COLOR_PAIR(CP_BIRD) | A_BOLD);
    }
}

/* Menu felulet kirajzolasa */
static void draw_menu_overlay(const Game *game)
{
    int center_x = (game->play_width + 2) / 2;
    int start_y = 5;

    attron(COLOR_PAIR(CP_BIRD) | A_BOLD);
    mvprintw(start_y, center_x - 14, "=== FLAPPY BIRD (LINUX) ===");
    attroff(COLOR_PAIR(CP_BIRD) | A_BOLD);

    const char *labels[MENU_ITEM_COUNT];
    char buf_speed[48];
    char buf_gap[48];
    char buf_grav[48];

    snprintf(buf_speed, sizeof(buf_speed), "Tick ido (sebesseg):  < %3d ms >", game->cfg.tick_ms);
    snprintf(buf_gap,   sizeof(buf_gap),   "Csores magassaga:     < %3d sor >", game->cfg.pipe_gap);
    snprintf(buf_grav,  sizeof(buf_grav),  "Gravitacio:           < %.2f >", game->cfg.gravity);

    labels[MENU_START]   = "      [ JATEK INDITASA ]      ";
    labels[MENU_SPEED]   = buf_speed;
    labels[MENU_GAP]     = buf_gap;
    labels[MENU_GRAVITY] = buf_grav;
    labels[MENU_QUIT]    = "         [ KILEPES ]          ";

    for (int i = 0; i < MENU_ITEM_COUNT; i++) {
        int y = start_y + 2 + i * 2;
        if (i == selected_menu_item) {
            attron(COLOR_PAIR(CP_HIGHLIGHT) | A_BOLD);
            mvprintw(y, center_x - 16, " %-32s ", labels[i]);
            attroff(COLOR_PAIR(CP_HIGHLIGHT) | A_BOLD);
        } else {
            attron(COLOR_PAIR(CP_DEFAULT));
            mvprintw(y, center_x - 16, " %-32s ", labels[i]);
            attroff(COLOR_PAIR(CP_DEFAULT));
        }
    }

    attron(COLOR_PAIR(CP_BORDER));
    mvprintw(start_y + 13, center_x - 24, "Navigacio: Fel/Le | Modositas: Bal/Jobb | Start: SPACE");
    attroff(COLOR_PAIR(CP_BORDER));
}

/* Game Over felulet kirajzolasa */
static void draw_gameover_overlay(const Game *game)
{
    int center_x = (game->play_width + 2) / 2;
    int start_y = 6;

    attron(COLOR_PAIR(CP_GAMEOVER) | A_BOLD);
    mvprintw(start_y,     center_x - 11, "=======================");
    mvprintw(start_y + 1, center_x - 11, "      GAME OVER!       ");
    mvprintw(start_y + 2, center_x - 11, "=======================");
    attroff(COLOR_PAIR(CP_GAMEOVER) | A_BOLD);

    attron(COLOR_PAIR(CP_BIRD) | A_BOLD);
    mvprintw(start_y + 4, center_x - 11, "Elert pontszam:  %d", game->score);
    mvprintw(start_y + 5, center_x - 11, "Eddigi rekord:   %d", game->best_score);
    attroff(COLOR_PAIR(CP_BIRD) | A_BOLD);

    attron(COLOR_PAIR(CP_DEFAULT));
    mvprintw(start_y + 7, center_x - 18, "[SPACE / PB0] - Azonnali ujrajatszas");
    mvprintw(start_y + 8, center_x - 18, "[R]           - Vissza a menube");
    mvprintw(start_y + 9, center_x - 18, "[Q]           - Kilepes");
    attroff(COLOR_PAIR(CP_DEFAULT));
}

void UI_Render(const Game *game, const GameData *data, bool mcu_connected)
{
    if (!game) {
        return;
    }

    erase();

    draw_frame_and_header(game, data, mcu_connected);

    if (game -> state == STATE_MENU) {
        draw_playfield (game);
        draw_menu_overlay(game);
    } else if (game-> state == STATE_PLAYING) {
        draw_playfield(game);
    } else if (game->state == STATE_GAME_OVER) {
        draw_playfield(game);
        draw_gameover_overlay( game);
    }

    refresh();
}