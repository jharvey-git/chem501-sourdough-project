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

// store sensor values as spearate topics for mqtt publishing
const char topicTemp[]     = "sourdough/Temperature";
const char topicHum[]      = "sourdough/Humidity";
const char topicGas[]      = "sourdough/Gas";
const char topicVOC[]      = "sourdough/b-VOC";
const char topicCO2[]      = "sourdough/e-CO2";            
const char topicIAQ[]      = "sourdough/IAQ";             
const char topicIAQs[]     = "sourdough/static-IAQ";      
const char topicAccuracy[] = "sourdough/BSEC_Accuracy";  
const char topicCompT[]    = "sourdough/comp-Temperature"; 
const char topicCompH[]    = "sourdough/comp-Humidity";    

const long interval = 5000; // 5s logging interval
unsigned long previousMillis = 0;

Sensor temp(SENSOR_ID_TEMP);
Sensor hum(SENSOR_ID_HUM);
Sensor gas(SENSOR_ID_GAS);
SensorBSEC bsec(SENSOR_ID_BSEC); // include BSEC sensor for additional topics listed above

void setup() {
  Serial.begin(115200);

  BHY2Host.begin();
  waitAndUpdate(2000); // allow mkr host and nicla to boot up for 2s without pausing completely 

  temp.begin();
  hum.begin();
  gas.begin();
  bsec.begin();

  waitAndUpdate(3000); // allow sensors 3s to boot up switching on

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

    float tempVal = temp.value();
    float humVal  = hum.value();
    float gasVal  = gas.value();

    float bvocVal = bsec.b_voc_eq();
    float co2Val  = bsec.co2_eq();
    float iaqVal  = bsec.iaq();
    float iaqsVal = bsec.iaq_s();
    float accVal  = bsec.accuracy();
    float compT   = bsec.comp_t();
    float compH   = bsec.comp_h();

    // print data to serial monitor for troubleshooting/observation 
    Serial.print("Temp: "); Serial.print(tempVal, 2);
    Serial.print(" C | Hum: "); Serial.print(humVal, 2);
    Serial.print(" % | Gas: "); Serial.print(gasVal, 0);
    Serial.println(" Ohm");

    Serial.print("bVOC: "); Serial.print(bvocVal, 2);
    Serial.print(" ppm | eCO2: "); Serial.print(co2Val, 0);
    Serial.print(" ppm | IAQ: "); Serial.print(iaqVal, 0);
    Serial.print(" | sIAQ: "); Serial.print(iaqsVal, 0);
    Serial.print(" | Accuracy: "); Serial.println(accVal, 0);

    Serial.print("Comp Temp: "); Serial.print(compT, 2);
    Serial.print(" C | Comp Hum: "); Serial.print(compH, 2);
    Serial.println(" %\n");

    // publish values if not zeros 
    if (tempVal != 0) publishValue(topicTemp, tempVal, 2);
    if (humVal != 0)  publishValue(topicHum, humVal, 2);
    if (gasVal != 0)  publishValue(topicGas, gasVal, 0);
    if (co2Val != 0 || iaqVal != 0) { // starts publishing once bsec is outputting, checked by CO2 and IAQ vals for zeros
      publishValue(topicVOC, bvocVal, 2);
      publishValue(topicCO2, co2Val, 0);
      publishValue(topicIAQ, iaqVal, 0);
      publishValue(topicIAQs, iaqsVal, 0);
      publishValue(topicAccuracy, accVal, 0);
      publishValue(topicCompT, compT, 2);
      publishValue(topicCompH, compH, 2);
    }
  }
}

// send each reading to each topic with correspodning decimal places outline above 
void publishValue(const char* topic, float value, int decimals) {
  mqttClient.beginMessage(topic);
  mqttClient.print(value, decimals);
  mqttClient.endMessage();
}

// replace delay() to keep receiving values from nicla during 3s wait for updated values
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
    Serial.print("Attempting to connect to WiFi: ");
    Serial.println(ssid);
    WiFi.begin(ssid, pass);
    delay(5000);  // allow time for connection to wifi
  }

  Serial.println("WiFi connected"); // print to serial when WiFi connects

  while (!mqttClient.connect(broker, port)) {
    Serial.print("MQTT connection failed. Error: ");
    Serial.println(mqttClient.connectError());
    waitAndUpdate(5000);  // allow time for connection to broker
  }

  Serial.println("MQTT broker connected"); // print to serial when MQTT connected 
}