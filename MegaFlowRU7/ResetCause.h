#pragma once
#ifdef __AVR__
#include <avr/io.h>
byte resetFlags __attribute__((section(".noinit")));
void captureResetFlags() __attribute__((naked, used, section(".init3")));
void captureResetFlags(){
  resetFlags=MCUSR;
  MCUSR=0;
  wdt_disable();
}
#else
constexpr byte resetFlags=0;
#endif
