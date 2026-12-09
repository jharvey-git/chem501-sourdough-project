#include "ArduinoMqttClient.h"
#include "Arduino_BHY2Host.h"
#include "WiFiNINA.h"
#include "arduino_secrets.h" // private WiFi and broker information

WiFiClient wifiClient;
MqttClient mqttClient(wifiClient);

Sensor temp(SENSOR_ID_TEMP);
Sensor hum(SENSOR_ID_HUM);
Sensor gas(SENSOR_ID_GAS);
SensorBSEC bsec(SENSOR_ID_BSEC);

unsigned long lastPublish = 0;
float prevTemp = -1.0;
float prevHum = -1.0;
float prevGas = -1.0;
float prevBvoc = -1.0; // track previous readings of sensors
int staleCycles = 0;   // track frozen readings 

// connect to nicla, wait 5s, then switch on sensors one by one with 1s gaps
void startNicla() {
  BHY2Host.begin();
  delay(5000);

  temp.begin();
  delay(1000);
  hum.begin();
  delay(1000);
  gas.begin();
  delay(1000);
  bsec.begin();
  delay(1000);
}

// connect to wifi then MQTT
void connect() {
  if (WiFi.status() != WL_CONNECTED) {
    WiFi.begin(SECRET_SSID, SECRET_PASS);
    unsigned long start = millis();

    // wait 10s for wifi connection and update host while waiting
    while (WiFi.status() != WL_CONNECTED && millis() - start < 10000) {
      BHY2Host.update();
      delay(250);
    }
  }
  // attempt mqtt connection if wifi connected 
  if (WiFi.status() == WL_CONNECTED && !mqttClient.connected()) {
    BHY2Host.update();
    mqttClient.connect(SECRET_SERVER, 1883);
  }
}

// publish values to topics and update host either side 
void publish(const char* topic, float val, int decimals) {
  BHY2Host.update();
  mqttClient.beginMessage(topic);
  mqttClient.print(val, decimals);
  mqttClient.endMessage();
  BHY2Host.update();
}

void setup() {
  Serial.begin(115200);
  startNicla(); // connect to nicla and switch on sensors as above 
  connect();    
}

void loop() {
  mqttClient.poll();
  BHY2Host.update();

  // 10 s logging interval
  if (millis() - lastPublish >= 10000) {
    lastPublish = millis();

    float t = temp.value();
    float h = hum.value();
    float g = gas.value();
    float bvoc = bsec.b_voc_eq();
    int acc = bsec.accuracy();

    // restart any sensor that reads 0 (bsec bvoc only after 2 min)
    if (t == 0) temp.begin();
    if (h == 0) hum.begin();
    if (g == 0) gas.begin();
    if (millis() > 120000 && bvoc == 0) bsec.begin();

    // increase stale count if all values are frozen
    if (t == prevTemp && h == prevHum && g == prevGas && bvoc == prevBvoc) {
      staleCycles++;
    } else {
      staleCycles = 0;
    }

    // if all are frozen for 3 mins reconnect nicla and restart all sensors
    if (staleCycles >= 18) {
      Serial.println("Frozen for 3 mins: rebooting...");
      startNicla();

      // reset counts
      staleCycles = 0;
      prevTemp = -1.0;
      prevHum = -1.0;
      prevGas = -1.0;
      prevBvoc = -1.0;
      return; // don't publish or print to serial
    }

    // reconnect wifi and mqtt if disconnect happens
    if (WiFi.status() != WL_CONNECTED || !mqttClient.connected()) {
      connect();
    }

    // print data to serial monitor for troubleshooting/observation
    Serial.print("Gas: "); Serial.print(g, 0);
    Serial.print(" | bVOC: "); Serial.print(bvoc, 3);
    Serial.print(" (Acc: "); Serial.print(acc); Serial.print(")");
    Serial.print(" | Temp: "); Serial.print(t, 2);
    Serial.print(" | Hum: "); Serial.println(h, 2);

    // only publish if connected to mqtt and values aren't zero (all bar bsec accuracy)
    if (mqttClient.connected()) {
      if (g > 0) publish("sourdough/gas", g, 0);
      if (bvoc > 0) publish("sourdough/bvoc", bvoc, 3);
      publish("sourdough/bsec_accuracy", acc, 0);
      if (t != 0) publish("sourdough/temp", t, 2);
      if (h > 0) publish("sourdough/hum", h, 2);
    }

    // store loops previous values for frozen/stale check
    prevTemp = t;
    prevHum = h;
    prevGas = g;
    prevBvoc = bvoc;
  }
}