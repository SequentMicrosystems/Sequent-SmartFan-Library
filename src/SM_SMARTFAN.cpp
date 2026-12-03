#include "SM_SMARTFAN.h"

#define SM_SMARTFAN_OK 0

SM_SMARTFAN::SM_SMARTFAN(uint8_t stack, TwoWire *wire)
{
	if (stack > SM_SMARTFAN_STACK_MAX)
		stack = SM_SMARTFAN_STACK_MAX;
	_stack = stack;
	_hwAdd = SM_SMARTFAN_SLAVE_OWN_ADDRESS_BASE + stack;
	_detected = false;
	_hwV4 = false;
	_enPin = -1;
	_wire = wire;
}

bool SM_SMARTFAN::begin(bool initWire)
{
	uint8_t value = 0;

	if (initWire)
		_wire->begin();
	_detected = false;
	_hwV4 = false;
	_hwAdd = SM_SMARTFAN_SLAVE_OWN_ADDRESS_BASE + _stack;
	if (SM_SMARTFAN_OK != readByte(SM_SMARTFAN_I2C_MEM_REVISION_MAJOR_ADD, &value))
	{
		// hardware version 4: the potentiometer is read without a register address
		_hwAdd = SM_SMARTFAN_SLAVE_ALT_ADDRESS_BASE + (_stack ^ 1);
		if (SM_SMARTFAN_OK != readRaw(&value, 1))
			return false;
		_hwV4 = true;
	}
	_detected = true;
	return true;
}

bool SM_SMARTFAN::isAlive()
{
	return _detected;
}

bool SM_SMARTFAN::isHwV4()
{
	return _hwV4;
}

bool SM_SMARTFAN::isV3Card()
{
	return _detected && !_hwV4;
}

bool SM_SMARTFAN::setEnablePin(int8_t pin)
{
	_enPin = pin;
	if (_enPin >= 0)
		pinMode(_enPin, OUTPUT);
	return true;
}

/*
 * Hardware version 4 scaling, from SmartFan-rpi fanPwSet()/fanPwGet():
 *   write: raw = round(255 - power * 2.55)
 *   read:  power = round((255 - raw) / 2.55)
 * Done in integers; the results match the RPi float code for every value.
 */
bool SM_SMARTFAN::writePower(uint8_t power)
{
	uint8_t raw = 0;

	if (power > SM_SMARTFAN_FAN_PWM_MAX)
		return false;
	if (!_hwV4)
		return SM_SMARTFAN_OK == writeByte(SM_SMARTFAN_I2C_MEM_FAN_POWER, power);
	if (_enPin >= 0)
		digitalWrite(_enPin, power > 0 ? HIGH : LOW);
	raw = (uint8_t)((25550L - 255L * power) / 100L);
	return SM_SMARTFAN_OK == writeByte(0x00, raw);
}

int SM_SMARTFAN::readPower()
{
	uint8_t val = 0;

	if (!_hwV4)
	{
		if (SM_SMARTFAN_OK != readByte(SM_SMARTFAN_I2C_MEM_FAN_POWER, &val))
			return -1;
		return val;
	}
	if (SM_SMARTFAN_OK != readRaw(&val, 1))
		return -1;
	val = 255 - val;
	return (int)(((uint16_t)val * 100 + 127) / 255);
}

int SM_SMARTFAN::readTemperature()
{
	uint8_t val = 0;

	if (!isV3Card())
		return -273;
	if (SM_SMARTFAN_OK != readByte(SM_SMARTFAN_I2C_MEM_INT_TEMP, &val))
		return -273;
	return val;
}

bool SM_SMARTFAN::writeSafetyTemp(uint8_t temperature)
{
	if (!isV3Card())
		return false;
	if (temperature < SM_SMARTFAN_SAFETY_TEMP_MIN
		|| temperature > SM_SMARTFAN_SAFETY_TEMP_MAX)
		return false;
	return SM_SMARTFAN_OK == writeByte(SM_SMARTFAN_I2C_MEM_INT_TEMP_FS, temperature);
}

int SM_SMARTFAN::readSafetyTemp()
{
	uint8_t val = 0;

	if (!isV3Card())
		return -273;
	if (SM_SMARTFAN_OK != readByte(SM_SMARTFAN_I2C_MEM_INT_TEMP_FS, &val))
		return -273;
	return val;
}

bool SM_SMARTFAN::writeLedBlink(bool blink)
{
	if (!isV3Card())
		return false;
	// reverse logic: the register holds "blink off"
	return SM_SMARTFAN_OK == writeByte(SM_SMARTFAN_I2C_MEM_BLINK_OFF, blink ? 0 : 1);
}

int SM_SMARTFAN::readLedBlink()
{
	uint8_t val = 0;

	if (!isV3Card())
		return -1;
	if (SM_SMARTFAN_OK != readByte(SM_SMARTFAN_I2C_MEM_BLINK_OFF, &val))
		return -1;
	return val != 0 ? 0 : 1;
}

bool SM_SMARTFAN::writeStopTime(uint16_t seconds)
{
	if (!isV3Card())
		return false;
	if (seconds < SM_SMARTFAN_STOP_INT_MIN || seconds > SM_SMARTFAN_STOP_INT_MAX)
		return false;
	return SM_SMARTFAN_OK == writeWord(SM_SMARTFAN_I2C_MEM_TIME_TO_STOP_SET, seconds);
}

long SM_SMARTFAN::readStopRemaining()
{
	uint16_t val = 0;

	if (!isV3Card())
		return -1;
	if (SM_SMARTFAN_OK != readWord(SM_SMARTFAN_I2C_MEM_TIME_TO_STOP_REM, &val))
		return -1;
	return val;
}

bool SM_SMARTFAN::readHardwareVersion(uint8_t *major, uint8_t *minor)
{
	uint8_t buff[2];

	if (major == NULL || minor == NULL || !_detected)
		return false;
	if (_hwV4)
	{
		*major = 4;
		*minor = 0;
		return true;
	}
	if (SM_SMARTFAN_OK != readBuff(SM_SMARTFAN_I2C_MEM_REVISION_HW_MAJOR_ADD, buff, 2))
		return false;
	*major = buff[0];
	*minor = buff[1];
	return true;
}

bool SM_SMARTFAN::readFirmwareVersion(uint8_t *major, uint8_t *minor)
{
	uint8_t buff[2];

	if (major == NULL || minor == NULL || !isV3Card())
		return false;
	if (SM_SMARTFAN_OK != readBuff(SM_SMARTFAN_I2C_MEM_REVISION_MAJOR_ADD, buff, 2))
		return false;
	*major = buff[0];
	*minor = buff[1];
	return true;
}

/*
 ***************** I2C access functions ****************************
 * Multi-byte values are little endian, as on the card.
 */
int SM_SMARTFAN::writeBuff(uint8_t add, uint8_t *buff, uint8_t size)
{
	_wire->beginTransmission(_hwAdd);
	_wire->write(add);
	for (uint8_t i = 0; i < size; i++)
		_wire->write(buff[i]);
	return _wire->endTransmission();
}

int SM_SMARTFAN::readBuff(uint8_t add, uint8_t *buff, uint8_t size)
{
	if (buff == NULL)
		return -1;
	_wire->beginTransmission(_hwAdd);
	_wire->write(add);
	if (_wire->endTransmission() != 0)
		return -1;
	return readRaw(buff, size);
}

// read without sending a register address first
int SM_SMARTFAN::readRaw(uint8_t *buff, uint8_t size)
{
	if (buff == NULL)
		return -1;
	_wire->requestFrom(_hwAdd, size);
	if (_wire->available() < size)
		return -1;
	for (uint8_t i = 0; i < size; i++)
		buff[i] = _wire->read();
	return 0;
}

int SM_SMARTFAN::writeByte(uint8_t add, uint8_t value)
{
	return writeBuff(add, &value, 1);
}

int SM_SMARTFAN::writeWord(uint8_t add, uint16_t value)
{
	uint8_t buff[2];

	buff[0] = (uint8_t)(value & 0xff);
	buff[1] = (uint8_t)(value >> 8);
	return writeBuff(add, buff, 2);
}

int SM_SMARTFAN::readByte(uint8_t add, uint8_t *value)
{
	return readBuff(add, value, 1);
}

int SM_SMARTFAN::readWord(uint8_t add, uint16_t *value)
{
	uint8_t buff[2];

	if (value == NULL)
		return -1;
	if (0 != readBuff(add, buff, 2))
		return -1;
	*value = (uint16_t)buff[0] | ((uint16_t)buff[1] << 8);
	return 0;
}
