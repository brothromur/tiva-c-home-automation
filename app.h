// app.h - the one shared header: pins, shared flags, every prototype.
// Home Appliances Control, TM4C123GH6PM, 16 MHz internal clock.

#ifndef APP_H
#define APP_H

#include <stdint.h>
#include "tm4c123gh6pm.h"

// Port A pins (fixed by the project pin map)
#define LAMP 0x04               // PA2 -> lamp relay IN
#define PLUG 0x08               // PA3 -> plug relay IN
#define DOOR 0x10               // PA4 <- door switch (other wire to GND)

// 1 = relay turns ON when IN is pulled LOW (most 2-channel boards).
// Test: touch IN to GND with a wire. Click = 1. No click = set to 0.
#define RELAY_ACTIVE_LOW 1

// Flags set by the interrupts, cleared by main
extern volatile uint8_t g_tick10;     // systick.c: 10 ms passed
extern volatile uint8_t g_line_ready; // uart.c:    a full line is in g_line
extern char g_line[16];               // uart.c:    the line, no '\n'

// io.c
void    IO_Init(void);
void    Relay_Set(uint8_t mask, uint8_t on);
uint8_t Door_IsOpen(void);

// lm35.c
void    LM35_Init(void);
int32_t LM35_ReadC10(void);           // degrees C x 10 (275 = 27.5 C)

// uart.c
void UART1_Init(void);
void UART1_OutChar(char c);
void UART1_OutString(const char *s);
void UART1_OutUDec(uint32_t n);
void UART1_Handler(void);

// systick.c
void SysTick_Init(void);
void SysTick_Handler(void);

#endif
