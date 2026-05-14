#include <Arduino.h>
#include <WiFi.h>
#include <PubSubClient.h>
#include "DHT.h"

// wifi
const char* ssid = "Wokwi-GUEST";
const char* password = "";

// broker
const char* mqtt_server = "broker.hivemq.com";
const char* mqtt_topic = "esp32/sayfuddinov/sensor";

// dht
#define DHTPIN 15
#define DHTTYPE DHT22

DHT dht(DHTPIN, DHTTYPE);

// buzzer
#define BUZZER_PIN 18

// harorat limit
float maxTemp = 30.0;

WiFiClient espClient;
PubSubClient client(espClient);

unsigned long lastMsg = 0;

// wifi
void setupWifi() {
  Serial.println("Wifiga ulanmoqda");

  WiFi.begin(ssid, password);

  while (WiFi.status() != WL_CONNECTED)
  {
    delay(500);
    Serial.print("");
  }
  Serial.println("Wifiga ulandi");
}

// mqtt reconnect
void reconnect() {
  while (!client.connected())
  {
    Serial.println("Brokerga ulanmoqda");

    String clientId = "ESP32Client-";
    clientId += String(random(1000));

    if (client.connect(clientId.c_str()))
    {
      Serial.println("Brokerga ulandi");
    } else {
      Serial.print("Xato: ");
      Serial.println(client.state());
      delay(5000);
    }
  }
}

void setup() {
  Serial.begin(115200);

  pinMode(BUZZER_PIN, OUTPUT);

  dht.begin();

  setupWifi();

  client.setServer(mqtt_server, 1883);
}

void loop() {
  if (!client.connected())
  {
    reconnect();
  }
  
  client.loop();

  unsigned long now = millis();

  // every 5 seconds

  if (now - lastMsg > 5000)
  {
    lastMsg = now;

    float hudimity = dht.readHumidity();
    float temperature = dht.readTemperature();

    if (isnan(hudimity) || isnan(temperature))
    {
      Serial.println("Sensor xatosi");
      return;
    }
    
    // message for broker
    String dataMsg = "Yuborildi -> namlik: " + String(hudimity) + "%, Harorat: " + String(temperature) + "C";

    // send broker
    client.publish(mqtt_topic, dataMsg.c_str());

    Serial.println(dataMsg);

    // notification for buzzer
    if (temperature > maxTemp)
    {
      tone(BUZZER_PIN, 1000);

      String notification = "Yuborildi -> Ogohlantirish: harorat yuqori";
      client.publish(mqtt_topic, notification.c_str());

      Serial.println(notification);
    } else {
      noTone(BUZZER_PIN);

      String normal = "Yuborildi -> harorat me'yorida";
      client.publish(mqtt_topic, normal.c_str());

      Serial.println(normal);
    }
  }
}