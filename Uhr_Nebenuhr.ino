/* Hauptuhr zur Ansteuerung einer Nebenuhr
    Erstellt am: 24.02.2020
    Ursprünglicher Änderungsstand: 05.03.2020
    Autor: m-jac

    ATmega328P, 16 MHz
    Verwendete Komponenten:
    - Piezo-Summer
    - 2x16-Zeichen-LCD

    Displayanschlüsse:
    LCD    -> Arduino
    LED    -> PD5
    RS     -> PB0
    Enable -> PB1
    D4     -> PB2
    D5     -> PB3
    D6     -> PB4
    D7     -> PB5
    R/W    -> GND

    Die Nebenuhr benötigt einen Impuls pro Minute. Die Impulsrichtung wechselt
    jede Minute um 180 Grad.
    Anschlüsse der H-Brücke (Stecker P8):
    1: +5 V
    2: PD3
    3: PD4
    4: GND

    Taster zum Stellen der Uhr (Stecker P5):
    1: PC1, Schnellvorlauf
    2: PC2, Langsamer Vorlauf
    3: PC3, Bestätigung
    4: GND

    Status-LED (Stecker P6): PC0

    RTC: DS1307; im ursprünglichen Projektverlauf war ein Wechsel auf den
    RV-3029-C2 vorgesehen.

    Änderungshistorie:
    29.03.2020: Menü verbessert und automatischen Vorlauf mit einer
    einstündigen Pause für die Zeitumstellung ergänzt.
*/

#define BRUECKE PORTD
#define BRUECKE_A (1<<PD3)
#define BRUECKE_B (1<<PD4)

#define LED   (1<<PC0)
#define BUTTON_A  PC1
#define BUTTON_B   PC2
#define QUITT PC3
#define LED_3   (1<<PD5)  // LCD-Hintergrundbeleuchtung
#define SUMMER    (1<<PD7)


#include <avr/io.h>
#include <util/delay.h>
#include <util/atomic.h>
#include <avr/interrupt.h>
#include <util/twi.h>
#include <math.h>

#include <avr/pgmspace.h>
#include <avr/eeprom.h>
#include <string.h>
#include <stdint.h>
#include <stdlib.h>
#include <stdio.h>
#include <ctype.h>


#include "i2cmaster.h"
#include "uart.h"
#include "LCD.h"
#include "DS1307.h"
RTC_t rtc;

// Funktionsprototypen
RTC_t read_ds3231(RTC_t rtc);
void menu();
void set_tochter();
uint8_t tasten_eingebe(uint8_t wert);
void set_tochter_man();
void POS_PULS();
void NEG_PULS();
void Uhr_puls();
void tochter_zeit_weiter();
void read_RV(uint8_t &temp);
void serial_service();
void serial_command(char *command);
void run_pending_serial_sync();
void check_dst_transition();
bool rtc_write_raw(uint8_t address, uint8_t value);
uint8_t weekday_iso(uint16_t year, uint8_t month, uint8_t day);
uint8_t last_sunday_day(uint16_t year, uint8_t month);
void update_dst_season(RTC_t now);
bool store_dst_season();
uint32_t rtc_second_number(RTC_t value);

volatile uint16_t gv_halt;
uint32_t gv_halt_target_second;
volatile uint8_t timer_second;
uint8_t tochter_stunde;
uint8_t tochter_minute;
bool dst_enabled;
bool dst_summer;
bool dst_summer_saved_valid;
bool rtc_menu_editing;
bool rtc_menu_cancelled;
bool manual_clock_set_active;
bool serial_sync_requested;
bool daughter_sync_confirmation_pending;
uint32_t daughter_sync_confirmation_second;
uint8_t dst_last_poll_second = 0xFF;
char serial_status[32];
#define VORLADEWERT 5
volatile char sec_zahler;
volatile char min_zahler;
volatile char hr_zahler;
volatile bool tick;
volatile bool m_tick;
volatile bool hr_tick;
volatile bool run_fast;
volatile uint8_t reboot;


/*---------------------------------------------------
    Timer0: Displaybeleuchtung dimmen, nachts zwischen 19 und 6 Uhr
*/
int pwm;
int pwm_wert;
ISR(TIMER0_OVF_vect )
{
  pwm++;
  if (pwm > 255) {
    pwm = 0;
    PORTD |= LED_3;
  }
  if (pwm > pwm_wert)
    PORTD &= ~LED_3;
  if ((hr_zahler < 7) | (hr_zahler > 18))
    pwm_wert = 20;
  else
    pwm_wert = 100;
}
/*---------------------------------------------------
  Timer2
  Softwareuhr: Timerüberlauf etwa alle 1 ms
  Takt: 16 MHz, Vorteiler: 64, Zähler wird auf 5 vorgeladen
*/
int ms_zahler;

ISR (TIMER2_OVF_vect) {
  TCNT2 = VORLADEWERT;

  // Softwareuhr weiterzählen
  ms_zahler++;
  if (ms_zahler % 5)
    run_fast = 1;
  if (ms_zahler >= 996) { // ungefähr eine Sekunde
    ms_zahler = 0;
    tick = 1;
    // Keep polling time while the displayed master and daughter clocks are held.
    timer_second++;
    if (gv_halt == 0) {
      sec_zahler++;
      if (sec_zahler >= 60) {
        sec_zahler = 0;
        min_zahler++;
        m_tick = 1;
      }
      if (min_zahler >= 60) {
        min_zahler = 0;
        hr_zahler++;
        hr_tick = 1;
      }
      if (hr_zahler >= 24) {
        hr_zahler = 0;
      }
    }
  }
}

//-----------------------------------------------------------------------------------------------------------

void uartInit()
{
#define UART_BAUD_RATE 9600
  uart_init( UART_BAUD_SELECT(UART_BAUD_RATE, F_CPU) );
  sei();
}

int main(void) {
  gv_halt = 0;
  reboot = 1;
  bool set_uhr = 0;
  uint8_t toggel = 1;
  char out[17];

  // Timer 2
  // LCD-Datenleitungen
  DDRD |= (1 << PD5); // LCD-Hintergrundbeleuchtung (PWM über Timer 0)
  DDRB = ((1 << PB0) | (1 << PB1) | (1 << PB2) | (1 << PB3) | (1 << PB4) | (1 << PB5));

  // Summer und H-Brückenansteuerung
  DDRD |= ((1 << PD7) | BRUECKE_A | BRUECKE_B);  // Pins für die Brücke

  DDRC = 0x00;
  DDRC |= LED;
  PORTC = 0;
  PORTC |= (1 << BUTTON_A) | (1 << BUTTON_B) | (1 << QUITT);
  // PC4 und PC5: I2C

  // Summer kurz testen
  PORTD |= (SUMMER);
  PORTC |= (LED);
  _delay_ms(50);
  PORTD &= ~(SUMMER);
  PORTC &= ~(LED);

  uartInit();
  uart_puts("\r\n\n\nUhr hat gebootet\r\n");
  uint8_t dst_setting = eeprom_read_byte((const uint8_t *)0);
  if (dst_setting == 0xA5)
    dst_enabled = true;
  else if (dst_setting == 0x5A)
    dst_enabled = false;
  else {
    dst_enabled = true;
    eeprom_update_byte((uint8_t *)0, 0xA5);
    if (eeprom_read_byte((const uint8_t *)0) != 0xA5)
      uart_puts_P("ERR DST default could not be saved\r\n");
  }
  uint8_t season_setting = eeprom_read_byte((const uint8_t *)1);
  if (season_setting == 0xA6) {
    dst_summer = true;
    dst_summer_saved_valid = true;
  } else if (season_setting == 0x5A) {
    dst_summer = false;
    dst_summer_saved_valid = true;
  } else {
    dst_summer_saved_valid = false;
  }
  LCDInit();
  LCD_clear();
  LCD_home();
  light_on;
  i2c_init();

  // Timer 2 für die Softwareuhr
  TCCR2A = 0;
  TCCR2B = 0;
  TCCR2B = (1 << CS22); // Vorteiler 64
  TIMSK2 = (1 << TOIE2); // Überlauf-Interrupt aktivieren
  sei();

  // Prüfen, ob beim Einschalten die Taste gedrückt ist.
  LCD_text("  Set Clock?  ", 0, 1);
  sec_zahler = 0;
  do {
    if (! (PINC & (1 << BUTTON_B) ))
      set_uhr = 1;
    sprintf(out, "%01d     -> %01d", 5 - sec_zahler, set_uhr);
    LCD_text(out, 0, 2);
  } while (sec_zahler < 5);
  uart_puts("set Uhr\r\n");
  //---------------------------------------------------------------------

  // Je nach Tastendruck die Tochteruhr stellen oder die RTC-Zeit übernehmen.
  //---------------------------------------------------------------------

  if (set_uhr) { // Manuelle Einstellung der Tochteruhr wurde gewählt.
    uart_puts("Uhr nachführen\r\n");
    set_uhr = 0;
    reboot = 0;
    // Tochteruhr manuell stellen
    manual_clock_set_active = true;
    set_tochter_man();
    manual_clock_set_active = false;
    sec_zahler = 0;
    min_zahler = 0;
    hr_zahler = 0;
    tochter_minute = 0;
    tochter_stunde = 0;
    //---------------------------------------------------------------------
    // Tochteruhr mit der Mutteruhr abgleichen
    set_tochter();
  }
  else {
    uart_puts("Zeit von RTC holen\r\n");
    rtc = rtc_read();

    sec_zahler = rtc.second;
    min_zahler = rtc.minute;
    hr_zahler = rtc.hour;
    tochter_minute = rtc.minute;
    tochter_stunde = rtc.hour;
  }
  update_dst_season(rtc);
  //--------------------------------------------------
  sprintf(out, "%02d.%02d.20%02d - %02d", rtc.weekday, rtc.month, rtc.year, rtc.day);
  LCD_text(out, 0, 1);

  // Timer 0 für die Software-PWM der Displaybeleuchtung
  TCCR0A = 0;
  TCCR0B = 0;
  TCCR0B = (1 << CS00);       // Vorteiler 1
  TIMSK0 = (1 << TOIE0);      // Überlauf-Interrupt aktivieren


  uart_puts("Mutter Uhr übernimmt\r\n");

  //--------------------
  uint8_t wert;
  uint8_t CONTROL_1 = 0;
  uint8_t CONTROL_INT = 0;

  // RTC-Konfigurationsregister auslesen
  i2c_start_wait(DevDS1307 + I2C_WRITE);
  i2c_write(CONFIG);
  i2c_rep_start(DevDS1307 + I2C_READ);

  CONTROL_1 = i2c_readAck();
  CONTROL_INT = i2c_readNak();

  i2c_stop();

  sprintf (out, "Config: %02x,  %02x\r\n", CONTROL_1, CONTROL_INT);
  uart_puts(out);

  rtc_write(CONFIG, 0x01);
  
  //--------------------

  while (1) {
    serial_service();
    run_pending_serial_sync();

    if (tick) { // Sekundentakt für die Displayaktualisierung
      tick = 0;
      uint16_t hold_minutes;
      ATOMIC_BLOCK(ATOMIC_RESTORESTATE) {
        hold_minutes = gv_halt;
      }
      char season_indicator[2] = {dst_summer ? 'S' : 'W', '\0'};
      if (reboot)
        sprintf (out, "%02d:%02d:%02d BOOT  ", hr_zahler, min_zahler, sec_zahler);
      else if (hold_minutes)
        sprintf (out, "%02d:%02d:%02d HALT  ", hr_zahler, min_zahler, sec_zahler);
      else{
        read_RV(wert);
        sprintf (out, "%02d:%02d:%02d    %02d ", hr_zahler, min_zahler, sec_zahler, wert);
      }
      LCD_text(out, 0, 2);
      LCD_text(season_indicator, 15, 2);


    }

    if (m_tick) { // Minutenimpuls für die Nebenuhr
      m_tick = 0;
      bool clock_held;
      ATOMIC_BLOCK(ATOMIC_RESTORESTATE) {
        clock_held = gv_halt > 0;
      }
      if (!clock_held) {
        Uhr_puls();
      }
    }

    // Stündlich den Datumsstand aktualisieren und einmal täglich abgleichen.
    if (hr_tick) {
      hr_tick = 0;
      if (hr_zahler == 8)
        set_tochter();
      LCD_clear();
      sprintf(out, "%02d.%02d.20%02d - %02d", rtc.weekday, rtc.month, rtc.year, rtc.day);
      LCD_text(out, 0, 1);
    }

    if (! (PINC & (1 << QUITT)) ) { // Menü öffnen
      menu();
      LCD_clear();
      sprintf(out, "%02d.%02d.20%02d - %02d", rtc.weekday, rtc.month, rtc.year, rtc.day);
      LCD_text(out, 0, 1);
    }

    // Manueller Minutenimpuls für die Nebenuhr
    if (! (PINC & (1 << BUTTON_B) )) {
      Uhr_puls();
      _delay_ms(300);
    }


  }
}

//-----------------------------------------------------------------------------------
uint8_t tasten_eingebe(uint8_t wert) {
  char ausgabe[16];
  // Status-LED einschalten
  PORTC |= (LED);

  sprintf (ausgabe, "%02d   ", wert);
  LCD_text(ausgabe, 8, 2);

  while ( (PINC & (1 << QUITT)) && !rtc_menu_cancelled ) { // Auf Bestätigung warten

    serial_service();
    run_pending_serial_sync();

    if (! (PINC & (1 << BUTTON_B) )) { // Wert erhöhen
      wert++;
      if (wert >= 60)
        wert = 0;
      sprintf (ausgabe, "%02d   ", wert);
      LCD_text(ausgabe, 8, 2);
      _delay_ms(200);
    }

    if (! (PINC & (1 << BUTTON_A) )) { // Wert verringern
      wert--;
      if (wert > 60)
        wert = 59;
      sprintf (ausgabe, "%02d   ", wert);
      LCD_text(ausgabe, 8, 2);
      _delay_ms(200);
    }

  }
  // Status-LED ausschalten
  PORTC &= ~(LED);
  _delay_ms(50);

  return wert;
}
//-----------------------------------------------------------------------------------

RTC_t read_ds3231(RTC_t rtc) {
  char out[20];

  sprintf(out, "\r\nTochter: %02d:%02d:%02d", hr_zahler, min_zahler, sec_zahler);
  uart_puts(out);

  rtc = rtc_read();

  sprintf(out, "\r\nMutterzeit: %02d:%02d:%02d, %02d.%02d.%02d %02d\r\n", rtc.hour, rtc.minute, rtc.second, rtc.weekday, rtc.month, rtc.year, rtc.day);
  uart_puts(out);

  return rtc;
}

//------------------------------------------------------------------------------------
void menu() {
  uint8_t temp = 0;
  uint8_t menue = 1;
  uint8_t m_print = 1;
  char out[20];

  while (menue) {
    serial_service();
    run_pending_serial_sync();
    if (m_print) {
      m_print = 0;
      uart_puts("Display_Menue\r\n");
      LCD_text("M: RTC stellen  ", 0, 1);
      LCD_text("M: Set Tochter  ", 0, 2);
    }
    else {

      if (! (PINC & (1 << BUTTON_B) )) { // RTC einstellen
        rtc_menu_editing = true;
        rtc_menu_cancelled = false;
        
sprintf(out, "\r\nTochter: %02d:%02d:%02d", hr_zahler, min_zahler, sec_zahler);
  uart_puts(out);

  rtc = rtc_read();

  sprintf(out, "\r\nMutterzeit: %02d:%02d:%02d, %02d.%02d.%02d %02d\r\n", rtc.hour, rtc.minute, rtc.second, rtc.weekday, rtc.month, rtc.year, rtc.day);
  uart_puts(out);

        // Stunden einstellen
        LCD_text("Set Stunden:    ", 0, 1);
        temp = tasten_eingebe(rtc.hour);
        if (rtc_menu_cancelled) {
          rtc_menu_editing = false;
          menue = 0;
          break;
        }
        rtc_write(HOUR, dez2bcd(temp));

        // Minuten einstellen
        LCD_text("Set Minute:    ", 0, 1);
        temp = tasten_eingebe(rtc.minute);
        if (rtc_menu_cancelled) {
          rtc_menu_editing = false;
          menue = 0;
          break;
        }
        rtc_write(MINUTE, dez2bcd(temp));

        // Sekunden einstellen
        LCD_text("Set Sekunde:    ", 0, 1);
        temp = tasten_eingebe(rtc.second);
        if (rtc_menu_cancelled) {
          rtc_menu_editing = false;
          menue = 0;
          break;
        }
        rtc_write(SECOND, dez2bcd(temp));

        // Kalendertag einstellen
        LCD_text("Set Tag 1-31:   ", 0, 1);
        temp = tasten_eingebe(rtc.weekday);
        if (rtc_menu_cancelled) {
          rtc_menu_editing = false;
          menue = 0;
          break;
        }
        rtc_write(DAY, dez2bcd(temp));

        // Wochentag einstellen
        LCD_text("Set Weekday 1-7: ", 0, 1);
        temp = tasten_eingebe(rtc.day);
        if (rtc_menu_cancelled) {
          rtc_menu_editing = false;
          menue = 0;
          break;
        }
        rtc_write(WEEKDAY, temp);

        // Monat einstellen
        LCD_text("Set Monat 1-12:  ", 0, 1);
        temp = tasten_eingebe(rtc.month);
        if (rtc_menu_cancelled) {
          rtc_menu_editing = false;
          menue = 0;
          break;
        }
        rtc_write(MONTH, dez2bcd(temp));

        // Jahr einstellen
        LCD_text("Set Jahr:        ", 0, 1);
        temp = tasten_eingebe(rtc.year);
        if (rtc_menu_cancelled) {
          rtc_menu_editing = false;
          menue = 0;
          break;
        }
        rtc_write(YEAR, dez2bcd(temp));

        rtc_write(CONFIG, 0x01);
        rtc = rtc_read();
        ATOMIC_BLOCK(ATOMIC_RESTORESTATE) {
          sec_zahler = rtc.second;
          min_zahler = rtc.minute;
          hr_zahler = rtc.hour;
          gv_halt = 0;
          ms_zahler = 0;
        }
        gv_halt_target_second = 0;
        update_dst_season(rtc);
        dst_last_poll_second = 0xFF;
        rtc_menu_editing = false;
        menue = 0;

        uart_puts("RTC gestellt:\r\n");
        read_ds3231(rtc);

      }
      if (! (PINC & (1 << BUTTON_A) )) { // Tochteruhr abgleichen

        set_tochter();
        menue = 0;
      }

    }

  }
  uart_puts("Menue beendet\r\n");
}
//------------------------------------------------------------------------------------
void set_tochter() {
  reboot = 0;
  char out[17];
  uint16_t impuls = 0;

  uint16_t mutterzeit = 0;
  uint16_t tochterzeit = 0;
  int diff = 0;

  uart_puts("---------------\r\nSet Tochter\r\n");

  uart_puts("Read RTC\r\n");
  rtc = rtc_read();

  uart_puts("Read Mutter: ");
  sprintf(out, "%02d:%02d:%02d \r\n", rtc.hour, rtc.minute, rtc.second);
  uart_puts(out);
  
  uart_puts("Read Tochterzeit: ");
  sprintf(out, "%02d:%02d:%02d \r\n", tochter_stunde, tochter_minute, sec_zahler);
  uart_puts(out);

  tochterzeit = (tochter_stunde * 60) + tochter_minute;
  mutterzeit = (rtc.hour * 60) + rtc.minute;

  uart_puts("MutterZeit min: ");
  sprintf(out, "%04d \r\n", mutterzeit);
  uart_puts(out);

  uart_puts("TochterZeit min: ");
  sprintf(out, "%04d \r\n", tochterzeit);
  uart_puts(out);


  diff = mutterzeit - tochterzeit;

  uart_puts("DiffZeit min: ");
  sprintf(out, "%04d \r\n", diff);
  uart_puts(out);

  if (diff < -1) {
    // Mutterzeit und Tochter warten gemeinsam, bis die RTC aufgeholt hat.
    ATOMIC_BLOCK(ATOMIC_RESTORESTATE) {
      gv_halt = diff * (-1);
      ms_zahler = 0;
      m_tick = 0;
    }
    gv_halt_target_second = rtc_second_number(rtc) + (uint32_t)(-diff) * 60UL;
    LCD_text(" HALT ", 0, 1);
    sprintf(out, "Zeitumstellung -> %03u warten\r\n", gv_halt);
    uart_puts(out);
  }
  else {
    ATOMIC_BLOCK(ATOMIC_RESTORESTATE) {
      gv_halt = 0;
      ms_zahler = 0;
    }
    gv_halt_target_second = 0;
    if (diff > 1)
      diff = diff - 1;
    else
      diff = 0;
  }

  if (diff >= 1) {

    // Tochteruhr auf die RTC-Zeit nachstellen
    LCD_text("Uhr stellt sich ", 0, 1);
    LCD_text("                ", 0, 2);

    if (diff >= (12 * 60)) {
      // Auf einem 12-Stunden-Zifferblatt ist ein Sprung um 12 Stunden nicht sichtbar.
      impuls = diff - (12 * 60);
      ATOMIC_BLOCK(ATOMIC_RESTORESTATE) {
        hr_zahler += 12;
        if (hr_zahler >= 24)
          hr_zahler -= 24;
      }
      tochter_stunde += 12;
      if (tochter_stunde >= 24)
        tochter_stunde -= 24;
    }
    else {
      impuls = diff;
    }

    uart_puts("Zu korrigierende Zeit: ");
    sprintf (out, "%02d:%02d -> %04d\r\n", hr_zahler, min_zahler, impuls);
    uart_puts(out);

    for (uint16_t i = 0; i < impuls; i++) {
        ATOMIC_BLOCK(ATOMIC_RESTORESTATE) {
          min_zahler++;
          if (min_zahler >= 60) {
            min_zahler = 0;
            hr_zahler++;
          }
          if (hr_zahler >= 24)
            hr_zahler = 0;
      }

      PORTC |= (LED);

      Uhr_puls();

      PORTC &= ~(LED);
      _delay_ms(5);
    }
  }

  // Abgleich abgeschlossen
  uart_puts("Zeit erreicht\r\n");
  sprintf (out, "%02d:%02d\r\n", hr_zahler, min_zahler);
  uart_puts(out);
  LCD_clear();
  PORTC &= ~(LED);

}
//------------------------------------------------------------------------------------
void set_tochter_man() {
  // Status-LED einschalten
  PORTC |= (LED);
  LCD_text("  Uhr auf 0:00  ", 0, 1);
  LCD_text("     stellen    ", 0, 2);
  while ( (PINC & (1 << QUITT)) ) { // Auf Bestätigung warten

    serial_service();
    run_pending_serial_sync();

    if (! (PINC & (1 << BUTTON_A) )) { // Schnellvorlauf
      if (run_fast) { // Zeitgeberfreigabe
        run_fast = 0;
        Uhr_puls();
      }
    }
    if (! (PINC & (1 << BUTTON_B)) ) {
      Uhr_puls();
      _delay_ms(500);
    }
  }
  // Status-LED ausschalten
  PORTC &= ~(LED);
}
//------------------------------------------------------------------------------------
void POS_PULS() {
  BRUECKE |= BRUECKE_A;
  _delay_ms(50);
  BRUECKE &= ~BRUECKE_A;
}

void NEG_PULS() {
  BRUECKE |= BRUECKE_B;
  _delay_ms(50);
  BRUECKE &= ~BRUECKE_B;
}

//-----------------------
// Impulsrichtung für den Minutenimpuls abwechselnd wählen

uint8_t puls; // Richtung des nächsten Impulses

void Uhr_puls() {
  puls = !puls;
  if (puls)
    POS_PULS();
  else
    NEG_PULS();
  tochter_zeit_weiter();
}

void tochter_zeit_weiter() {
  tochter_minute++;
  if (tochter_minute >= 60) {
    tochter_minute = 0;
    tochter_stunde++;
    if (tochter_stunde >= 24)
      tochter_stunde = 0;
  }
}

void read_RV(uint8_t &temp){
  // Zählerstand aus Register 0x20 lesen
  i2c_start_wait(DevDS1307 + I2C_WRITE);
  i2c_write(0x20);
  i2c_rep_start(DevDS1307 + I2C_READ);

  temp = (i2c_readNak());
  temp -= 60;

  i2c_stop();
}

bool rtc_write_raw(uint8_t address, uint8_t value) {
  if (i2c_start(DevDS1307 + I2C_WRITE)) {
    i2c_stop();
    return false;
  }

  bool write_failed = i2c_write(address) || i2c_write(value);
  i2c_stop();
  return !write_failed;
}

uint8_t days_in_month(uint16_t year, uint8_t month) {
  static const uint8_t month_days[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
  if (month < 1 || month > 12)
    return 0;
  if (month == 2 && (year % 400 == 0 || (year % 4 == 0 && year % 100 != 0)))
    return 29;
  return month_days[month - 1];
}

uint32_t rtc_second_number(RTC_t value) {
  uint16_t year = 2000 + value.year;
  uint32_t days = 0;
  for (uint16_t y = 2000; y < year; y++)
    days += (y % 400 == 0 || (y % 4 == 0 && y % 100 != 0)) ? 366UL : 365UL;
  for (uint8_t month = 1; month < value.month; month++)
    days += days_in_month(year, month);
  days += value.day - 1;
  return days * 86400UL + (uint32_t)value.hour * 3600UL +
         (uint32_t)value.minute * 60UL + value.second;
}

uint8_t weekday_iso(uint16_t year, uint8_t month, uint8_t day) {
  // Zellers Kongruenz berechnet den Wochentag; ISO zählt Montag als 1 und Sonntag als 7.
  int y = year;
  int m = month;
  if (m < 3) {
    m += 12;
    y--;
  }
  int zeller = (day + (13 * (m + 1)) / 5 + y % 100 + (y % 100) / 4 +
                (y / 100) / 4 + 5 * (y / 100)) % 7;
  uint8_t sunday_zero = (zeller + 6) % 7;
  return sunday_zero == 0 ? 7 : sunday_zero;
}

uint8_t last_sunday_day(uint16_t year, uint8_t month) {
  uint8_t day = days_in_month(year, month);
  while (day > 0 && weekday_iso(year, month, day) != 7)
    day--;
  return day;
}

bool is_last_sunday(uint16_t year, uint8_t month, uint8_t day) {
  return day == last_sunday_day(year, month);
}

bool store_dst_season() {
  // 0xA6 steht für Sommerzeit, 0x5A für Winterzeit.
  uint8_t stored_value = dst_summer ? 0xA6 : 0x5A;
  eeprom_update_byte((uint8_t *)1, stored_value);
  if (eeprom_read_byte((const uint8_t *)1) != stored_value) {
    dst_summer_saved_valid = false;
    uart_puts_P("ERR DST season could not be saved\r\n");
    return false;
  }
  dst_summer_saved_valid = true;
  return true;
}

void update_dst_season(RTC_t now) {
  uint16_t full_year = 2000 + now.year;
  if (now.month < 1 || now.month > 12) {
    if (!dst_summer_saved_valid)
      dst_summer = false;
    return;
  }

  if (now.month > 3 && now.month < 10) {
    dst_summer = true;
  } else if (now.month < 3 || now.month > 10) {
    dst_summer = false;
  } else if (now.month == 3) {
    uint8_t transition_day = last_sunday_day(full_year, 3);
    dst_summer = now.day > transition_day ||
                 (now.day == transition_day && now.hour >= 3);
  } else {
    // Die doppelte Stunde im Oktober ist nur mit dem gespeicherten Zustand eindeutig.
    uint8_t transition_day = last_sunday_day(full_year, 10);
    if (now.day < transition_day)
      dst_summer = true;
    else if (now.day > transition_day)
      dst_summer = false;
    else if (now.hour < 2)
      dst_summer = true;
    else if (now.hour > 2)
      dst_summer = false;
    else if (!dst_summer_saved_valid)
      dst_summer = true;
  }
  store_dst_season();
}

void check_dst_transition() {
  // Verhindert, dass dieselbe Umstellung im laufenden Betrieb erneut ausgeführt wird.
  static uint32_t last_transition_date = 0;
  uint8_t second = timer_second;
  if (second == dst_last_poll_second)
    return;
  dst_last_poll_second = second;

  if (!dst_enabled && gv_halt == 0)
    return;

  rtc = rtc_read();
  if (gv_halt > 0) {
    // Release both clocks when the RTC reaches their held time.
    uint32_t now_second = rtc_second_number(rtc);
    if (now_second >= gv_halt_target_second) {
      ATOMIC_BLOCK(ATOMIC_RESTORESTATE) {
        gv_halt = 0;
      }
      gv_halt_target_second = 0;
    } else {
      uint32_t remaining_seconds = gv_halt_target_second - now_second;
      uint32_t remaining_minutes = (remaining_seconds + 59UL) / 60UL;
      ATOMIC_BLOCK(ATOMIC_RESTORESTATE) {
        gv_halt = remaining_minutes > 0xFFFFUL ? 0xFFFF : remaining_minutes;
      }
    }
  }
  if (!dst_enabled)
    return;

  uint16_t full_year = 2000 + rtc.year;
  if (!is_last_sunday(full_year, rtc.month, rtc.day) || rtc.minute != 0)
    return;

  bool spring_forward = rtc.month == 3 && rtc.hour == 2;
  bool fall_back = rtc.month == 10 && rtc.hour == 3;
  if (!spring_forward && !fall_back)
    return;

  uint32_t transition_date = (uint32_t)full_year * 10000UL +
                             (uint32_t)rtc.month * 100UL + rtc.day;
  if (transition_date == last_transition_date)
    return;
  uint8_t adjusted_hour = spring_forward ? 3 : 2;
  if (!rtc_write_raw(HOUR, dez2bcd(adjusted_hour)) ||
      !rtc_write_raw(CONFIG, 0x01)) {
    uart_puts_P("ERR DST: RTC write failed\r\n");
    return;
  }

  last_transition_date = transition_date;
  rtc.hour = adjusted_hour;
  dst_summer = spring_forward;
  store_dst_season();
  if (rtc_menu_editing)
    rtc_menu_cancelled = true;
  if (spring_forward)
    uart_puts_P("DST: Sommerzeit\r\n");
  else
    uart_puts_P("DST: Winterzeit\r\n");
  if (!manual_clock_set_active)
    serial_sync_requested = true;
}

void serial_service() {
  static char line[40];
  static uint8_t length = 0;
  static bool overflow = false;

  while (true) {
    unsigned int received = uart_getc();
    if (received == UART_NO_DATA)
      break;
    if (received & 0xFF00) {
      uart_puts_P("ERR UART receive\r\n");
      continue;
    }

    char ch = (char)received;
    if (ch == '\r')
      continue;
    if (ch == '\n') {
      if (overflow) {
        uart_puts_P("ERR command too long\r\n");
      } else if (length > 0) {
        line[length] = '\0';
        for (uint8_t i = 0; i < length; i++)
          line[i] = toupper((unsigned char)line[i]);
        serial_command(line);
      }
      length = 0;
      overflow = false;
      continue;
    }

    if (length < sizeof(line) - 1)
      line[length++] = ch;
    else
      overflow = true;
  }

  check_dst_transition();
}

bool parse_fixed_number(const char *text, uint8_t start, uint8_t width, uint16_t &value) {
  value = 0;
  for (uint8_t i = 0; i < width; i++) {
    char ch = text[start + i];
    if (ch < '0' || ch > '9')
      return false;
    value = value * 10 + (ch - '0');
  }
  return true;
}

void serial_command(char *command) {
  if (strcmp(command, "HELP") == 0) {
    uart_puts_P("HELP | STATUS | DST ON/OFF | TIME YYYY-MM-DD HH:MM:SS | SYNC | DAUGHTER HH:MM [CONFIRM] | DAUGHTER CANCEL\r\n");
    return;
  }

  if (strcmp(command, "STATUS") == 0) {
    rtc = rtc_read();
    sprintf_P(serial_status, PSTR("RTC 20%02u-%02u-%02u %02u:%02u:%02u"),
            (unsigned int)rtc.year, (unsigned int)rtc.month, (unsigned int)rtc.day,
            (unsigned int)rtc.hour, (unsigned int)rtc.minute, (unsigned int)rtc.second);
    uart_puts(serial_status);
    if (dst_enabled)
      uart_puts_P("; DST ON; Season ");
    else
      uart_puts_P("; DST OFF; Season ");
    uart_putc(dst_summer ? 'S' : 'W');
    sprintf_P(serial_status, PSTR("; Tochter (Modell) %02u:%02u\r\n"),
            (unsigned int)tochter_stunde, (unsigned int)tochter_minute);
    uart_puts(serial_status);
    return;
  }

  if (strncmp(command, "PULSE", 5) == 0 &&
      (command[5] == '\0' || command[5] == ' ')) {
    uart_puts_P("ERR PULSE removed; use DAUGHTER HH:MM\r\n");
    return;
  }

  if (strcmp(command, "DAUGHTER CANCEL") == 0) {
    daughter_sync_confirmation_pending = false;
    uart_puts_P("OK daughter correction cancelled\r\n");
    return;
  }

  if (strncmp(command, "DAUGHTER ", 9) == 0) {
    uint16_t hour, minute;
    bool confirmed = strlen(command) == 22 &&
                     strcmp(command + 14, " CONFIRM") == 0;
    bool valid_format = (strlen(command) == 14 || confirmed) &&
                        command[11] == ':' &&
                        parse_fixed_number(command, 9, 2, hour) &&
                        parse_fixed_number(command, 12, 2, minute) &&
                        hour < 24 && minute < 60;
    if (!valid_format) {
      uart_puts_P("ERR use DAUGHTER HH:MM [CONFIRM]\r\n");
      return;
    }

    bool operation_blocked;
    ATOMIC_BLOCK(ATOMIC_RESTORESTATE) {
      operation_blocked = gv_halt > 0 || m_tick;
    }
    if (manual_clock_set_active || rtc_menu_editing || serial_sync_requested ||
        operation_blocked) {
      uart_puts_P("ERR finish the current clock operation first\r\n");
      return;
    }

    if (confirmed) {
      rtc = rtc_read();
      uint32_t now_second = rtc_second_number(rtc);
      if (!daughter_sync_confirmation_pending ||
          now_second < daughter_sync_confirmation_second ||
          now_second - daughter_sync_confirmation_second > 60UL) {
        daughter_sync_confirmation_pending = false;
        uart_puts_P("ERR confirmation expired; enter DAUGHTER HH:MM again\r\n");
        return;
      }
    } else {
      daughter_sync_confirmation_pending = false;
      rtc = rtc_read();
    }

    uint16_t daughter_minutes = hour * 60 + minute;
    uint16_t mother_minutes = rtc.hour * 60 + rtc.minute;
    uint16_t difference = (mother_minutes + 1440 - daughter_minutes) % 1440;
    if (difference >= 720) {
      daughter_sync_confirmation_pending = false;
      uart_puts_P("ERR daughter time is ahead or ambiguous; no pulses sent\r\n");
      return;
    }

    if (!confirmed && difference > 10) {
      daughter_sync_confirmation_pending = true;
      daughter_sync_confirmation_second = rtc_second_number(rtc);
      uart_puts_P("OK daughter is behind by ");
      char correction_message[12];
      sprintf(correction_message, "%u", difference);
      uart_puts(correction_message);
      uart_puts_P(" min; reread the daughter, then send DAUGHTER HH:MM CONFIRM, or DAUGHTER CANCEL\r\n");
      return;
    }

    daughter_sync_confirmation_pending = false;
    tochter_stunde = hour;
    tochter_minute = minute;
    for (uint16_t i = 0; i < difference; i++)
      Uhr_puls();

    if (difference == 0) {
      uart_puts_P("OK daughter time recorded; no correction needed\r\n");
    } else {
      uart_puts_P("OK daughter corrected by ");
      char correction_message[12];
      sprintf(correction_message, "%u", difference);
      uart_puts(correction_message);
      uart_puts_P(" minute impulses; polarity alternated\r\n");
    }
    return;
  }

  if (strcmp(command, "DST ON") == 0 || strcmp(command, "DST OFF") == 0) {
    bool requested_state = strcmp(command, "DST ON") == 0;
    uint8_t stored_state = requested_state ? 0xA5 : 0x5A;
    eeprom_update_byte((uint8_t *)0, stored_state);
    if (eeprom_read_byte((const uint8_t *)0) != stored_state) {
      uart_puts_P("ERR DST setting could not be saved\r\n");
      return;
    }
    dst_enabled = requested_state;
    if (dst_enabled)
      uart_puts_P("OK DST ON (saved)\r\n");
    else
      uart_puts_P("OK DST OFF (saved)\r\n");
    return;
  }

  if (strcmp(command, "SYNC") == 0) {
    if (manual_clock_set_active) {
      uart_puts_P("ERR finish manual clock setting first\r\n");
      return;
    }
    daughter_sync_confirmation_pending = false;
    serial_sync_requested = true;
    uart_puts_P("OK daughter sync queued\r\n");
    return;
  }

  if (strncmp(command, "TIME ", 5) == 0) {
    uint16_t year, month, day, hour, minute, second;
    bool valid_format = strlen(command) == 24 &&
                        command[9] == '-' && command[12] == '-' &&
                        command[15] == ' ' && command[18] == ':' &&
                        command[21] == ':' &&
                        parse_fixed_number(command, 5, 4, year) &&
                        parse_fixed_number(command, 10, 2, month) &&
                        parse_fixed_number(command, 13, 2, day) &&
                        parse_fixed_number(command, 16, 2, hour) &&
                        parse_fixed_number(command, 19, 2, minute) &&
                        parse_fixed_number(command, 22, 2, second);
    if (!valid_format || year < 2000 || year > 2099 ||
        month < 1 || month > 12 || day < 1 ||
        day > days_in_month(year, month) || hour > 23 ||
        minute > 59 || second > 59) {
      uart_puts_P("ERR use TIME YYYY-MM-DD HH:MM:SS (2000-2099)\r\n");
      return;
    }

    uint8_t weekday = weekday_iso(year, month, day);
    // rtc_read maps 0x0B to weekday and 0x0C to day of month.
    bool write_failed =
      !rtc_write_raw(MINUTE, dez2bcd(minute)) ||
      !rtc_write_raw(HOUR, dez2bcd(hour)) ||
      !rtc_write_raw(DAY, weekday) ||
      !rtc_write_raw(WEEKDAY, dez2bcd(day)) ||
      !rtc_write_raw(MONTH, dez2bcd(month)) ||
      !rtc_write_raw(YEAR, dez2bcd(year - 2000)) ||
      !rtc_write_raw(SECOND, dez2bcd(second)) ||
      !rtc_write_raw(CONFIG, 0x01);
    if (write_failed) {
      uart_puts_P("ERR RTC write failed; verify RTC with STATUS\r\n");
      return;
    }

    rtc = rtc_read();
    ATOMIC_BLOCK(ATOMIC_RESTORESTATE) {
      sec_zahler = rtc.second;
      min_zahler = rtc.minute;
      hr_zahler = rtc.hour;
      gv_halt = 0;
      ms_zahler = 0;
    }
    gv_halt_target_second = 0;
    update_dst_season(rtc);
    tick = 0;
    m_tick = 0;
    hr_tick = 0;
    dst_last_poll_second = 0xFF;
    if (rtc_menu_editing)
      rtc_menu_cancelled = true;
    uart_puts_P("OK RTC set; use SYNC to correct daughter clock\r\n");
    return;
  }

  uart_puts_P("ERR unknown command; send HELP\r\n");
}

void run_pending_serial_sync() {
  if (!serial_sync_requested)
    return;
  serial_sync_requested = false;
  set_tochter();
}
