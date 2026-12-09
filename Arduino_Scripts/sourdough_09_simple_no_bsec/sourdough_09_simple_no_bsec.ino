#include "ArduinoMqttClient.h"
#include "Arduino_BHY2Host.h"
#include "WiFiNINA.h"
#include "arduino_secrets.h" // private WiFi and broker information

WiFiClient wifiClient;
MqttClient mqttClient(wifiClient);

Sensor temp(SENSOR_ID_TEMP);
Sensor hum(SENSOR_ID_HUM);
Sensor gas(SENSOR_ID_GAS);

// connect to wifi then MQTT if not already connected
void ensureConnected() {
  if (WiFi.status() != WL_CONNECTED) {
    WiFi.begin(SECRET_SSID, SECRET_PASS);
    unsigned long start = millis();

    // wait 10s for wifi connection and update host while waiting
    while (WiFi.status() != WL_CONNECTED && millis() - start < 10000) {
      BHY2Host.update();
      delay(250);
    }
  }
  // attempt broker connection if wifi is connected 
  if (WiFi.status() == WL_CONNECTED && !mqttClient.connected()) {
    mqttClient.connect(SECRET_SERVER, 1883);
  }
}

// publish values to topics
void publish(const char* topic, float val, int decimals) {
  mqttClient.beginMessage(topic);
  mqttClient.print(val, decimals);
  mqttClient.endMessage();
}

void setup() {
  Serial.begin(115200);

  // connect to nicla and allow 5s to boot up
  BHY2Host.begin();
  delay(5000);

  // switch on sensors one by one with 1s gaps
  temp.begin();
  delay(1000);
  hum.begin();
  delay(1000);
  gas.begin();
  delay(1000);

  // connect to WiFi and MQTT
  ensureConnected();
}

void loop() {
  static unsigned long last = 0;

  BHY2Host.update();

  // 5 s logging interval
  if (millis() - last >= 5000) {
    last = millis();

    float t = temp.value();
    float h = hum.value();
    float g = gas.value();

    // restart any sensor that reads 0
    if (t == 0) temp.begin();
    if (h == 0) hum.begin();
    if (g == 0) gas.begin();

    // print data to serial monitor only if open to minimize crashes 
    if (Serial) {
      Serial.print("Gas: "); Serial.print(g, 0);
      Serial.print(" | Temp: "); Serial.print(t, 2);
      Serial.print(" | Hum: "); Serial.println(h, 2);
    }

    // reconnect wifi and mqtt if disconnect happens
    mqttClient.poll();
    ensureConnected();

    // only publish if connected to mqtt and values aren't zero
    if (mqttClient.connected()) {
      if (t != 0) publish("sourdough/temp", t, 2);
      if (h > 0)  publish("sourdough/hum", h, 2);
      if (g > 0 && g < 10000000) publish("sourdough/gas", g, 0); // ignore large error gas values
    }
  }
}