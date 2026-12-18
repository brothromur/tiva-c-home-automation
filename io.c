// io.c - Port A: lamp relay (PA2), plug relay (PA3), door switch (PA4).
//
// Relays are active LOW and driven open drain:
//   write 0 -> pin pulls IN to GND        -> relay ON
//   write 1 -> pin lets go (floats); the relay board's own pull-up takes
//              IN to its 5 V supply      -> relay OFF
// The Tiva never drives 3.3 V onto IN, so OFF is a clean 5 V.
// PA2/PA3 are 5 V tolerant, so the board's 5 V pull-up is safe.

#include "app.h"

void IO_Init(void){
    SYSCTL_RCGCGPIO_R |= 0x01;                // clock port A
    while((SYSCTL_PRGPIO_R & 0x01) == 0){}    // wait until ready

    GPIO_PORTA_ODR_R   |= 0x0C;   // PA2, PA3 open drain
    GPIO_PORTA_DATA_R  |= 0x0C;   // OFF level (let go) first, so no click at boot
    GPIO_PORTA_DIR_R   |= 0x0C;   // PA2, PA3 outputs
    GPIO_PORTA_PUR_R   |= 0x10;   // pull-up on PA4 (switch pulls it to GND)
    GPIO_PORTA_DEN_R   |= 0x1C;   // digital on PA2-PA4
}

// mask = LAMP or PLUG, on = 1 / 0
void Relay_Set(uint8_t mask, uint8_t on){
    if(on) GPIO_PORTA_DATA_R &= ~mask;   // pull to GND -> relay ON
    else   GPIO_PORTA_DATA_R |=  mask;   // let go      -> relay OFF
}

// Magnet near = switch closed = PA4 at GND = 0 = closed.
// Door open   = switch open   = pull-up    = 1 = open.
uint8_t Door_IsOpen(void){
    return (GPIO_PORTA_DATA_R & DOOR) ? 1 : 0;
}
