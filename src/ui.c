#include "ui.h"
#include <ncurses.h>
#include <string.h>

enum {
    CP_DEFAULT = 1,
    CP_BORDER,
    CP_BIRD,
    CP_PIPE,
    CP_HEADER,
    CP_HIGHLIGHT,
    CP_GAMEOVER
};

enum {
    MENU_START = 0,
    MENU_SCOREBOARD,
    MENU_NAME,
    MENU_SPEED,
    MENU_GAP,
    MENU_GRAVITY,
    MENU_QUIT,
    MENU_ITEM_COUNT
};

static int selected_menu_item = MENU_START;
static bool showing_scoreboard = false;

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

    cbreak();
    noecho();
    curs_set(0);
    keypad(stdscr, TRUE);
    nodelay(stdscr, TRUE);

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
//megadja a játék méretét a terminálablak alapján, ha túl kicsi az ablak akkor 30*12 ad hogy ne omoljon össze a játék logikája pl a gapek mérete miatt
void UI_GetPlayDimensions(int *out_width, int *out_height)
{
    int max_y = 24;
    int max_x = 80;
    getmaxyx(stdscr, max_y, max_x);

    int h = max_y - 4;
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

    if (ch == 'q' || ch == 'Q') {
        return UI_EVENT_QUIT;
    }

    if (game->state == STATE_MENU) {
        if (showing_scoreboard) {
            if (ch == 27 || ch == ' ' || ch == '\n' || ch == '\r' ||
                ch == 'r' || ch == 'R' || ch == 'm' || ch == 'M' || ch == KEY_BACKSPACE) {
                showing_scoreboard = false;
            }
            return UI_EVENT_NONE;
        }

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
             } else if (selected_menu_item == MENU_SCOREBOARD) {
                 showing_scoreboard = true;
                 return UI_EVENT_NONE;
             } else if (selected_menu_item == MENU_NAME && data != NULL) {
                 char buf[CLI_MAX_NAME_LEN] = {0};
                 int center_x = (game->play_width + 2) / 2;

                 nodelay(stdscr, FALSE);
                 echo();
                 curs_set(1);

                 attron(COLOR_PAIR(CP_HIGHLIGHT) | A_BOLD);
                 mvprintw(9, center_x - 16, " Uj nev:                        ");
                 move(9, center_x - 7);
                 getnstr(buf, CLI_MAX_NAME_LEN - 1);
                 attroff(COLOR_PAIR(CP_HIGHLIGHT) | A_BOLD);

                 noecho();
                 curs_set(0);
                 nodelay(stdscr, TRUE);

                 /* Tiltott karakterek (; es ures nev) szurese */
                 if (buf[0] != '\0' && strchr(buf, ';') == NULL) {
                     snprintf(data->player_name, sizeof(data->player_name), "%s", buf);
                 }
                 return UI_EVENT_NONE;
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
            return UI_EVENT_FLAP;
        } else if (ch == 'r' || ch == 'R' || ch == 'm' || ch == 'M') {
            showing_scoreboard = false;
            return UI_EVENT_RESTART;
        }
    }

    return UI_EVENT_NONE;
}

static void draw_frame_and_header(const Game *game, const GameData *data, bool mcu_connected)
{
    int frame_w = game->play_width + 2;
    int frame_h = game->play_height + 2;
    int offset_y = 2;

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
//keret sarkainak megrajzolása
    attron(COLOR_PAIR(CP_BORDER));
    mvaddch(offset_y, 0, ACS_ULCORNER);
    mvaddch(offset_y, frame_w - 1, ACS_URCORNER);
    mvaddch(offset_y + frame_h - 1, 0, ACS_LLCORNER);
    mvaddch(offset_y + frame_h - 1, frame_w - 1, ACS_LRCORNER);
//keret aljának és tetejének megrajzolása
    for (int x = 1; x < frame_w - 1; x++) {
        mvaddch(offset_y, x, ACS_HLINE);
        mvaddch(offset_y + frame_h - 1, x, ACS_HLINE);
    }
//keret bakól és jobb szélének megrajzolása
    for (int y = 1; y < frame_h - 1; y++) {
        mvaddch(offset_y + y, 0, ACS_VLINE);
        mvaddch(offset_y + y, frame_w - 1, ACS_VLINE);
    }
    attroff(COLOR_PAIR(CP_BORDER));
}

static void draw_playfield(const Game *game)
{
    int offset_x = 1;
    int offset_y = 3;
//végigmegy minden oszlopon
    attron(COLOR_PAIR(CP_PIPE) | A_BOLD);
    for (int i = 0; i < game->pipe_count; i++) {
        const Pipe *p = &game->pipes[i];
        if (!p->active) {
            continue;
        }
//megnézi a cső teljes szélességét, ha egy cső nincs benne teljesen a képben akkor nem rajzolja tovább
        for (int dx = 0; dx < game->cfg.pipe_width; dx++) {
            int px = p->x + dx;
            if (px < 0 || px >= game->play_width) {
                continue;
            }
//kirajzolja a csövet a keret-től a gap tetejéig
            for (int py = 0; py < p->gap_top && py < game->play_height; py++) {
                char ch = (py == p->gap_top - 1) ? '=' : '#';
                mvaddch(offset_y + py, offset_x + px, ch);
            }
//a gap aljától kirajzolja az oszlopot a keret aljáig
            for (int py = p->gap_bottom; py < game->play_height; py++) {
                char ch = (py == p->gap_bottom) ? '=' : '#';
                mvaddch(offset_y + py, offset_x + px, ch);
            }
        }
    }
    attroff(COLOR_PAIR(CP_PIPE) | A_BOLD);

//madár kirajzolása (double ról int típuskonverzió)
    int by = (int)(game->bird.y + (game->bird.y >= 0.0 ? 0.5 : -0.5));
    int bx = game->cfg.bird_x;

    if (by >= 0 && by < game->play_height && bx >= 0 && bx < game->play_width) {
        attron(COLOR_PAIR(CP_BIRD) | A_BOLD);
        const char *sprite = (game->bird.vy < 0.0) ? "\\o>" : "/o>";
        for (int i = 0; sprite[i] != '\0'; i++) {
            if (bx + i < game->play_width) {
                mvaddch(offset_y + by, offset_x + bx + i, sprite[i]);
            }
        }
        attroff(COLOR_PAIR(CP_BIRD) | A_BOLD);
    }
}
//top 10 kirajzolása
static void draw_scoreboard_overlay(const Game *game, const Score_t *scores, size_t score_count)
{
    int center_x = (game->play_width + 2) / 2;
    int start_y = 4;

    attron(COLOR_PAIR(CP_BIRD) | A_BOLD);
    mvprintw(start_y, center_x - 14, "=== SCOREBOARD (TOP 10) ===");
    attroff(COLOR_PAIR(CP_BIRD) | A_BOLD);

    attron(COLOR_PAIR(CP_HEADER) | A_BOLD);
    mvprintw(start_y + 2, center_x - 26, " Hely | Jatekos neve     |  Pont  | Datum            ");
    attroff(COLOR_PAIR(CP_HEADER) | A_BOLD);

    if (!scores || score_count == 0) {
        attron(COLOR_PAIR(CP_DEFAULT));
        mvprintw(start_y + 4, center_x - 14, "Meg nincs mentett eredmeny.");
        attroff(COLOR_PAIR(CP_DEFAULT));
    } else {
        size_t limit = score_count > 10 ? 10 : score_count;
        for (size_t i = 0; i < limit; i++) {
            int pair = (i == 0) ? CP_BIRD : CP_DEFAULT;
            attron(COLOR_PAIR(pair) | (i == 0 ? A_BOLD : 0));
            mvprintw(start_y + 3 + (int)i, center_x - 26, "  %2zu. | %-16s | %6d | %-16s ",
                     i + 1, scores[i].player_name, scores[i].score, scores[i].timestamp);
            attroff(COLOR_PAIR(pair) | (i == 0 ? A_BOLD : 0));
        }
    }

    attron(COLOR_PAIR(CP_BORDER));
    mvprintw(start_y + 15, center_x - 17, "Visszalepes a menube: [SPACE / ESC]");
    attroff(COLOR_PAIR(CP_BORDER));
}
//kijelzi a főmenüt és kiemeli sárgával azt a menüpontot "amin vagyunk"
static void draw_menu_overlay(const Game *game, const GameData *data)
{

    int center_x = (game->play_width + 2) / 2;
    int start_y = 4;

    attron(COLOR_PAIR(CP_BIRD) | A_BOLD);
    mvprintw(start_y, center_x - 14, "=== FLAPPY BIRD (LINUX) ===");
    attroff(COLOR_PAIR(CP_BIRD) | A_BOLD);

    const char *labels[MENU_ITEM_COUNT];
    char buf_speed[48];
    char buf_gap[48];
    char buf_grav[48];
    char buf_name[48];

    snprintf(buf_name, sizeof(buf_name), "Jatekos nev: %s", data ? data->player_name : "Player");
    snprintf(buf_speed, sizeof(buf_speed), "Tick ido (sebesseg):  < %3d ms >", game->cfg.tick_ms);
    snprintf(buf_gap,   sizeof(buf_gap),   "Csores magassaga:     < %3d sor >", game->cfg.pipe_gap);
    snprintf(buf_grav,  sizeof(buf_grav),  "Gravitacio:           < %.2f >", game->cfg.gravity);

    labels[MENU_START]      = "      [ JATEK INDITASA ]      ";
    labels[MENU_SCOREBOARD] = "        [ SCOREBOARD ]        ";
    labels[MENU_NAME]       = buf_name;
    labels[MENU_SPEED]      = buf_speed;
    labels[MENU_GAP]        = buf_gap;
    labels[MENU_GRAVITY]    = buf_grav;
    labels[MENU_QUIT]       = "         [ KILEPES ]          ";
//kiírja a menüt, azt amelyiken "vagyunk" félkövérrel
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
    mvprintw(start_y + 15, center_x - 24, "Navigacio: Fel/Le | Modositas: Bal/Jobb | Valaszt: SPACE");
    attroff(COLOR_PAIR(CP_BORDER));
}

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

void UI_Render(const Game *game, const GameData *data, bool mcu_connected,
               const Score_t *scores, size_t score_count)
{
    //ellenőrzi hogy a kapott game ltezik-e
    //lirajzolja a keretet
    //megnézzük a gamestatet és annak megfelelően a menüt a játékot vagy a game over-t rajzoljuk ki

    if (!game) {
        return;
    }

    erase();

    draw_frame_and_header(game, data, mcu_connected);

    if (game->state == STATE_MENU) {
        draw_playfield(game);
        if (showing_scoreboard) {
            draw_scoreboard_overlay(game, scores, score_count);
        } else {
            draw_menu_overlay(game, data);
        }
    } else if (game->state == STATE_PLAYING) {
        draw_playfield(game);
    } else if (game->state == STATE_GAME_OVER) {
        draw_playfield(game);
        draw_gameover_overlay(game);
    }

    refresh();
}