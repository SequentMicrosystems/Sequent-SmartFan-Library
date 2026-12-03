/*!
 * @file SM_SMARTFAN.h
 *
 * Designed specifically to work with the Sequent Microsystems
 * Smart Fan HAT for Raspberry Pi
 *
 * ----> https://sequentmicrosystems.com/products/smart-fan-hat-for-raspberry-pi
 *
 *   This card uses I2C to communicate.
 *   Register map and behaviour ported from the SmartFan-rpi driver:
 *   https://github.com/SequentMicrosystems/SmartFan-rpi
 *
 *   Written for Sequent Microsystems
 *
 *   Software License Agreement (MIT License)
 *
 *  Copyright (c) 2026, Sequent Microsystems
 *
 */
#ifndef __SM_SMARTFAN__
#define __SM_SMARTFAN__

#include <Arduino.h>
#include <Wire.h>

#define SM_SMARTFAN_FAN_PWM_MAX 100
#define SM_SMARTFAN_FAN_PWM_MIN 0

#define SM_SMARTFAN_SAFETY_TEMP_MIN 30
#define SM_SMARTFAN_SAFETY_TEMP_MAX 80

#define SM_SMARTFAN_STACK_MIN 0
#define SM_SMARTFAN_STACK_MAX 1

#define SM_SMARTFAN_STOP_INT_MIN 1
#define SM_SMARTFAN_STOP_INT_MAX 65000

// Cards up to hardware version 3 have a processor at SLAVE_OWN_ADDRESS_BASE + stack.
// Hardware version 4 has no processor: the fan power is set by a digital
// potentiometer at SLAVE_ALT_ADDRESS_BASE + (stack ^ 1).
#define SM_SMARTFAN_SLAVE_OWN_ADDRESS_BASE 0x03
#define SM_SMARTFAN_SLAVE_ALT_ADDRESS_BASE 0x2C

// Raspberry Pi GPIO (BCM numbering) that enables the fan on hardware version 4,
// header pin 32. See setEnablePin().
#define SM_SMARTFAN_FAN_V4_ENABLE_PIN 12

typedef enum
{
	SM_SMARTFAN_I2C_MEM_FAN_POWER = 0,
	SM_SMARTFAN_I2C_MEM_BLINK_OFF,
	SM_SMARTFAN_I2C_MEM_INT_TEMP,
	SM_SMARTFAN_I2C_MEM_INT_TEMP_FS,
	SM_SMARTFAN_I2C_MEM_TEMP_SAFETY,
	SM_SMARTFAN_I2C_MEM_TIME_TO_STOP_SET, //2bytes
	SM_SMARTFAN_I2C_MEM_TIME_TO_STOP_REM = SM_SMARTFAN_I2C_MEM_TIME_TO_STOP_SET + 2,
	SM_SMARTFAN_I2C_MEM_BUTTON_STATE = SM_SMARTFAN_I2C_MEM_TIME_TO_STOP_REM + 2,
	SM_SMARTFAN_I2C_MEM_BUTTON_LATCH,
	SM_SMARTFAN_I2C_MEM_BUTTON_INT_DISABLE,

	SM_SMARTFAN_I2C_MEM_REVISION_HW_MAJOR_ADD = 100,
	SM_SMARTFAN_I2C_MEM_REVISION_HW_MINOR_ADD,
	SM_SMARTFAN_I2C_MEM_REVISION_MAJOR_ADD,
	SM_SMARTFAN_I2C_MEM_REVISION_MINOR_ADD,

	SM_SMARTFAN_SLAVE_BUFF_SIZE,
} SM_SMARTFAN_I2C_MEM_ADD;

/*!
 * @brief SM_SMARTFAN class
 */
class SM_SMARTFAN
{
public:
	/*!
	 * @brief Class constructor.
	 * @param stack - stack level of the card [0..1]
	 * @param wire - I2C bus to use (default Wire)
	 */
	SM_SMARTFAN(uint8_t stack = 0, TwoWire *wire = &Wire);

	/*!
	 * @brief Check card presence. As the RPi driver does, first read the firmware
	 *        version register at the processor address (hardware up to version 3);
	 *        if that fails, read one byte from the potentiometer at the alternate
	 *        address (hardware version 4).
	 * @param initWire - call wire->begin() first; pass false if you already
	 *        started the bus yourself (e.g. Wire.begin(sda, scl) on ESP32)
	 * @return Returns true if the card is detected
	 */
	bool begin(bool initWire = true);

	/*!
	 * @brief Return card existence status
	 * @return Returns true if the card is present
	 */
	bool isAlive();

	/*!
	 * @brief Tell if begin() found a hardware version 4 card (alternate address).
	 *        On these cards only the fan power can be set and read.
	 * @return true for hardware version 4
	 */
	bool isHwV4();

	/*!
	 * @brief Set the Arduino pin wired to the fan enable line of hardware version 4
	 *        cards (Raspberry Pi GPIO12, header pin 32; ESP32 GPIO25 on the ESP32-Pi).
	 *        When set, writePower() drives it high for power > 0 and low for 0, as the
	 *        RPi driver does. Not used on older cards.
	 * @param pin - Arduino pin number, -1 (default) to not drive any pin
	 * @return Returns true
	 */
	bool setEnablePin(int8_t pin);

	/*!
	 * @brief Set the fan power
	 * @param power - fan power in percent [0..100]
	 * @return Returns true if successful
	 */
	bool writePower(uint8_t power);

	/*!
	 * @brief Read the fan power
	 * @return fan power in percent [0..100] or -1 on error
	 */
	int readPower();

	/*!
	 * @brief Read the fan processor internal temperature (not on hardware version 4)
	 * @return temperature in degrees Celsius, -273 on error
	 */
	int readTemperature();

	/*!
	 * @brief Set the safety temperature: if the fan processor temperature exceeds
	 *        this value the fan runs at 100% (not on hardware version 4)
	 * @param temperature - degrees Celsius [30..80]
	 * @return Returns true if successful
	 */
	bool writeSafetyTemp(uint8_t temperature);

	/*!
	 * @brief Read the safety temperature (not on hardware version 4)
	 * @return temperature in degrees Celsius, -273 on error
	 */
	int readSafetyTemp();

	/*!
	 * @brief Turn the fan LED blinking on or off (not on hardware version 4)
	 * @param blink - true: LED blinking on
	 * @return Returns true if successful
	 */
	bool writeLedBlink(bool blink);

	/*!
	 * @brief Read the fan LED blinking status (not on hardware version 4)
	 * @return 1 if blinking is on, 0 if off, -1 on error
	 */
	int readLedBlink();

	/*!
	 * @brief Run the fan at 100% for the given time, then stop (not on hardware version 4)
	 * @param seconds - [1..65000]
	 * @return Returns true if successful
	 */
	bool writeStopTime(uint16_t seconds);

	/*!
	 * @brief Read the time until the fan stops (not on hardware version 4)
	 * @return seconds or -1 on error
	 */
	long readStopRemaining();

	/*!
	 * @brief Read the card hardware version. Hardware version 4 cards return 4.0
	 *        without reading the card, as the RPi driver does.
	 * @param major - pointer to store the major version
	 * @param minor - pointer to store the minor version
	 * @return Returns true if successful
	 */
	bool readHardwareVersion(uint8_t *major, uint8_t *minor);

	/*!
	 * @brief Read the card firmware version (not on hardware version 4, which has no processor)
	 * @param major - pointer to store the major version
	 * @param minor - pointer to store the minor version
	 * @return Returns true if successful
	 */
	bool readFirmwareVersion(uint8_t *major, uint8_t *minor);

private:
	uint8_t _stack;
	uint8_t _hwAdd;
	bool _detected;
	bool _hwV4;
	int8_t _enPin;
	TwoWire *_wire;
	bool isV3Card();
	int writeBuff(uint8_t add, uint8_t *buff, uint8_t size);
	int readBuff(uint8_t add, uint8_t *buff, uint8_t size);
	int readRaw(uint8_t *buff, uint8_t size);
	int writeByte(uint8_t add, uint8_t value);
	int writeWord(uint8_t add, uint16_t value);
	int readByte(uint8_t add, uint8_t *value);
	int readWord(uint8_t add, uint16_t *value);
};

#endif //__SM_SMARTFAN__
