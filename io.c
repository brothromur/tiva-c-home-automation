// io.c - Port A: lamp relay (PA2), plug relay (PA3), door switch (PA4).

#include "app.h"

void IO_Init(void){
    SYSCTL_RCGCGPIO_R |= 0x01;                // clock port A
    while((SYSCTL_PRGPIO_R & 0x01) == 0){}    // wait until ready

#if RELAY_ACTIVE_LOW
    GPIO_PORTA_ODR_R   |= 0x0C;   // open drain: OFF lets the pin float, the
                                  // module pulls IN to its 5 V (PA2/3 are 5 V tolerant)
    GPIO_PORTA_DATA_R  |= 0x0C;   // OFF level first, so no click at boot
#else
    GPIO_PORTA_DATA_R  &= ~0x0C;  // OFF level first
#endif
    GPIO_PORTA_DIR_R   |= 0x0C;   // PA2, PA3 outputs
    GPIO_PORTA_DIR_R   &= ~0x10;  // PA4 input
    GPIO_PORTA_AFSEL_R &= ~0x1C;  // plain GPIO
    GPIO_PORTA_PCTL_R  &= ~0x000FFF00;
    GPIO_PORTA_AMSEL_R &= ~0x1C;  // no analog
    GPIO_PORTA_PUR_R   |= 0x10;   // pull-up on PA4 (switch pulls it to GND)
    GPIO_PORTA_DEN_R   |= 0x1C;   // digital on PA2-PA4
}

// mask = LAMP or PLUG, on = 1 / 0
void Relay_Set(uint8_t mask, uint8_t on){
#if RELAY_ACTIVE_LOW
    if(on) GPIO_PORTA_DATA_R &= ~mask;
    else   GPIO_PORTA_DATA_R |=  mask;
#else
    if(on) GPIO_PORTA_DATA_R |=  mask;
    else   GPIO_PORTA_DATA_R &= ~mask;
#endif
}

// Magnet near = switch closed = PA4 at GND = 0 = closed.
// Door open   = switch open   = pull-up    = 1 = open.
uint8_t Door_IsOpen(void){
    return (GPIO_PORTA_DATA_R & DOOR) ? 1 : 0;
}
