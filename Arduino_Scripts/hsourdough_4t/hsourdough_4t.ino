#include "ArduinoMqttClient.h"
#include "Arduino.h"
#include "Arduino_BHY2Host.h"
#include "WiFiNINA.h"
#include "arduino_secrets.h"
 
char ssid[] = SECRET_SSID;
char pass[] = SECRET_PASS;
 
WiFiClient wifiClient;
MqttClient mqttClient(wifiClient);
 
const char broker[] = SECRET_SERVER;
int port = 1883;
 
const char topicTemp[] = "Hsourdough/Temperature";
const char topicGas[] = "Hsourdough/Gas";
const char topicHum[] = "Hsourdough/Humidity";
const char topicBaro[] = "Hsourdough/Pressure";

const long interval = 60000;
unsigned long previousMillis = 0;
 
Sensor temp(SENSOR_ID_TEMP);
Sensor gas(SENSOR_ID_GAS);
Sensor hum(SENSOR_ID_HUM);
Sensor baro(SENSOR_ID_BARO);
 
void setup() {
  Serial.begin(115200);
 
  BHY2Host.begin();
  waitAndUpdate(2000);
 
  temp.begin();
  gas.begin();
  hum.begin();
  baro.begin();
 
  waitAndUpdate(3000);
 
  connectWiFiAndBroker();
}
 
void loop() {
  if (WiFi.status() != WL_CONNECTED || !mqttClient.connected()) {
    connectWiFiAndBroker();
  }
 
  mqttClient.poll();
  BHY2Host.update();
 
  unsigned long currentMillis = millis();
 
  if (currentMillis - previousMillis >= interval) {
    previousMillis = currentMillis;
 
    float tempVal = temp.value();
    float gasVal = gas.value();
    float humVal = hum.value();
    float baroVal = baro.value();
 
    Serial.print("Temp: "); Serial.print(tempVal, 2);
    Serial.print(" | Gas: "); Serial.print(gasVal, 0);
    Serial.print(" | Hum: "); Serial.print(humVal, 0);
    Serial.print(" | Baro: "); Serial.print(baroVal, 0);
    Serial.println();
 
    if (tempVal != 0) publishValue(topicTemp, tempVal, 2);
    if (gasVal != 0) publishValue(topicGas, gasVal, 0);
    if (humVal != 0) publishValue(topicHum, humVal, 0);
    if (baroVal != 0) publishValue(topicBaro, baroVal, 0);
  }
}
 
void publishValue(const char* topic, float value, int decimals) {
  mqttClient.beginMessage(topic);
  mqttClient.print(value, decimals);
  mqttClient.endMessage();
 
}
void waitAndUpdate(unsigned long ms) {
  unsigned long start = millis();
  while (millis() - start < ms) {
    BHY2Host.update();
    delay(10);
  }
}
void connectWiFiAndBroker() {
  mqttClient.stop();
 
  while (WiFi.status() != WL_CONNECTED) {
    Serial.print("Attempting WiFi connection: ");
    Serial.println(ssid);
    WiFi.begin(ssid, pass);
    waitAndUpdate(5000);
  }
 
  Serial.println("WiFi connected!");
 
  while (!mqttClient.connect(broker, port)) {
    Serial.print("MQTT connection failed! Error:");
    Serial.println(mqttClient.connectError());
    waitAndUpdate(3000);
  }
 
  Serial.println("MQTT broker connected!");
  Serial.println();
}