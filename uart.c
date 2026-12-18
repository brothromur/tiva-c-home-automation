// uart.c - UART1 on PB0 (U1Rx <- HC-05 TXD) and PB1 (U1Tx -> HC-05 RXD).
//
// 9600 baud, 8N1. Frame = start + 8 data + stop = 10 bits -> 960 bytes/s.
// Divider = 16,000,000 / (16 * 9600) = 104.1667
//   IBRD = 104, FBRD = round(0.1667 * 64) = 11
// FIFO is OFF on purpose: with it on, the RX interrupt waits for 8 bytes,
// and "LAMP:1\n" is only 7. So we get one interrupt per received byte.
// Receive is interrupt driven; transmit waits for the hardware (as in Lec 13).

#include "app.h"

volatile uint8_t g_line_ready;
char g_line[16];

void UART1_Init(void){
    SYSCTL_RCGCUART_R |= 0x02;                 // clock UART1
    SYSCTL_RCGCGPIO_R |= 0x02;                 // clock port B
    while((SYSCTL_PRUART_R & 0x02) == 0){}
    while((SYSCTL_PRGPIO_R & 0x02) == 0){}

    UART1_CTL_R  = 0;          // off while setting up
    UART1_IBRD_R = 104;        // 9600 baud at 16 MHz
    UART1_FBRD_R = 11;
    UART1_LCRH_R = 0x60;       // 8 bits, no parity, 1 stop, FIFO off
    UART1_CC_R   = 0;          // UART clock = system clock
        // UART clock = system clock
    UART1_IM_R   = 0x10;       // interrupt on receive
    UART1_CTL_R  = 0x301;      // RXE | TXE | UARTEN

    GPIO_PORTB_AFSEL_R |= 0x03;                                  // PB0, PB1 alt function
    GPIO_PORTB_PCTL_R   = (GPIO_PORTB_PCTL_R & ~0xFF) | 0x11;    // U1Rx, U1Tx
    GPIO_PORTB_DEN_R   |= 0x03;
    GPIO_PORTB_AMSEL_R &= ~0x03;

    NVIC_EN0_R = 1 << 6;       // UART1 = IRQ 6 (vector 22)
}

void UART1_OutChar(char c){
    while((UART1_FR_R & 0x20) != 0){}   // TXFF: wait until there's room
    UART1_DR_R = c;
}

void UART1_OutString(const char *s){
    while(*s) UART1_OutChar(*s++);
}

// Unsigned number as ASCII digits, e.g. 27 -> "27"
void UART1_OutUDec(uint32_t n){
    if(n >= 10) UART1_OutUDec(n / 10);
    UART1_OutChar('0' + n % 10);
}

// One interrupt per byte. Builds the line in buf; on '\n' hands it to main
// through g_line / g_line_ready. buf keeps receiving while main works, so
// the next command isn't lost while a reply is being sent.
void UART1_Handler(void){
    static char buf[16];
    static uint8_t i;
    uint8_t k;
    char c;

    UART1_ICR_R = 0x10;                 // acknowledge
    c = (char)(UART1_DR_R & 0xFF);

    if(c == '\r') return;               // app may send "\r\n"
    if(c == '\n'){
        if(i > 0 && !g_line_ready){     // main has taken the previous line
            for(k = 0; k < i; k++) g_line[k] = buf[k];
            g_line[i] = 0;
            g_line_ready = 1;
        }
        i = 0;
    }
    else if(i < 15) buf[i++] = c;       // 15 chars max, extra ones dropped
}
