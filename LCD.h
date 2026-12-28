#ifndef Itead_StudioLCD_h_
#define Itead_StudioLCD_h_

/* Funktionen zur Initialisierung und Ansteuerung des 2x16-Zeichen-LCDs. */

#include <avr/io.h>
#include <util/delay.h>
#include <stdio.h>
#include <avr/pgmspace.h>

// LCD-Steuerleitungen und Datenpins
#define DATENBUS    PORTB
#define DATENDDR	  DDRB
#define DATEN_D4  (PB2)
#define DATEN_D5  (PB3)
#define DATEN_D6  (PB4)
#define DATEN_D7  (PB5)


#define DATA      PORTB |= (1<<PB0)
#define COMMAND   PORTB &= ~(1<<PB0)

#define enable    PORTB |= (1<<PB1)
#define disable   PORTB &= ~(1<<PB1)

#define light_on	PORTD |= (1<<PD5)
#define light_off	PORTD &= ~(1<<PD5)
//-----------------------------------------------

// Acht benutzerdefinierte LCD-Zeichen
static const PROGMEM unsigned char cHddChar[] =
{
  0x1c, 0x10, 0x10, 0x1c, 0x00, 0x1c, 0x14, 0x1c,  // Benutzerdefiniertes Zeichen 0
  0x1F, 0x0E, 0x0E, 0x06, 0x0A, 0x0C, 0x0E, 0x0E,  // Invertiertes N      1
  0x1F, 0x0E, 0x0E, 0x0E, 0x00, 0x0E, 0x0E, 0x0E,  // Invertiertes H      2
  0x1F, 0x19, 0x17, 0x0F, 0x0F, 0x0F, 0x17, 0x19,  // Invertiertes C      3
  0x15, 0x0E, 0x15, 0x0E, 0x04, 0x04, 0x04, 0x00,  // Sendeturm           4
  0x04, 0x0E, 0x1F, 0x11, 0x11, 0x11, 0x1F, 0x00,  // Haus                5
  0x04, 0x0E, 0x1F, 0x04, 0x04, 0x04, 0x04, 0x00,  // Pfeil nach oben     6
  0x04, 0x04, 0x04, 0x04, 0x1F, 0x0E, 0x04, 0x00    // Pfeil nach unten   7
};
#endif /* Itead_StudioLCD_h_ */
void LCDInit(); // LCD initialisieren
void senden(); // Enable-Impuls ausgeben
void LCD_DAT(char daten); // Befehl an das LCD senden
void lcdSend (char LCD_Data, int data); // Byte an das LCD senden
void lcdWrite(char text); // Zeichen an das LCD senden

void LCD_POS (char LCD_data, int LCD_spalte, int LCD_zeile); // Zeichen an einer Position ausgeben
void LCD_text (char* LCD_text, int LCD_spalte, int LCD_zeile); // Text ab einer Position ausgeben
void LCD_clear(); // Display löschen
void LCD_home(); // Display löschen und Cursor zurücksetzen


//------------------------------------------------------------------------------------------------
