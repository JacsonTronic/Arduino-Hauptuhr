#include "LCD.h"

void LCDInit() {
  //DDRD |= (1 << PD5);
  //DDRB = ((1 << PB0) | (1 << PB1) | (1 << PB2) | (1 << PB3) | (1 << PB4) | (1 << PB5));
  //DATENDDR = ((1 << PB2) | (1 << PB3) | (1 << PB4) | (1 << PB5));
  DATENBUS = 0x00;

  _delay_ms(50);			// warten bist LCD-Controller gebootet


  // 4-BitModus einschalten
  // soft reset
  for (uint8_t i = 0; i < 3; i++) {
    DATENBUS = 0x0C;
    senden();
    _delay_ms(5); // eigentlich > 4,1ms
  }
  // 4-Bit Modus einschalten
  DATENBUS = 0x08;
  senden();
  _delay_ms(5);//_delay_us(100);	// eigentlich 100us

  // eigene zeichen ins display laden
  LCD_DAT(0x22);     //Init in 4 Bit Mode
  for (int i = 0; i < 64; i++) { // Die benutzerdefinierten Zeichen in das Display schreiben
    LCD_DAT(i + 64);  // 64 = 0x40 = CG-RAM Adresse 0
    lcdWrite(pgm_read_byte_near(&cHddChar[i]));
  }
  LCD_DAT (0x80);     //Set DD-Ram Adresse = 0


  // ab hier im 4-Bit-Modus
  LCD_DAT(0x28);	// Function set: 5x7 Font, 4Bit
  LCD_DAT(0x08);	// Display Off 0x08
  LCD_DAT(0x01);	// Display Clear 0x01
  LCD_DAT(0x06);	// Entry Mode Set 0x0c
  LCD_DAT(0x0C);	// Display on



  //ende
  DATENBUS = 0x00;
}

void senden() {
  enable;
  _delay_us(1);
  disable;
}

void lcdSend (char LCD_Data, int data) {
  int rs = 0;
  if (data)
    rs = 1;
  else
    rs = 0;
  //-------------High_byte------------------------------
  DATENBUS = ( ((LCD_Data & 0xF0) >> 2) | rs );		// maske für high byte
  senden();

  //-------------Low_byte-------------------------------
  DATENBUS = ( ((LCD_Data & 0x0F) << 2) | rs );	//maske das Low Byte und schiebe um 4 Bits zum MSB
  senden();
  // auf das busy fag werten
  _delay_ms(1);//_delay_us(900);
}

void LCD_DAT(char daten) {
  COMMAND;	// RS löschen = Kommando
  lcdSend(daten, 0);		// senden
}

void lcdWrite(char text) {
  DATA;		// RS setzen = Daten
  lcdSend(text, 1);		// senden
}

void LCD_POS (char LCD_data, int LCD_spalte, int LCD_zeile) { // ausgabe von anzeige Daten{
  switch (LCD_zeile) {

    default:
      LCD_DAT(0x80);
      break;

    case 2:
      LCD_DAT(0xC0);
      break;

    case 3:
      LCD_DAT(0x94);
      break;

    case 4:
      LCD_DAT(0xD4);
      break;
  }


  for (uint8_t i = 0; i < LCD_spalte; i++) {
    LCD_DAT(0x16);	// schift rechte eine stelle
  }

  lcdWrite(LCD_data);
}

void LCD_text (char* LCD_text, int LCD_spalte, int LCD_zeile) {
  for (int i = 0; i < 20; i++) {
    if (LCD_text[i] == '\0')
      break;
    LCD_POS(LCD_text[i], LCD_spalte + i, LCD_zeile);
  }
}
void LCD_clear() {
  LCD_DAT(0x01);
  _delay_ms(2);
}

void LCD_home() {
  LCD_DAT(0x01);
  _delay_ms(2);
}
