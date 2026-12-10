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
const char topicCompT[] = "Hsourdough/comp-Temperature";
const char topicGas[] = "Hsourdough/Gas";
const char topicVOC[] = "Hsourdough/b-VOC";
const char topicCO2[] = "Hsourdough/e-CO2";
const char topicIAQ[] = "Hsourdough/IAQ";
const char topicIAQs[] = "Hsourdough/static-IAQ";
const char topicAccuracy[] = "Hsourdough/BSEC_Accuracy";

const long interval = 60000;
unsigned long previousMillis = 0;
 
Sensor temp(SENSOR_ID_TEMP);
Sensor gas(SENSOR_ID_GAS);
SensorBSEC bsec(SENSOR_ID_BSEC);
 
void setup() {
  Serial.begin(115200);
 
  BHY2Host.begin();
  waitAndUpdate(2000);
 
  temp.begin();
  gas.begin();
  bsec.begin();
 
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
    float compT = bsec.comp_t();
    float gasVal = gas.value();
    float bvocVal = bsec.b_voc_eq();
    float co2Val = bsec.co2_eq();
    float iaqVal = bsec.iaq();
    float iaqsVal = bsec.iaq_s();
    float accVal = bsec.accuracy();
 
    Serial.print("Temp: "); Serial.print(tempVal, 2);
    Serial.print(" | Comp Temp: "); Serial.print(compT, 2);
    Serial.print(" | Gas: "); Serial.print(gasVal, 0);
    Serial.print(" | bVOC: "); Serial.print(bvocVal, 2);
    Serial.print(" | eCO2: "); Serial.print(co2Val, 0);
    Serial.print(" | IAQ: "); Serial.print(iaqVal, 0);
    Serial.print(" | sIAQ: "); Serial.print(iaqsVal, 0);
    Serial.print(" | Accuracy: "); Serial.println(accVal, 0);
    Serial.println();
 
    if (tempVal != 0) publishValue(topicTemp, tempVal, 2);
    if (gasVal != 0) {publishValue(topicGas, gasVal, 0);}

    if (co2Val != 0 || iaqVal != 0) {
      publishValue(topicVOC, bvocVal, 2);
      publishValue(topicCO2, co2Val, 0);
      publishValue(topicIAQ, iaqVal, 0);
      publishValue(topicIAQs, iaqsVal, 0);
      publishValue(topicAccuracy, accVal, 0);
      publishValue(topicCompT, compT, 2);
    }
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