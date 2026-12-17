// main.c - Home Appliances Control (CSE322, TM4C123GH6PM)
//
// Two interrupts leave flags, the loop does the work:
//   UART1 ISR  -> g_line_ready : a command line arrived from the app
//   SysTick    -> g_tick10     : every 10 ms, sample the door;
//                                every 100 ticks (1 s), send TEMP and ALARM
// Between interrupts the CPU sleeps on wfi.

#include <string.h>
#include <stdlib.h>
#include "app.h"

// Door debounce, shift-register method from Lab 5:
// the last 12 readings (one per 10 ms tick) must all agree, 120 ms in total.
// For a faster response use 0x000F (4 readings, 40 ms).
#define DOOR_MASK 0x0FFF

static uint8_t lamp, plug, door, alarm;   // current states, 0 / 1
static int32_t limit = 30;                // alarm limit, whole C
static int32_t temp;                      // last reading, C x 10

static void Send_Door(void){
    UART1_OutString(door ? "DOOR:OPEN\n" : "DOOR:CLOSED\n");
}

static void Send_Alarm(void){
    UART1_OutString(alarm ? "ALARM:1\n" : "ALARM:0\n");
}

// 275 -> "TEMP:27.5"
static void Send_Temp(void){
    UART1_OutString("TEMP:");
    UART1_OutUDec((uint32_t)temp / 10);
    UART1_OutChar('.');
    UART1_OutChar('0' + temp % 10);
    UART1_OutChar('\n');
}

// ALARM:1 when temp > limit, ALARM:0 when back to limit or below.
// Sends only when the state changes.
static void Check_Alarm(void){
    uint8_t a = (temp > limit * 10);
    if(a != alarm){
        alarm = a;
        Send_Alarm();
    }
}

static void Cmd_Handle(char *s){
    if(strncmp(s, "LAMP:", 5) == 0 && (s[5] == '0' || s[5] == '1') && s[6] == 0){
        lamp = s[5] - '0';
        Relay_Set(LAMP, lamp);
    }
    else if(strncmp(s, "PLUG:", 5) == 0 && (s[5] == '0' || s[5] == '1') && s[6] == 0){
        plug = s[5] - '0';
        Relay_Set(PLUG, plug);
    }
    else if(strncmp(s, "LIMIT:", 6) == 0 && (s[6] == '-' || (s[6] >= '0' && s[6] <= '9'))){
        limit = atoi(s + 6);
    }
    else if(strcmp(s, "STATUS?") == 0){
        UART1_OutString(lamp ? "LAMP:1\n" : "LAMP:0\n");
        UART1_OutString(plug ? "PLUG:1\n" : "PLUG:0\n");
        Send_Door();
        Send_Temp();
        Send_Alarm();
        return;
    }
    else return;                       // unknown command: ignore

    UART1_OutString("ACK:");           // echo the command back
    UART1_OutString(s);
    UART1_OutChar('\n');
    if(s[1] == 'I') Check_Alarm();     // after LIMIT: react now, not in 1 s
}

int main(void){
    char cmd[16];
    uint8_t ticks = 0;
    uint16_t hist;                     // last door readings, newest in bit 0

    IO_Init();
    LM35_Init();
    UART1_Init();
    SysTick_Init();

    door = Door_IsOpen();
    hist = door ? DOOR_MASK : 0;       // start "settled" in the current state
    temp = LM35_ReadC10();

    __asm("CPSIE  I");                 // interrupts on

    while(1){
        __asm("      wfi\n");          // sleep until an interrupt

        if(g_line_ready){              // a command arrived
            strcpy(cmd, g_line);
            g_line_ready = 0;          // the ISR may fill g_line again now
            Cmd_Handle(cmd);
        }

        if(g_tick10){                  // every 10 ms
            g_tick10 = 0;

            hist = ((hist << 1) | Door_IsOpen()) & DOOR_MASK;  // shift in the newest reading
            if(hist == DOOR_MASK && !door){     // every reading says open
                door = 1;
                Send_Door();
            }
            else if(hist == 0 && door){         // every reading says closed
                door = 0;
                Send_Door();
            }

            if(++ticks >= 100){        // every 1 s
                ticks = 0;
                temp = LM35_ReadC10();
                Send_Temp();
                Check_Alarm();
            }
        }
    }
}