/*
  Fan power example for Sequent Microsystems Smart Fan HAT
    -->https://github.com/SequentMicrosystems/Sequent-SmartFan-Library
    Requirements: Any arduino card with I2C, Smart Fan HAT from Sequent Microsystems

    Method 1:
      Connect I2C bus, 5V and GND from Arduino card to the Smart Fan HAT, pin map below
     SIGNAL  CONNECTOR    SIGNAL
      ---------------------------
           -- 1|O O| 2--  +5V
   I2C SDA -- 3|O O| 4--  +5V
   I2C SCL -- 5|O O| 6--  GND
           -- 7|O O| 8--
       GND -- 9|O O|10--
           --11|O O|12--
           --13|O O|14--  GND
           --15|O O|16--
           --17|O O|18--
           --19|O O|20--  GND
           --21|O O|22--
           --23|O O|24--
       GND --25|O O|26--
           --27|O O|28--
           --29|O O|30--  GND
           --31|O O|32--  FAN ENABLE (hardware version 4)
           --33|O O|34--  GND
           --35|O O|36--
           --37|O O|38--
       GND --39|O O|40--

    Method 2:
    Use Sequent Microsystems Uno, Nano, Teensy, Feather, ESP32 Raspberry Pi Replacement Kit with your preferred arduino processor
    -->https://sequentmicrosystems.com/products/raspberry-pi-replacement-card

    Method 3:
     Use the Sequent Microsystems ESP32-Pi Raspberry Pi replacement connected directly to the Smart Fan card.
     Set the board type to DOIT ESP32 DEVKIT V1: Tool >> Board >> ESP32 Arduino >> DOIT ESP32 DEVKIT V1
     -->https://sequentmicrosystems.com/products/esp32-pi-low-cost-replacement-for-raspberry-pi

    Hardware version 4 cards also need the fan enable line, header pin 32 (Raspberry Pi GPIO12),
    driven by the Arduino: wire it to a free pin and pass that pin to setEnablePin().
    On the ESP32-Pi header pin 32 is ESP32 GPIO25.
*/
#include <SM_SMARTFAN.h>

SM_SMARTFAN fan(0); // stack level 0

#define FAN_ENABLE_PIN -1 // Arduino pin wired to header pin 32 (hardware version 4 only), -1 if not wired

void setup() {
  Serial.begin(115200);
  delay(2000);

  if (fan.begin()) {
    uint8_t major = 0, minor = 0;
    Serial.print("Smart Fan detected");
    if (fan.readHardwareVersion(&major, &minor)) {
      Serial.print(", hardware ");
      Serial.print(major);
      Serial.print(".");
      Serial.print(minor);
    }
    if (fan.readFirmwareVersion(&major, &minor)) {
      Serial.print(", firmware ");
      Serial.print(major);
      Serial.print(".");
      Serial.print(minor);
    }
    Serial.println();
    fan.setEnablePin(FAN_ENABLE_PIN);
  } else {
    Serial.println("Smart Fan NOT detected!");
  }
}

void loop() {
  if (!fan.isAlive()) {
    return;
  }
  // ramp the fan power up, then turn it off
  for (uint8_t power = 0; power <= 100; power += 25) {
    fan.writePower(power);
    delay(3000);
    Serial.print("Fan power: ");
    Serial.print(fan.readPower());
    Serial.println("%");
  }
  fan.writePower(0);
  delay(5000);
}
