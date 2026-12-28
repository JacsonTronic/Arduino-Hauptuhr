#ifndef _DS1307_H
#define _DS1307_H

/*************************************************************************
* Title:    C include file for the DS1307 RTC IC
* Author:   Matthias Jacobsen
**************************************************************************/

#if (__GNUC__ * 100 + __GNUC_MINOR__) < 304
#error "This library requires AVR-GCC 3.4 or later, update to newer AVR-GCC compiler !"
#endif


#include "i2cmaster.h"
#include "uart.h"
#include <stdio.h>
#include <ctype.h>


// I2C-Adresse der RTC
#define DevDS1307 0xAC//0xd0
// Registeradressen der RTC
#define SECOND    0x08//0x00
#define MINUTE    0x09//0x01
#define HOUR      0x0A//0x02
#define DAY       0x0B//0x03
#define WEEKDAY   0x0C//0x04 //date
#define MONTH     0x0D//0x05
#define YEAR      0x0E//0x06
// Zusatzregister der DS3231
#define ALARM1_SEC 0x10//0x07
#define ALARM1_MIN 0x11//0x08
#define ALARM1_HR  0x12//0x09
#define ALARM1_DAY 0x13//0x0A
#define ALARM2_MIN 0x14//0x0B
#define ALARM2_HR  0x15//0x0C
#define ALARM2_DAY 0x16//0x0D

#define CONFIG      0x00//0x0E
//#define CONTROLL    0x03//0x0F
//#define AGING_OFFSET 0x18//0x10
#define TEMP    0x20//0x11


typedef struct{
  uint8_t second;
  uint8_t minute;
  uint8_t hour;
  uint8_t day;
  uint8_t weekday;
  uint8_t month;
  uint8_t year;
  uint8_t config;
}RTC_t;


/* Einzelnes Register der RTC beschreiben. */
void rtc_write(int address, int data);

/* Aktuelle Uhrzeit und Registerwerte aus der RTC lesen. */
RTC_t rtc_read(void);


// Zwischen Binär- und BCD-Darstellung konvertieren.
int dez2bcd(int dez);
int bcd2dez(int bcd);

int eingabe ();
void rtc_stellen();

/**@}*/
#endif
