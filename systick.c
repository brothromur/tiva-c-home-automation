// systick.c - 10 ms heartbeat.
// Clock is the 16 MHz internal oscillator: 16000 ticks = 1 ms.
// Period = RELOAD + 1, so 10 ms -> 160000 - 1. RELOAD is 24-bit (max ~1.05 s).

#include "app.h"

volatile uint8_t g_tick10;

void SysTick_Init(void){
    NVIC_ST_CTRL_R    = 0;            // off while setting up
    NVIC_ST_RELOAD_R  = 160000 - 1;   // 10 ms
    NVIC_ST_CURRENT_R = 0;            // any write clears the counter
    NVIC_ST_CTRL_R    = 7;            // enable, interrupt, system clock
}

void SysTick_Handler(void){
    g_tick10 = 1;                     // main loop does the work
}
