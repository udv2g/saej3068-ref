#ifndef _TIMERS_H
#define _TIMERS_H

//Analog sample timeout timer
#define TIMER_1_PERIOD  31200 //24 MHz * 1.3 ms = 31200
//The flag is cleared as well: the old time may have run out during another interrupt, and the timeout would then come at once, at any
//point of the PWM's period, instead of after TIMER_1_PERIOD.  One write of the mask, so that no other timer's flag is cleared with it.
#define timer_1_reset() (TC1 = (TCNT + TIMER_1_PERIOD) & 0xFFFF, TFLG1 = TFLG1_C1F_MASK)

//LIN timer
#define TIMER_6_PERIOD 60000 //24 MHz * 2.5 ms = 60000

#endif
