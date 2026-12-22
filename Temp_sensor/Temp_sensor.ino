#include <WiFi.h>
#include <PubSubClient.h>
#include <dhtnew.h>

// Senzor DHT22 conectat la GPIO 4
#define DHT_PIN 4
DHTNEW sensor(DHT_PIN);

const char* ssid = "Wokwi-GUEST";
const char* password = "";
const char* mqtt_server = "test.mosquitto.org";
const int mqtt_port = 1883;
const char* topic = "ps1a/71c39bd5/camera1/temperatura";

WiFiClient wifiClient;
PubSubClient client(wifiClient);
unsigned long ultimaCitire = 0;
const unsigned long interval = 10000; // milisecunde

void conectareWiFi() {
  Serial.println("Conectare la Wi-Fi...");
  WiFi.begin(ssid, password, 6);
  WiFi.setAutoReconnect(true);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println();
  Serial.println("Wi-Fi conectat!");
  Serial.print("Adresa IP: ");
  Serial.println(WiFi.localIP());
}

void conectareMQTT() {
  Serial.println("Conectare la brokerul MQTT...");
  String clientId = "ESP32-" + String(esp_random(), HEX);
  if (client.connect(clientId.c_str())) {
    Serial.println("MQTT conectat!");
  } else {
    Serial.print("Eroare MQTT: ");
    Serial.println(client.state());
    delay(5000);
  }
}

void setup() {
  Serial.begin(115200);
  sensor.setType(22);
  conectareWiFi();
  client.setServer(mqtt_server, mqtt_port);
  delay(2000);
}

void loop() {
  if (WiFi.status() != WL_CONNECTED) {
    delay(500);
    return;
  }
  if (!client.connected()) {
    conectareMQTT();
    return;
  }
  client.loop();

  if (millis() - ultimaCitire >= interval) {
    ultimaCitire = millis();
    int status = sensor.read();
    Serial.print("Status senzor: ");
    Serial.println(status);
    if (status != 0) {
      Serial.println("Eroare citire senzor!");
      Serial.println("-------------------------");
      return;
    }
    float temperatura = sensor.getTemperature();
    if (!isfinite(temperatura) || temperatura < -40 || temperatura > 80) {
      Serial.println("Temperatura invalida!");
      return;
    }
    char mesaj[20];
    snprintf(mesaj, sizeof(mesaj), "%.1f", temperatura);
    Serial.print("Temperatura: ");
    Serial.print(mesaj);
    Serial.println(" °C");
    if (client.publish(topic, mesaj)) {
      Serial.println("Mesaj MQTT trimis!");
    } else {
      Serial.println("Eroare transmitere MQTT!");
    }
    if (temperatura > 30) {
      Serial.println("ALERTA! Temperatura peste 30 °C!");
    } else {
      Serial.println("Temperatura normala.");
    }
    Serial.println("-------------------------");
  }
  delay(10);
}
