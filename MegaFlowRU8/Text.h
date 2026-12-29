#pragma once
#ifdef __AVR__
#include <avr/pgmspace.h>
#define UI(text) PSTR(text)
#define format snprintf_P
#define copyText strcpy_P
#else
#define UI(text) (text)
#define format snprintf
#define copyText strcpy
#endif
