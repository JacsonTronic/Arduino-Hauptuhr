#ifndef _AT24C32_H
#define _AT24C32_H 

/*************************************************************************
* Title:    C-Header für ein AT24C32-EEPROM mit 32 Kbit (4096 x 8 Bit)
* Author:   Matthias Jacobsen
**************************************************************************/

#if (__GNUC__ * 100 + __GNUC_MINOR__) < 304
#error "This library requires AVR-GCC 3.4 or later, update to newer AVR-GCC compiler !"
#endif

#include <avr/io.h>
#include <stdio.h>

#include "i2cmaster.h"


// I2C-Adresse des EEPROMs für Benutzerdaten
#define Dev24C32	0xae

typedef struct{
	uint8_t on_a;
	uint8_t minute_a;
	uint8_t hour_a;
	uint8_t day_a;
	uint8_t on_b;
	uint8_t minute_b;
	uint8_t hour_b;
	uint8_t day_b;
}WECKER_t;


void eeprom_write(WECKER_t wecker);
WECKER_t eeprom_read (void);


/**@}*/
#endif
