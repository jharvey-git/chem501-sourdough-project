#include "ArduinoMqttClient.h"
#include "Arduino.h"
#include "Arduino_BHY2Host.h"
#include "WiFiNINA.h"
#include "arduino_secrets.h" // private WiFi and broker information

// from arduino_secrets.h
char ssid[] = SECRET_SSID; 
char pass[] = SECRET_PASS;

WiFiClient wifiClient;
MqttClient mqttClient(wifiClient);

const char broker[] = SECRET_SERVER;
int port = 1883;

const char topicTemp[] = "sourdough/Temperature";
const char topicHum[] = "sourdough/Humidity";
const char topicGas[] = "sourdough/Gas";

// send every 10 seconds  
const long interval = 10000;
unsigned long previousMillis = 0;

Sensor temp(SENSOR_ID_TEMP);
Sensor hum(SENSOR_ID_HUM);
Sensor gas(SENSOR_ID_GAS);

void setup() {
  Serial.begin(115200);

  // allow 5s boot up time for nicla and host 
  BHY2Host.begin();
  delay(5000);

  // allow a second between starting each sensor 
  temp.begin();
  delay(1000);
  hum.begin();
  delay(1000);
  gas.begin();
  delay(1000);

  // connect to WiFi and MQTT
  connectWiFiAndBroker();
}

void loop() {
  // reconnect automatically within loop 
  if (WiFi.status() != WL_CONNECTED || !mqttClient.connected()) {
    connectWiFiAndBroker();
  }

  mqttClient.poll();
  BHY2Host.update();

  unsigned long currentMillis = millis();

  if (currentMillis - previousMillis >= interval) {
    previousMillis = currentMillis;

    // restart sensor if it gives zeros
    if (temp.value() == 0) temp.begin();
    if (hum.value()  == 0) hum.begin();
    if (gas.value()  == 0) gas.begin();

    float tempVal = temp.value();
    float humVal = hum.value();
    float gasVal = gas.value();

    // publish data as topics to MQTT server 
    mqttClient.beginMessage(topicTemp);
    mqttClient.print(tempVal, 2);
    mqttClient.endMessage();

    mqttClient.beginMessage(topicHum);
    mqttClient.print(humVal, 2);
    mqttClient.endMessage();

    mqttClient.beginMessage(topicGas);
    mqttClient.print(gasVal, 0);

    mqttClient.endMessage();

    // print data to serial monitor for troubleshooting/observation 
    Serial.print("Temp: "); Serial.print(tempVal, 2);
    Serial.print(" C | Hum: "); Serial.print(humVal, 2);
    Serial.print(" % | Gas: "); Serial.print(gasVal, 0);
    Serial.println(" Ohm");
  }
}

// connect mqtt broker and wifi
void connectWiFiAndBroker() {
  while (WiFi.status() != WL_CONNECTED) {
    Serial.print("Attempting to connect to WiFi: ");
    Serial.println(ssid);
    WiFi.begin(ssid, pass);
    delay(5000); // allow time for connection to wifi
  }

  while (!mqttClient.connect(broker, port)) {
    Serial.print("MQTT connection failed. Error: ");
    Serial.println(mqttClient.connectError());
    delay(5000); // allow time for connection to broker 
  }

  Serial.println("Connected to Wi-Fi and MQTT broker");
}