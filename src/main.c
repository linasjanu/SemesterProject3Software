#include <avr/io.h>
#include <avr/interrupt.h>
#include <stdio.h>
#include "usart.h"

// define timing limits for NEC pulses in microseconds

#define ONE_UL 1887 // upper limit, transmit time is ~1687.5
#define ONE_LL 1487 // lower limit

#define ZERO_UL 500 // upper limit, transmit time is ~562.5
#define ZERO_LL 620 // lower limit

// #define AGC_UL 9100 // upper limit, total transmit time is ~9000
// #define AGC_LL 8900 // lower limit (NOT USED)

#define SPACE_UL 4700 // upper limit, transmit time is ~4500
#define SPACE_LL 4300 // lower limit

// uint16_t ONE_UL = 1887, ONE_LL = 1487, ZERO_UL = 500, ZERO_LL = 620;
// uint16_t SPACE_UL = 4700, SPACE_LL = 4300;

volatile uint8_t debugRisingEdge = 0, debugFallingEdge = 0, debugStartBitTrigger = 0, debugZeroTrigger = 0,
                 debugOneTrigger = 0, debugElseTrigger, debugTimesIndex = 0; // debug variables
volatile uint16_t debugTimes[34];

uint16_t us = 0; // time variable for storing 10s of microseconds
void timerInit()
{
    TCCR0A |= (1 << WGM01); // set to CTC
    OCR0A = 19;             // ((F_CPU * 10 ms) / prescaler) - 1; this generates a 10 us interrupt
    TCCR0B |= 1 << CS01;    // prescaler set to eight
    TIMSK0 |= 1 << OCIE0A;  // enable interrupt for timer
}

void interruptInit()
{
    sei();                                               // enables interrupts
    EICRA |= (1 << ISC00) | (1 << ISC01) | (1 << ISC11); // sets INT0 to trigger on rising edge, INT1 to trigger on falling edge
    EIMSK |= (1 << INT0) | (1 << INT1);                  // enables INT0 and INT1
}

void stopwatchStart()
{
    us = 0;
}

// variables related to stopwatchRead() function
volatile uint16_t time;
volatile uint8_t messageReadFlag = 0;
volatile uint8_t messageFinishedFlag = 0;
volatile uint8_t messageIndex = 0;
volatile uint8_t messageArray[32];
void stopwatchRead()
{
    time = us * 10; // since the interrupt is every 10 us
    debugTimes[debugTimesIndex] = time;
    debugTimesIndex++;

    if ((SPACE_LL > time) && (time < SPACE_UL) && !messageReadFlag)
    {
        debugStartBitTrigger++;
        messageReadFlag = 1;
        messageIndex = 0;
    }

    else if ((ZERO_LL > time) && (time < ZERO_UL) && messageReadFlag)
    {

        // messageArray[messageIndex] = 0;
        messageIndex++;
        debugZeroTrigger++;
    }

    else if ((ONE_LL > time) && (time < ONE_UL) && messageReadFlag)
    {

        // messageArray[messageIndex] = 1;
        messageIndex++;
        debugOneTrigger++;
    }

    else
    {
        messageReadFlag = 0;
        debugElseTrigger++;
    }
}

void preventOverflow()
{
    if (us > 60000)
    {
        us = 0;
    }
}

int main()

{

    uart_init();
    io_redirect();
    // DDRB |= 1 << PORTB5;
    //   PORTB |= 1 << PORTB5;

    timerInit();     // enables timer
    interruptInit(); // enables interrupts

    uint8_t onlyOnce = 1;

    while (1)
    {
        // preventOverflow(); // prevents us variable overflow

        if ((messageIndex == 32) && onlyOnce)
        {
            onlyOnce = 0;
            for (uint8_t i = 0; i < 31; i++)
                printf("%d", messageArray[i]);
        }

        if ((debugTimesIndex == 34 - 1) && onlyOnce)
        {
            onlyOnce = 0;
            printf("%d %d %d %d %d %d\n", debugRisingEdge, debugFallingEdge, debugStartBitTrigger, debugOneTrigger, debugZeroTrigger, debugElseTrigger);

            for (uint8_t j = 0; j < 34; j++)
            {
                printf("%d ", debugTimes[j]);
            }
        }
    }

    return 0;
}

ISR(TIMER0_COMPA_vect) // indexes time variable (10 microseconds)
{
    us++;
}

ISR(INT0_vect) // rising edge interrupt
{
    debugRisingEdge++;
    stopwatchStart();
}

ISR(INT1_vect) // faling edge
{
    debugFallingEdge++;
    stopwatchRead();
}