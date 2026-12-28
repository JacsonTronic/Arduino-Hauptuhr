#ifndef Itead_StudioLCD_h_
#define Itead_StudioLCD_h_

/*
 *      LCD_unterprogramme
 *      inclusiver der initialisierung
 *
 *      LCD_init
 *      LCD_out    -> ausgabe auf das LCD
 *      LCD_comand -> ausgabe einse Befehls
 *      LCD_DATA   -> ausgabe von Daten
 *      LCD_text   -> ausgabe von text
 *      LCD_clear  -> LCD löschen
 *      LCD_home   -> LCD auf home position
 *
 */



#include <avr/io.h>
#include <util/delay.h>
#include <stdio.h>
#include <avr/pgmspace.h>

//--------Steuerleitungsdefination------------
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

// eigene zeichen---------------------------------
static const PROGMEM unsigned char cHddChar[] =  //  Acht selbstdefinierte Symbole fuer das LCD
{
  0x1c, 0x10, 0x10, 0x1c, 0x00, 0x1c, 0x14, 0x1c,  // co                  0
  0x1F, 0x0E, 0x0E, 0x06, 0x0A, 0x0C, 0x0E, 0x0E,  // Invertiertes N      1
  0x1F, 0x0E, 0x0E, 0x0E, 0x00, 0x0E, 0x0E, 0x0E,  // Invertiertes H      2
  0x1F, 0x19, 0x17, 0x0F, 0x0F, 0x0F, 0x17, 0x19,  // Invertiertes C      3
  0x15, 0x0E, 0x15, 0x0E, 0x04, 0x04, 0x04, 0x00,  // Sendeturm           4
  0x04, 0x0E, 0x1F, 0x11, 0x11, 0x11, 0x1F, 0x00,  // Haus                5
  0x04, 0x0E, 0x1F, 0x04, 0x04, 0x04, 0x04, 0x00,  // Pfeil nach oben     6
  0x04, 0x04, 0x04, 0x04, 0x1F, 0x0E, 0x04, 0x00    // Pfeil nach unten   7
 //0x0E, 0x1F, 0x0E, 0x11, 0x0E, 0x11, 0x0E, 0x00    // Festplattensymbol
};//-----------------------------------------------
#endif /* Itead_StudioLCD_h_ */
void LCDInit();					// initialisreit das LCD
void senden();
void LCD_DAT(char daten);		// einleitung für fehle
void lcdSend (char LCD_Data, int data);	//  -> zum LCD
void lcdWrite(char text);		// einleitung für text

void LCD_POS (char LCD_data, int LCD_spalte, int LCD_zeile);	// ausgabe von anzeige Daten
void LCD_text (char* LCD_text, int LCD_spalte, int LCD_zeile);	// ausgabe von text
void LCD_clear();												// LCD löschen
void LCD_home();												// an home postition


//------------------------------------------------------------------------------------------------
