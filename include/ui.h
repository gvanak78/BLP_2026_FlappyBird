#ifndef UI_H
#define UI_H

#include <stdbool.h>
#include "game.h"
#include "cli.h"

typedef enum {
    UI_EVENT_NONE = 0,
    UI_EVENT_FLAP,
    UI_EVENT_RESTART,
    UI_EVENT_QUIT,
    UI_EVENT_CONFIG_CHANGED
} UiEvent;

bool UI_Init(void);
void UI_Cleanup(void);
void UI_GetPlayDimensions(int *out_width, int *out_height);
UiEvent UI_HandleInput(Game *game, GameData *data);
void UI_Render(const Game *game, const GameData *data, bool mcu_connected);

#endif /* UI_H */