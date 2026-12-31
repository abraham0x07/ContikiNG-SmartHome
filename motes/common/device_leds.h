#ifndef DEVICE_LEDS_H_
#define DEVICE_LEDS_H_
#include "dev/leds.h"
#ifndef LEDS_BLUE
#ifdef LEDS_YELLOW
#define LEDS_BLUE LEDS_YELLOW
#else
#define LEDS_BLUE 0
#endif
#endif
static inline void all_leds_on(void) { leds_on(LEDS_ALL); }
static inline void all_leds_off(void) { leds_off(LEDS_ALL); }
static inline void lamp_leds(int on) { if(on) all_leds_on(); else all_leds_off(); }
static inline void door_led(int open) { if(open) leds_on(LEDS_RED); else leds_off(LEDS_RED); }
static inline void fan_leds(int rpm) {
  leds_off(LEDS_ALL);
  if(rpm >= 1) leds_on(LEDS_RED);
  if(rpm >= 34) leds_on(LEDS_GREEN);
  if(rpm >= 67) leds_on(LEDS_BLUE);
}
#endif
