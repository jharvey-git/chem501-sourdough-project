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

// store sensor values as separate topics for mqtt publishing
const char topicGas[] = "sourdough/Gas";
const char topicVOC[] = "sourdough/b-VOC";
const char topicAccuracy[] = "sourdough/BSEC_Accuracy";
const char topicCompT[] = "sourdough/comp-Temperature";
const char topicCompH[] = "sourdough/comp-Humidity";
const char topicRawT[] = "sourdough/Temperature"; 
const char topicRawH[] = "sourdough/Humidity";

const long interval = 5000; // 5 s logging interval
unsigned long previousMillis = 0;

Sensor gas(SENSOR_ID_GAS);
SensorBSEC bsec(SENSOR_ID_BSEC);
Sensor rawTemp(SENSOR_ID_TEMP);
Sensor rawHum(SENSOR_ID_HUM);

void setup() {
  pinMode(LED_BUILTIN, OUTPUT);
  digitalWrite(LED_BUILTIN, HIGH); // LED to show set up in progress

  Serial.begin(115200);
  delay(4000);

  // retry host boot up until valid bsec temp value
  while (true) {
    BHY2Host.begin(false, NICLA_VIA_ESLOV);
    waitAndUpdate(1500); // allow mkr host and nicla to connect without pausing completely

    bsec.begin();
    waitAndUpdate(2000); // allow bsec 2s to start giving values

    // a temperature above 0 shows bsec is working - break from loop
    if (bsec.comp_t() > 0.1) {
      Serial.println("BSEC booted");
      break;
    }

    // bsec still giving 0, wait 1s and retry connection loop
    Serial.println("BSEC did not boot, retrying: ");
    delay(1000);
  }

  // switch on the remaining sensors once BSEC is working
  gas.begin();
  rawTemp.begin();
  rawHum.begin();
  waitAndUpdate(1500); // allow sensors to boot up

  // connect to WiFi and MQTT
  connectWiFiAndBroker();
  digitalWrite(LED_BUILTIN, LOW); // LED off when connected
}

void loop() {
  // reconnect automatically within loop - LED stays on while reconnecting
  if (WiFi.status() != WL_CONNECTED || !mqttClient.connected()) {
    digitalWrite(LED_BUILTIN, HIGH);
    connectWiFiAndBroker();
    digitalWrite(LED_BUILTIN, LOW);
  }

  mqttClient.poll();
  BHY2Host.update();

  unsigned long currentMillis = millis();

  if (currentMillis - previousMillis >= interval) {
    previousMillis = currentMillis;

    digitalWrite(LED_BUILTIN, HIGH); // LED on 

    float gasVal = gas.value();
    float bvocVal = bsec.b_voc_eq();
    float accVal = bsec.accuracy();
    float compT = bsec.comp_t();
    float compH = bsec.comp_h();
    float rawT = rawTemp.value();
    float rawH = rawHum.value();

    // print data to serial monitor for troubleshooting/observation
    Serial.print("Gas: "); Serial.print(gasVal, 0);
    Serial.print(" Ohm | bVOC: "); Serial.print(bvocVal, 2);
    Serial.print(" ppm | Acc: "); Serial.print(accVal, 0);
    Serial.print(" | CompT: "); Serial.print(compT, 2);
    Serial.print(" C | CompH: "); Serial.print(compH, 2);
    Serial.print(" % | RawT: "); Serial.print(rawT, 2);
    Serial.print(" C | RawH: "); Serial.print(rawH, 2);
    Serial.println(" %");

    // publish gas value if not zero
    if (gasVal != 0) publishValue(topicGas, gasVal, 0);

    // publish remaining values - check serial monitor for issues
    publishValue(topicVOC, bvocVal, 2);
    publishValue(topicAccuracy, accVal, 0);
    publishValue(topicCompT, compT, 2);
    publishValue(topicCompH, compH, 2);
    publishValue(topicRawT, rawT, 2);
    publishValue(topicRawH, rawH, 2);

    delay(50); // blinks LED when data is published 
    digitalWrite(LED_BUILTIN, LOW);
  }
}

// send each reading to each topic with corresodning decimal places outlined above
void publishValue(const char* topic, float value, int decimals) {
  mqttClient.beginMessage(topic);
  mqttClient.print(value, decimals);
  mqttClient.endMessage();
}

// replace delay() to keep receiving values from nicla while waiting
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
    waitAndUpdate(5000); // allow time for connection to wifi
  }

  Serial.println("WiFi connected."); // print to serial when WiFi connects

  while (!mqttClient.connect(broker, port)) {
    Serial.print("MQTT connection failed. Error: ");
    Serial.println(mqttClient.connectError());
    waitAndUpdate(3000); // allow time for connection to broker
  }

  Serial.println("MQTT broker connected"); // print to serial when broker connects
}