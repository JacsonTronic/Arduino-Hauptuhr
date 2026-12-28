#include "LCD.h"

void LCDInit() {
  DATENBUS = 0x00;

  _delay_ms(50); // Warten, bis der LCD-Controller bereit ist.

  // Soft-Reset im 4-Bit-Modus ausführen.
  for (uint8_t i = 0; i < 3; i++) {
    DATENBUS = 0x0C;
    senden();
    _delay_ms(5);
  }
  // 4-Bit-Modus aktivieren.
  DATENBUS = 0x08;
  senden();
  _delay_ms(5);

  // Benutzerdefinierte Zeichen in den CG-RAM des Displays laden.
  LCD_DAT(0x22);     // Initialisierung im 4-Bit-Modus
  for (int i = 0; i < 64; i++) {
    LCD_DAT(i + 64);  // 0x40 ist die Startadresse des CG-RAM.
    lcdWrite(pgm_read_byte_near(&cHddChar[i]));
  }
  LCD_DAT (0x80);     // DDRAM-Adresse 0 setzen.


  // Display im 4-Bit-Modus konfigurieren.
  LCD_DAT(0x28);	// 5x7-Zeichen, 4-Bit-Datenmodus
  LCD_DAT(0x08);	// Display ausschalten
  LCD_DAT(0x01);	// Display löschen
  LCD_DAT(0x06);	// Cursor nach jedem Zeichen weiterschalten
  LCD_DAT(0x0C);	// Display einschalten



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
  // Oberes Daten-Nibble senden.
  DATENBUS = ( ((LCD_Data & 0xF0) >> 2) | rs );
  senden();

  // Unteres Daten-Nibble senden.
  DATENBUS = ( ((LCD_Data & 0x0F) << 2) | rs );
  senden();
  _delay_ms(1); // Wartezeit für die Verarbeitung des LCD-Befehls.
}

void LCD_DAT(char daten) {
  COMMAND;	// RS zurücksetzen: Befehl senden
  lcdSend(daten, 0);
}

void lcdWrite(char text) {
  DATA;		// RS setzen: Zeichen senden
  lcdSend(text, 1);
}

void LCD_POS (char LCD_data, int LCD_spalte, int LCD_zeile) {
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
    LCD_DAT(0x16); // Cursor eine Stelle nach rechts bewegen.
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
