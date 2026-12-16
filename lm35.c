// lm35.c - LM35 on PE3 (AIN0) through ADC0, sample sequencer 3.
//
// LM35: 0 V at 0 C, +10 mV per C.  ADC: 12-bit, 0..3.3 V -> 0..4095.
// mV = raw * 3300 / 4096, and 1 mV = 0.1 C, so C x 10 = raw * 3300 / 4096.
// Example: 25.0 C -> 250 mV -> raw ~310 -> returns 249.

#include "app.h"

void LM35_Init(void){
    SYSCTL_RCGCADC_R  |= 0x01;                // clock ADC0
    SYSCTL_RCGCGPIO_R |= 0x10;                // clock port E
    while((SYSCTL_PRGPIO_R & 0x10) == 0){}
    while((SYSCTL_PRADC_R  & 0x01) == 0){}

    GPIO_PORTE_DIR_R   &= ~0x08;  // PE3 input
    GPIO_PORTE_AFSEL_R |=  0x08;  // alternate function
    GPIO_PORTE_DEN_R   &= ~0x08;  // digital off
    GPIO_PORTE_AMSEL_R |=  0x08;  // analog on

    ADC0_ACTSS_R &= ~0x08;        // SS3 off while setting up
    ADC0_EMUX_R  &= ~0xF000;      // SS3 started by software (PSSI)
    ADC0_SSMUX3_R = 0;            // input AIN0 = PE3
    ADC0_SSCTL3_R = 0x06;         // IE0 | END0: one sample, raise flag
    ADC0_SAC_R    = 6;            // hardware averages 64 samples (less noise)
    ADC0_ACTSS_R |=  0x08;        // SS3 on
}

int32_t LM35_ReadC10(void){
    uint32_t raw;
    ADC0_PSSI_R = 0x08;                    // start a conversion
    while((ADC0_RIS_R & 0x08) == 0){}      // wait, ~64 us
    raw = ADC0_SSFIFO3_R & 0xFFF;          // 12-bit result
    ADC0_ISC_R = 0x08;                     // clear the flag
    return (int32_t)(raw * 3300 / 4096);   // C x 10
}
