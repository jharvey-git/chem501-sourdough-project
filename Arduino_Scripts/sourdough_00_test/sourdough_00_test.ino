#include "Arduino_BHY2Host.h"

const unsigned long LOG_INTERVAL_MS = 2000;   // 2 second log interval 

Sensor temp(SENSOR_ID_TEMP);
Sensor hum(SENSOR_ID_HUM);
Sensor gas(SENSOR_ID_GAS);

void setup() {
  Serial.begin(115200);
  BHY2Host.begin();
  temp.begin();
  hum.begin();
  gas.begin();
}

void loop() {
  static unsigned long last = 0;
  static bool headerSent = false;

  BHY.update();

  if (millis() - last >= LOG_INTERVAL_MS) {
    last = millis();

    // print the header line every time a serial connection opens 
    if (!headerSent && Serial) {
      Serial.println("millis,temp_C,hum_pct,gas_ohm");
      headerSent = true;
    }

    Serial.print(last);              Serial.print(',');
    Serial.print(temp.value(), 2);   Serial.print(',');
    Serial.print(hum.value(), 2);    Serial.print(',');
    Serial.println(gas.value(), 0);
  }
}
