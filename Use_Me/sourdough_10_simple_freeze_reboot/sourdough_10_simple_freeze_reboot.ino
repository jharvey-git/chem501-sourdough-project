#include "ArduinoMqttClient.h"
#include "Arduino_BHY2Host.h"
#include "WiFiNINA.h"
#include "arduino_secrets.h" // private WiFi and broker information

// sketch 10: finalized and trimmed sketch with no bsec and MKR reset if gas values freeze
WiFiClient wifiClient;
MqttClient mqttClient(wifiClient);

Sensor temp(SENSOR_ID_TEMP);
Sensor hum(SENSOR_ID_HUM);
Sensor gas(SENSOR_ID_GAS);

const unsigned long FREEZE_MS = 180000; // time to pass before resetting MKR if gas value doesn't update
float lastGas = -1;                     
unsigned long lastGasChange = 0; // track previous gas readings and when it last changed 

// connect to wifi then MQTT if not already connected and print updates to monitor for troubleshooting
void ensureConnected() {
  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("Connecting to WiFi:");
    WiFi.begin(SECRET_SSID, SECRET_PASS);
    unsigned long start = millis();

    // wait 10s for wifi connection and update host while waiting
    while (WiFi.status() != WL_CONNECTED && millis() - start < 10000) {
      BHY2Host.update();
      delay(250);
    }
    Serial.println(WiFi.status() == WL_CONNECTED ? "WiFi connected" : "WiFi failed");
  }
  // attempt broker connection once wifi connects and retry if fails and print updates to monitor
  if (WiFi.status() == WL_CONNECTED && !mqttClient.connected()) {
    Serial.println("Connecting to MQTT broker:");
    if (mqttClient.connect(SECRET_SERVER, 1883)) {
      Serial.println("MQTT connected");
    } else {
      Serial.print("MQTT failed, error ");
      Serial.println(mqttClient.connectError());
    }
  }
}

// publish values to topics
void publish(const char* topic, float val, int decimals) {
  mqttClient.beginMessage(topic);
  mqttClient.print(val, decimals);
  mqttClient.endMessage();
}

// publish started or freeze_restarted to mqtt to track freezes for troubleshooting
void publishStatus(const char* text) {
  if (mqttClient.connected()) {
    mqttClient.beginMessage("sourdough/status");
    mqttClient.print(text);
    mqttClient.endMessage();
  }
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

  mqttClient.setConnectionTimeout(5000);
  ensureConnected();  // connect to WiFi and MQTT
  publishStatus("started"); // log each startup to track freezes
  lastGasChange = millis(); // freeze timer start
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

    // restart MKR if gas value doesn't update for 3 mins or mqtt not connected
    if (g != lastGas || !mqttClient.connected()) {
      lastGas = g;
      lastGasChange = millis(); // freeze timer reset

    } else if (millis() - lastGasChange >= FREEZE_MS) {
      Serial.println("Gas frozen for 3 min - restarting");
      publishStatus("freeze_restart"); // publish status for tracking
      delay(500); // 
      NVIC_SystemReset();
    }

    // print data to monitor only if open
    if (Serial) {
      Serial.print("Gas: "); Serial.print(g, 0);
      Serial.print(" | Temp: "); Serial.print(t, 2);
      Serial.print(" | Hum: "); Serial.println(h, 2);
    }

    // keep mqtt alive and reconnect wifi and mqtt if disconnect happens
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