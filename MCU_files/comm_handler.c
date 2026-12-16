/*
 * comm_handler.c
 *
 *  Created on: 2026. nov. 24.
 *      Author: VanakG
 */

#include "comm_handler.h"
#include "em_device.h"
#include "em_cmu.h"
#include "em_gpio.h"
#include "em_usart.h"
#include "sl_simple_button.h"
#include "sl_simple_button_instances.h"
#include "segmentlcd.h"

#define UART_BUFFER_SIZE        128
#define UART_BUFFER_MASK        (UART_BUFFER_SIZE - 1)

static volatile uint8_t rx_buffer[UART_BUFFER_SIZE];
static volatile uint16_t rxHead = 0;
static volatile uint16_t rxTail = 0;

static volatile uint8_t tx_buffer[UART_BUFFER_SIZE];
static volatile uint16_t txHead = 0;
static volatile uint16_t txTail = 0;

static uint8_t mode = 0;
static uint8_t data_cnt = 0;
static uint16_t score = 0;

static Gamemode_t gamemode = MENU;

void Comm_Init()
{
  // Enable UART and GPIO clocks
  CMU_ClockEnable(cmuClock_GPIO, true);
  CMU_ClockEnable(cmuClock_UART0, true);

  // Enable UART through board controller - set PF7
  GPIO_PinModeSet(gpioPortF, 7, gpioModePushPull, 1);

  // UART RX - PE1, TX - PE0
  GPIO_PinModeSet(gpioPortE, 0, gpioModePushPull, 1);
  GPIO_PinModeSet(gpioPortE, 1, gpioModeInput, 0);

  // Initialize UART
  // 115200 baud rate, 8 bits, no parity, 1 stop bit
  USART_InitAsync_TypeDef UART0_init = USART_INITASYNC_DEFAULT;
  USART_InitAsync(UART0, &UART0_init);
  // Route PE1, PE0 to RX and TX - loc1
  UART0->ROUTE |= USART_ROUTE_LOCATION_LOC1;
  UART0->ROUTE |= USART_ROUTE_RXPEN | USART_ROUTE_TXPEN;

  // Enable RX interrupt
  USART_IntClear(UART0, _USART_IF_MASK);
  USART_IntEnable(UART0,UART_IF_RXDATAV);

  NVIC_ClearPendingIRQ(UART0_RX_IRQn);
  NVIC_ClearPendingIRQ(UART0_TX_IRQn);
  NVIC_EnableIRQ(UART0_RX_IRQn);
  NVIC_EnableIRQ(UART0_TX_IRQn);

  // Initialize LCD
  SegmentLCD_Init(false);
}

void UART0_RX_IRQHandler(void)
{
  if (UART0->IF & USART_IF_RXDATAV) {
      // Save valid data to RX buffer
      uint8_t data = (uint8_t)UART0->RXDATA;
      uint16_t nextHead = (rxHead + 1) & UART_BUFFER_MASK;
      if (nextHead != rxTail) {
          rx_buffer[rxHead] = data;
          rxHead = nextHead;
      }
  }
}

void UART0_TX_IRQHandler(void)
{
  if (UART0->IF & USART_IF_TXBL) {
      if (txHead != txTail) {
          // Send next data from TX buffer
          UART0->TXDATA = tx_buffer[txTail];
          txTail = (txTail + 1) & UART_BUFFER_MASK;
      } else {
          // If the buffer is clear, disable TX interrupts
          USART_IntDisable(UART0, USART_IEN_TXBL);
      }
  }
}

void UART_SendByte(uint8_t data)
{
  uint16_t nextHead = (txHead + 1) & UART_BUFFER_MASK;
  while (nextHead == txTail);

  tx_buffer[txHead] = data;
  txHead = nextHead;
  USART_IntEnable(UART0, USART_IEN_TXBL);
}

bool UART_GetData(uint8_t *data)
{
  if (rxHead == rxTail) {
      return false;
  }
  *data = rx_buffer[rxTail];
  rxTail = (rxTail + 1) & UART_BUFFER_MASK;
  return true;
}

void sl_button_on_change(const sl_button_t *handle)
{
  // If button 1 pressed, send jump header
  if (&sl_button_btn0 == handle && sl_button_get_state(handle) == SL_SIMPLE_BUTTON_PRESSED) {
      UART_SendByte(JUMP_HEADER);
  }
}

void Display_Params()
{
  uint8_t data;
  while (UART_GetData(&data)) {
      if (data_cnt == 0) {
          mode = data;
          data_cnt++;
      } else {
          if (mode == SCORE_HEADER) {
              if (data_cnt == 1) {
                  score = ((uint16_t)data << 8);
                  data_cnt++;
              } else if (data_cnt == 2) {
                  score |= (uint16_t)data;
                  data_cnt = 0;
                  SegmentLCD_Number(score);
              } else {
                  data_cnt = 0;
              }
          } else if (mode == GAMEMODE_HEADER) {
              if (data_cnt == 1) {
                  gamemode = (Gamemode_t)data;
                  Display_Gamemode();
                  data_cnt = 0;
              } else {
                  data_cnt = 0;
              }
          } else {
              data_cnt = 0;
          }
      }
  }
}

void Display_Gamemode()
{
  const char *labels[] = { "MENU", "RUNNING", "OVER" };
  uint8_t idx = (uint8_t)gamemode;
  SegmentLCD_Write(labels[idx]);
}
