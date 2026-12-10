#include <avr/io.h>
#include <avr/interrupt.h>
#include <stdio.h>
#include "usart.h"

// this determines the message addresses that the receiver accepts.
#define ADDRESS 64

// timing limits for NEC pulses in microseconds.
#define ONE_UL 1887 // upper limit, transmit time is ~1687.5
#define ONE_LL 1487 // lower limit

#define ZERO_UL 600 // upper limit, transmit time is ~562.5
#define ZERO_LL 480 // lower limit

#define SPACE_UL 4700 // upper limit, transmit time is ~4500
#define SPACE_LL 4300 // lower limit

/* debug variables, not used for the final implementation.
volatile uint8_t debugRisingEdge = 0, debugFallingEdge = 0, debugStartBitTrigger = 0, debugZeroTrigger = 0,
                 debugOneTrigger = 0, debugElseTrigger, debugTimesIndex = 0; // debug variables
volatile uint16_t debugTimes[34];
*/

volatile uint16_t us = 0; // time variable for storing 10s of microseconds
void timerInit()
{
    TCCR0A |= (1 << WGM01); // set to CTC.
    OCR0A = 19;             // ((F_CPU * 10 us) / prescaler) - 1; this generates a 10 us interrupt.
    TCCR0B |= 1 << CS01;    // prescaler set to eight.
    TIMSK0 |= 1 << OCIE0A;  // enable interrupt for timer.
}

void interruptInit()
{
    sei();                                               // enables interrupts.
    EICRA |= (1 << ISC00) | (1 << ISC01) | (1 << ISC11); // sets INT0 to trigger on rising edge, INT1 to trigger on falling edge.
    EIMSK |= (1 << INT0) | (1 << INT1);                  // enables INT0 and INT1.
}

// resets the timer variable.
volatile void stopwatchStart()
{
    us = 0;
}

// variables related to stopwatchRead() function.
volatile uint16_t time;               // stores the current timer variable (us * 10) to be used for logic.
volatile uint8_t messageReadFlag = 0; // when this is high, bits are written to the message array.
volatile uint8_t messageIndex = 0;    // each one and zero after the start (space) bit indexes this variable and writes to a different position of the message array.
volatile uint8_t messageArray[32];    // where the message itself is stored.
volatile void stopwatchRead()
{
    time = us * 10; // since the interrupt is every 10 us

    // this logic determines if the received bits are within some timing limits defiend at the start of this file,
    // and what the bits correspond to, filling up the message array.
    if ((SPACE_LL < time) && (time < SPACE_UL) && !messageReadFlag)
    {

        messageReadFlag = 1;
        messageIndex = 0;
    }

    else if ((ZERO_LL < time) && (time < ZERO_UL) && messageReadFlag)
    {

        messageArray[messageIndex] = 0;
        messageIndex++;
    }

    else if ((ONE_LL < time) && (time < ONE_UL) && messageReadFlag)
    {

        messageArray[messageIndex] = 1;
        messageIndex++;
    }

    else
    {
        messageReadFlag = 0;
    }
}

// variables related to the processMessage function.
uint8_t binaryAddress, binaryAddressInv, binaryCommand, binaryCommandInv;
void processMessage(volatile uint8_t *message)
{
    // writes the flag to one and is ready to accept a new message.
    messageReadFlag = 0;

    // the message (an array of size 32) is split up into 4 8 bit integers.
    binaryAddress = 0;
    binaryAddressInv = 0;
    binaryCommand = 0;
    binaryCommandInv = 0;
    binaryAddress = (message[0] << 7) | (message[1] << 6) | (message[2] << 5) | (message[3] << 4) | (message[4] << 3) | (message[5] << 2) | (message[6] << 1) | (message[7] << 0);
    binaryAddressInv = (message[8] << 7) | (message[9] << 6) | (message[10] << 5) | (message[11] << 4) | (message[12] << 3) | (message[13] << 2) | (message[14] << 1) | (message[15] << 0);
    binaryCommand = (message[16] << 7) | (message[17] << 6) | (message[18] << 5) | (message[19] << 4) | (message[20] << 3) | (message[21] << 2) | (message[22] << 1) | (message[23] << 0);
    binaryCommandInv = (message[24] << 7) | (message[25] << 6) | (message[26] << 5) | (message[27] << 4) | (message[28] << 3) | (message[29] << 2) | (message[30] << 1) | (message[31] << 0);

    // this if statement checks for the redundancy that is inherent in the NEC protocol.
    // additional typecasting needed, as bitwise invert changes datatype and the variable is processed with twos compliment.
    if ((binaryAddress == ADDRESS) && (binaryAddress == (uint8_t)(~binaryAddressInv)) && (binaryCommand == (uint8_t)(~binaryCommandInv)))
    {
        printf("\nexectue some function identified by command %d\n ", binaryCommand);
    }
}

int main()
{
    // uart stuff for using the serial monitor.
    uart_init();
    io_redirect();

    timerInit();     // enables timer.
    interruptInit(); // enables interrupts.

    while (1)
    {

        // if the index that counts how many 1s and 0s are in the message is 32, and the messageReadFlag is still high after the start bit, the message is accepted.
        if ((messageIndex == 32) && messageReadFlag)
        {

            processMessage(messageArray);

            /* optionally print the message.
            for (uint8_t i = 0; i <= 31; i++)
            {
                printf("%d", messageArray[i]);
            }
             */
        }
    }
}

// indexes time (timer) variable (10 microseconds) on OCR0A interrupt.
ISR(TIMER0_COMPA_vect)
{
    us++;
}

// rising edge interrupt.
ISR(INT0_vect)
{
    stopwatchStart();
}

// faling edge interrupt.
ISR(INT1_vect)
{
    stopwatchRead();
}