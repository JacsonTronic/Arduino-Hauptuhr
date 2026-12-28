#include "AT24C32.h"

void eeprom_write(WECKER_t wecker)
{
	i2c_start_wait(Dev24C32+I2C_WRITE);
	i2c_write(0x00);	                    // High-Byte der EEPROM-Adresse
	i2c_write(0x00);						// Low-Byte der EEPROM-Adresse
	i2c_write(wecker.on_a);
	i2c_write(wecker.day_a);
	i2c_write(wecker.hour_a);
	i2c_write(wecker.minute_a);
	i2c_write(wecker.on_b);
	i2c_write(wecker.day_b);
	i2c_write(wecker.hour_b);
	i2c_write(wecker.minute_b);
	i2c_stop();
}

WECKER_t eeprom_read (void)
{
	WECKER_t wecker;

	i2c_start_wait(Dev24C32+I2C_WRITE);
	i2c_write(0x00);	                    // High-Byte der EEPROM-Adresse
	i2c_write(0x00);						// Low-Byte der EEPROM-Adresse

	i2c_rep_start(Dev24C32+I2C_READ);
	wecker.on_a = i2c_readAck();
	wecker.day_a = i2c_readAck();
	wecker.hour_a = i2c_readAck();
	wecker.minute_a = i2c_readAck();
	wecker.on_b = i2c_readAck();
	wecker.day_b = i2c_readAck();
	wecker.hour_b = i2c_readAck();
	wecker.minute_b = i2c_readNak();
	i2c_stop();

	return wecker;
}
