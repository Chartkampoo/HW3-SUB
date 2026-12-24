#include <Arduino.h>
#include <WiFi.h>
#include <PubSubClient.h>
#include <DHT.h>

#define DHTPIN 15
#define DHTTYPE DHT22       
const int LED_GREEN = 22;

DHT dht(DHTPIN, DHTTYPE);

const char *ssid = "Wokwi-GUEST";
const char *password = "";

const char *mqttServer = "broker.hivemq.com";
const int mqttPort = 1883;

const char *topic_temp = "ITKPS/hw3/chartkampoo/temp";
const char *topic_hum  = "ITKPS/hw3/chartkampoo/hum";

WiFiClient wifiClient;
PubSubClient mqttClient(wifiClient);

unsigned long lastMeasure = 0;
const unsigned long interval = 5000; 

void setup_wifi() {
  Serial.println();
  Serial.print("Connecting to ");
  Serial.println(ssid);

  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }

  Serial.println();
  Serial.print("WiFi connected! IP: ");
  Serial.println(WiFi.localIP());
}

void reconnectMQTT() {
  while (!mqttClient.connected()) {
    char clientId[40];
    snprintf(clientId, sizeof(clientId), "ESP32-PUB-%04X", random(0xffff));
    Serial.print("Attempting MQTT connection...");

    if (mqttClient.connect(clientId)) {
      Serial.println(" connected!");
    } else {
      Serial.print(" failed, rc=");
      Serial.print(mqttClient.state());
      Serial.println(" try again in 5 seconds");
      delay(5000);
    }
  }
}

void setup() {
  Serial.begin(115200);
  pinMode(LED_GREEN, OUTPUT);
  digitalWrite(LED_GREEN, LOW);

  dht.begin();
  setup_wifi();
  mqttClient.setServer(mqttServer, mqttPort);
}

void loop() {
  if (!mqttClient.connected()) {
    reconnectMQTT();
  }
  mqttClient.loop();

  unsigned long now = millis();
  if (now - lastMeasure >= interval) {
    lastMeasure = now;

  
    digitalWrite(LED_GREEN, HIGH);

    float hum = dht.readHumidity();
    float temp = dht.readTemperature();

    if (isnan(hum) || isnan(temp)) {
      Serial.println("Failed to read from DHT sensor!");
    } else {
      String tempStr = String(temp, 1); 
      String humStr  = String(hum, 1);  

      mqttClient.publish(topic_temp, tempStr.c_str());
      mqttClient.publish(topic_hum, humStr.c_str());

      Serial.print("Published -> Temp: ");
      Serial.print(tempStr);
      Serial.print(" C | Hum: ");
      Serial.print(humStr);
      Serial.println(" %");
    }

    
    delay(500);
    digitalWrite(LED_GREEN, LOW);
  }
}