#pragma once
#include <avr/pgmspace.h>
#ifdef __AVR__
#define FLASH_STRING "%S"
#define UI(text) PSTR(text)
#define format snprintf_P
#define copyText strcpy_P
#else
#define FLASH_STRING "%s"
#define UI(text) (text)
#define format snprintf
#define copyText strcpy
#endif
