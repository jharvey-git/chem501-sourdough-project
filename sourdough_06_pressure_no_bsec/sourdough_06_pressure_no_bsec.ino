#include "ArduinoMqttClient.h"
#include "Arduino_BHY2Host.h"
#include "WiFiNINA.h"
#include "arduino_secrets.h" // private WiFi and broker information

WiFiClient wifiClient;
MqttClient mqttClient(wifiClient);

Sensor gas(SENSOR_ID_GAS);  
Sensor temp(SENSOR_ID_TEMP); 
Sensor hum(SENSOR_ID_HUM);  
Sensor baro(SENSOR_ID_BARO); 

unsigned long lastPublish = 0; // time of last publish

// connect to WiFi then MQTT broker, retry till both work
void connect() {
  while (WiFi.status() != WL_CONNECTED) {
    WiFi.begin(SECRET_SSID, SECRET_PASS);
    delay(3000); // allow time for connection to wifi
  }
  while (!mqttClient.connect(SECRET_SERVER, 1883)) {
    delay(2000); // allow time before retrying broker
  }
}

// send each reading to its topic with the given decimal places
void publish(const char* topic, float val, int decimals) {
  mqttClient.beginMessage(topic);
  mqttClient.print(val, decimals);
  mqttClient.endMessage();
}

void setup() {
  Serial.begin(115200);
  delay(4000);

  BHY2Host.begin(false, NICLA_VIA_ESLOV);

  // switch on sensors straight away
  gas.begin();
  temp.begin();
  hum.begin();
  baro.begin();

  // connect to WiFi and MQTT
  connect();
}

void loop() {
  // reconnect automatically within loop
  if (WiFi.status() != WL_CONNECTED || !mqttClient.connected()) {
    connect();
  }

  mqttClient.poll();
  BHY2Host.update();

  // 5 s logging interval
  if (millis() - lastPublish >= 5000) {
    lastPublish = millis();

    float g = gas.value();  
    float t = temp.value(); 
    float h = hum.value();  
    float p = baro.value(); 

    // print data to serial monitor for troubleshooting/observation
    Serial.print("Gas: "); Serial.print(g, 0);
    Serial.print(" | Temp: "); Serial.print(t, 2);
    Serial.print(" | Hum: "); Serial.print(h, 2);
    Serial.print(" | Pres: "); Serial.println(p, 2);

    // publish gas and pressure only if above 0 
    if (g > 0) publish("sourdough/Gas (Ω)", g, 0);
    publish("sourdough/Temperature (°C)", t, 2);
    publish("sourdough/Humidity (%)", h, 2);
    if (p > 0) publish("sourdough/Pressure (hPa)", p, 2);
  }
}