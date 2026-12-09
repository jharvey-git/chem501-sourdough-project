#include "ArduinoMqttClient.h"
#include "Arduino_BHY2Host.h"
#include "WiFiNINA.h"
#include "arduino_secrets.h" // private WiFi and broker information

WiFiClient wifiClient;
MqttClient mqttClient(wifiClient);

Sensor gas(SENSOR_ID_GAS);   
SensorBSEC bsec(SENSOR_ID_BSEC);
Sensor temp(SENSOR_ID_TEMP);
Sensor hum(SENSOR_ID_HUM);

unsigned long lastPublish = 0;
float prevGas = -1.0;          
float prevTemp = -1.0;  // track previous gas and temp readings
int staleCount = 0;     // track frozen values
int restartAttempts = 0;// track restart attempts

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
  // one attempt at the broker if WiFi is up - if it fails, it tries again next cycle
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
  delay(4000);

  // connect to nicla via eslov wait 1s then switch on sensors one by one to prevent crash or freeze
  BHY2Host.begin(false, NICLA_VIA_ESLOV);
  delay(1000);

  gas.begin();
  delay(500);
  bsec.begin();
  delay(500);
  temp.begin();
  delay(500);
  hum.begin();
  delay(500);

  // connect to WiFi and MQTT
  connect();
}

void loop() {
  mqttClient.poll();
  BHY2Host.update();

  // 5 s logging interval
  if (millis() - lastPublish >= 5000) {
    lastPublish = millis();

    float g = gas.value();        
    float bvoc = bsec.b_voc_eq(); 
    int acc = bsec.accuracy();    
    float t = temp.value();       
    float h = hum.value();        

    // increase stale count when gas or temp is 0 or frozen, if not the reset the counts
    if (g == 0 || t == 0 || g == prevGas || t == prevTemp) {
      staleCount++;
    } else {
      staleCount = 0;
      restartAttempts = 0;
    }

    // if theres 3 consequetive bad readings, restart all sensors  
    if (staleCount >= 3) {
      restartAttempts++;
      Serial.print("Sensor frozen, recovery attempt: ");
      Serial.println(restartAttempts);

      // switch all sensors off
      gas.end();
      bsec.end();
      temp.end();
      hum.end();
      delay(500);

      // if there was 2 or more restarts in a row, reconnect nicla and host
      if (restartAttempts >= 2) {
        Serial.println("Reset failed, reconnecting Nicla to MKR");
        BHY2Host.begin(false, NICLA_VIA_ESLOV);
        delay(1000);
        restartAttempts = 0;
      }

      // switch them back on one by one
      gas.begin();
      delay(500);
      bsec.begin();
      delay(500);
      temp.begin();
      delay(500);
      hum.begin();
      delay(500);

      // reset counts
      staleCount = 0;
      prevGas = -1.0;
      prevTemp = -1.0;
      return; // dont publish or print to serial 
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

    // only publish if connected to mqtt and values aren't zero (all bar bsec accuracy) or frozen (gas)
    if (mqttClient.connected()) {
      if (g > 0 && g != prevGas) publish("sourdough/gas", g, 0);
      if (bvoc > 0) publish("sourdough/bvoc", bvoc, 3);
      publish("sourdough/bsec_accuracy", acc, 0);
      if (t != 0) publish("sourdough/temp", t, 2);
      if (h > 0) publish("sourdough/hum", h, 2);
    }

    // store loops previous gas and temp for frozen/stale check
    prevGas = g;
    prevTemp = t;
  }
}