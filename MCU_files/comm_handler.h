/*
 * comm_handler.h
 *
 *  Created on: 2026. nov. 24.
 *      Author: VanakG
 */

#ifndef COMM_HANDLER_H_
#define COMM_HANDLER_H_

#include <stdint.h>
#include <stdbool.h>

#define JUMP_HEADER         0x01
#define SPEED_HEADER        's'

#define SCORE_HEADER        0x10
#define GAMEMODE_HEADER     0x11

typedef enum {
  MENU      = 0x00,
  RUNNING   = 0x01,
  GAMEOVER  = 0x02
} Gamemode_t;

void Comm_Init();
void UART_SendByte(uint8_t data);
bool UART_GetData(uint8_t *data);

void Display_Params();
void Display_Gamemode();

#endif /* COMM_HANDLER_H_ */
