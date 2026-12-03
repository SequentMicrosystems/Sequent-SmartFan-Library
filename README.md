# Sequent-SmartFan-Library
Arduino library for Sequent Microsystems [Smart Fan HAT for Raspberry Pi](https://sequentmicrosystems.com/products/smart-fan-hat-for-raspberry-pi)

The register map and behaviour are ported from the card's Raspberry Pi driver, [SmartFan-rpi](https://github.com/SequentMicrosystems/SmartFan-rpi).

> **Hardware version 4:** `begin()` first looks for the fan processor at I2C address 0x03 + stack. If it does not answer, it looks for the hardware version 4 card at the alternate address 0x2C + (stack XOR 1), as the RPi driver does. Hardware version 4 has no processor: only the fan power can be set and read, and the fan is enabled by header pin 32 (Raspberry Pi GPIO12). Wire that pin to a free Arduino pin and pass it to `setEnablePin()` (on the ESP32-Pi header pin 32 is ESP32 GPIO25).

## Install
### Library manager
Go to **Tools**>>**Manage Libraries..** menu and search for *SM_SMARTFAN* and click install
### Manual install
To download click <>Code > [Download ZIP](https://github.com/SequentMicrosystems/Sequent-SmartFan-Library/archive/refs/heads/main.zip) button from the main [page](https://github.com/SequentMicrosystems/Sequent-SmartFan-Library), rename the uncompressed folder to "SM_SMARTFAN"
and copy to the libraries subdirectory of your sketchbook directory ("This PC > Documents > Arduino > libraries" for a Windows PC
 or "Home > arduino > libraries" on Linux PC). Now launch the Arduino environment. If you open the Sketch > Include Library menu, you should see SM_SMARTFAN inside.
 The library will be compiled with sketches that use it. Open an arduino sketch, go to File > Examples > SM_SMARTFAN > and choose your example to run.

## Usage
There are three ways to control the Smart Fan HAT from the Arduino environment.

### Method 1: Using any Arduino controller
You can use this method with any Arduino card with an I2C port by connecting I2C-SDA, I2C-SCL, +5V and GND, as shown in the following table.

| SIGNAL | PIN# |CONN| PIN# | SIGNAL|
|---|---|---|---|---|
| | --1 | O - O | 2-- |  +5V |
| I2C-SDA | --3| O - O | 4-- |  +5V |
| I2C-SCL |-- 5|O - O| 6--|  GND |
|  |-- 7|O - O| 8--||
| GND |-- 9|O - O|10--||
| |--11|O - O|12--||
| |--13|O - O|14--| GND|
| |--15|O - O|16--||
||--17|O - O|18--||
||--19|O - O|20--|  GND|
||--21|O - O|22--||
||--23|O - O|24--||
|GND |--25|O - O|26--||
||--27|O - O|28--||
||--29|O - O|30--|  GND|
||--31|O - O|32--| FAN ENABLE (hw v4)|
||--33|O - O|34--|  GND|
||--35|O - O|36--||
||--37|O - O|38--||
|GND |--39|O - O|40--||

### Method 2: Using the SM Arduino Raspberry Pi Replacement Kit
Sequent Microsystems [Arduino Uno, Nano, Teensy, Feather or ESP32 Raspberry Pi Replacement Kit](https://sequentmicrosystems.com/products/raspberry-pi-replacement-card) is an inexpensive adapter which can be used to control any of our HATs using Uno, Nano, Teensy, Feather or ESP32. Plug the Smart Fan HAT into the 40 pin connector of the adapter and write your Arduino software.

### Method 3: Using the SM ESP32-Pi Raspberry Pi Alternative Card
ESP32-Pi is a Raspberry Pi alternate solution that can directly control the Smart Fan HAT.
In your sketchbook set the board type to DOIT ESP32 DEVKIT V1: Tool >> Board >> ESP32 Arduino >> DOIT ESP32 DEVKIT V1

If you start the I2C bus yourself (for example `Wire.begin(sda, scl)` on an ESP32), call `card.begin(false)` so the library does not restart it.

## Examples
- **power**: detect the card, print the hardware and firmware version, ramp the fan power up and down.
- **settings**: safety temperature, LED blinking, run-then-stop timer and processor temperature (hardware up to version 3).

## Functions prototypes
Methods marked "v3" are not available on hardware version 4 cards and return an error there.

```C++
SM_SMARTFAN(uint8_t stack = 0, TwoWire *wire = &Wire); // stack level [0..1]
bool begin(bool initWire = true);  // detect the card, returns true if found
bool isAlive();                    // card detected by begin()
bool isHwV4();                     // hardware version 4 card found at the alternate address
bool setEnablePin(int8_t pin);     // Arduino pin wired to header pin 32 (hw v4 fan enable), -1 = none

// Fan power
bool writePower(uint8_t power);    // percent [0..100]
int readPower();                   // percent, -1 on error

// Temperatures (v3), degrees Celsius
int readTemperature();             // fan processor temperature, -273 on error
bool writeSafetyTemp(uint8_t temperature); // [30..80], above it the fan runs at 100%
int readSafetyTemp();              // -273 on error

// LED (v3)
bool writeLedBlink(bool blink);
int readLedBlink();                // 1 = blinking, 0 = off, -1 on error

// Run at 100% for a time, then stop (v3)
bool writeStopTime(uint16_t seconds); // [1..65000]
long readStopRemaining();          // seconds, -1 on error

// Board info
bool readHardwareVersion(uint8_t *major, uint8_t *minor); // 4.0 for hardware version 4
bool readFirmwareVersion(uint8_t *major, uint8_t *minor); // v3
```
