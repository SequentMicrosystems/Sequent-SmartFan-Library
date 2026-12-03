/*
  Settings example for Sequent Microsystems Smart Fan HAT
    -->https://github.com/SequentMicrosystems/Sequent-SmartFan-Library

  Reads the fan processor temperature, sets the safety temperature (above it the
  fan runs at 100%), turns the LED blinking off and makes the fan run at full
  power for 30 seconds, then stop. These settings are available on cards up to
  hardware version 3; hardware version 4 only supports the fan power.
  See the power example for the wiring options.
*/
#include <SM_SMARTFAN.h>

SM_SMARTFAN fan(0);

void setup() {
  Serial.begin(115200);
  delay(2000);

  if (!fan.begin()) {
    Serial.println("Smart Fan NOT detected!");
    return;
  }
  if (fan.isHwV4()) {
    Serial.println("Hardware version 4: these settings are not available");
    return;
  }
  fan.writeSafetyTemp(60);
  Serial.print("Safety temperature: ");
  Serial.print(fan.readSafetyTemp());
  Serial.println(" C");

  fan.writeLedBlink(false);
  Serial.print("LED blinking: ");
  Serial.println(fan.readLedBlink() == 1 ? "ON" : "OFF");

  fan.writeStopTime(30); // full power for 30 s, then stop
}

void loop() {
  if (fan.isAlive() && !fan.isHwV4()) {
    Serial.print("Temperature: ");
    Serial.print(fan.readTemperature());
    Serial.print(" C, fan power: ");
    Serial.print(fan.readPower());
    Serial.print("%, seconds until stop: ");
    Serial.println(fan.readStopRemaining());
  }
  delay(5000);
}
