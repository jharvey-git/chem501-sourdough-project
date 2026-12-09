#include "Arduino_BHY2Host.h"

Sensor temp(SENSOR_ID_TEMP);
Sensor hum(SENSOR_ID_HUM);
Sensor gas(SENSOR_ID_GAS);

void setup() {
  Serial.begin(115200);
  BHY2Host.begin();
  delay(5000); // allow the MKR host (and nicla) 5 seconds to boot up before sensors 

// allow each sensor a second to boot up before staring the next 
  temp.begin();
  delay(1000);
  hum.begin();
  delay(1000);
  gas.begin();
  delay(1000);
}

void loop() {
  static unsigned long last = 0;
  static bool headerSent = false;
  BHY2Host.update();

  if (millis() - last >= 10000) { // print values over serial every 10 seconds
    last = millis();

    // restart the sensors if they start giving zeros
    if (temp.value() == 0) temp.begin();
    if (hum.value()  == 0) hum.begin();
    if (gas.value()  == 0) gas.begin();

    // send header after every serial connection / reconnect
    if (!headerSent && Serial) {
      Serial.println("millis,temp_C,hum_pct,gas_ohm");
      headerSent = true;
    }
    
    // prints lines over serial with each having time elapsed in milliseconds, temperature (2dp), humidity (2dp) and gas (whole num)
    Serial.print(last);              Serial.print(',');
    Serial.print(temp.value(), 2);   Serial.print(',');
    Serial.print(hum.value(), 2);    Serial.print(',');
    Serial.println(gas.value(), 0);
  }
}
