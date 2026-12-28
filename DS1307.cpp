#include "DS1307.h"

RTC_t rtc_read(void) {
  RTC_t rtc;

  i2c_start_wait(DevDS1307 + I2C_WRITE);
  i2c_write(SECOND);
  i2c_rep_start(DevDS1307 + I2C_READ);

  rtc.second =  bcd2dez(i2c_readAck());
  rtc.minute = bcd2dez(i2c_readAck());
  rtc.hour = bcd2dez(i2c_readAck());
  rtc.weekday = bcd2dez(i2c_readAck());
  rtc.day = bcd2dez(i2c_readAck());
  rtc.month = bcd2dez(i2c_readAck());
  rtc.year = bcd2dez(i2c_readAck());

  rtc.config = i2c_readNak();

  i2c_stop();

  return rtc;
}

void rtc_write(int adress, int data) {
  if (adress == WEEKDAY) {//DAY
    switch (data) {
      case 0x01:
        data = 0x01;
        break;

      case 0x02:
        data = 0x02;
        break;

      case 0x04:
        data = 0x03;
        break;

      case 0x08:
        data = 0x04;
        break;

      case 0x10:
        data = 0x05;
        break;

      case 0x20:
        data = 0x06;
        break;

      case 0x40:
        data = 0x07;
        break;
    }
  }

  i2c_start_wait(DevDS1307 + I2C_WRITE);
  i2c_write(adress);
  i2c_write(data);
  i2c_stop();
}

int dez2bcd(int dez) {
  return ((dez / 10) << 4) | (dez - ((dez / 10) * 10));
}

int bcd2dez(int bcd) {
  return (bcd >> 4) * 10 + (bcd & 0x0f);
}

int eingabe () {

  int wert1;
  int wert10;
  int ausgabe;

  do {
    wert10 = uart_getc();
  } while (!isalnum(wert10));
  uart_putc(wert10);

  do {
    wert1 = uart_getc();
  } while (!isalnum(wert1));
  uart_putc(wert1);

  wert10 = (wert10 - '0') * 10;
  wert1 =  wert1  - '0';

  ausgabe = wert10 + wert1;

  return ausgabe;
}

void rtc_stellen() {

  int zahlen;

  uart_puts("\r\n Stunden:");
  zahlen = eingabe();
  rtc_write(HOUR, dez2bcd(zahlen));

  uart_puts("\r\n Minuten:");
  zahlen = eingabe();
  rtc_write(MINUTE, dez2bcd(zahlen));

  uart_puts("\r\n Sekunden:");
  zahlen = eingabe();
  rtc_write(SECOND, dez2bcd(zahlen));

  uart_puts("\r\n Wochentag: 0-31");
  zahlen = eingabe();
  rtc_write(WEEKDAY, dez2bcd(zahlen));

  uart_puts("\r\n Monat:");
  zahlen = eingabe();
  rtc_write(MONTH, dez2bcd(zahlen));

  uart_puts("\r\n Jahr:");
  zahlen = eingabe();
  rtc_write(YEAR, dez2bcd(zahlen));

  uart_puts("\r\n Tag: 1 Mo -7 So");
  do {
    zahlen = uart_getc();
  } while (!isalnum(zahlen));
  uart_putc(zahlen);
  rtc_write(DAY, dez2bcd(zahlen - '0'));
  rtc_write(DAY, (zahlen - '0'));

  //rtc_write(CONFIG, 0x80);
}
