#include <Arduino.h>
#include <WiFi.h>
#include <PubSubClient.h>

const int LDR_PIN = 34;
const int LED_PIN = 2;

const char* ssid = "Wokwi-GUEST";
const char* password = "";

const char* mqtt_server = "test.mosquitto.org";

WiFiClient espClient;
PubSubClient client(espClient);
unsigned long lastMsg = 0;
const int DARK_THRESHOLD = 2000;

void setup_wifi() {
  delay(10);
  Serial.println();
  Serial.print("Connecting to ");
  Serial.println(ssid);
  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("");
  Serial.println("WiFi connected");
  Serial.println("IP address: ");
  Serial.println(WiFi.localIP());
}

void reconnect() {
  while (!client.connected()) {
    Serial.print("Attempting MQTT connection...");
    String clientId = "ESP32-LDR-Client-";
    clientId += String(random(0xffff), HEX);
    if (client.connect(clientId.c_str())) {
      Serial.println("connected");
    } else {
      Serial.print("failed, rc=");
      Serial.print(client.state());
      Serial.println(" try again in 5 seconds");
      delay(5000);
    }
  }
}

String getLightStatus(int value) {
  if (value < 1000) return "dark";
  else if (value < 2000) return "dim";
  else if (value < 3000) return "light";
  else return "bright";
}

void setup() {
  Serial.begin(115200);
  pinMode(LDR_PIN, INPUT);
  pinMode(LED_PIN, OUTPUT);
  digitalWrite(LED_PIN, LOW);
  
  setup_wifi();
  client.setServer(mqtt_server, 1883);
  
  Serial.println("=== AUTOMATIC LIGHT CONTROLLER ===");
}

void loop() {
  if (!client.connected()) {
    reconnect();
  }
  client.loop();

  unsigned long now = millis();
  if (now - lastMsg > 2000) {
    lastMsg = now;
    
    int ldrValue = analogRead(LDR_PIN);
    String lightStatus = getLightStatus(ldrValue);
    bool isDark = (ldrValue < DARK_THRESHOLD);
    
    digitalWrite(LED_PIN, isDark ? HIGH : LOW);
    
    char valueStr[8];
    char statusStr[10];
    char ledStateStr[10];
    
    sprintf(valueStr, "%d", ldrValue);
    sprintf(statusStr, "%s", lightStatus.c_str());
    sprintf(ledStateStr, "%s", isDark ? "ON" : "OFF");
    
    client.publish("/cyberacademy/esp32/ldr/value", valueStr);
    client.publish("/cyberacademy/esp32/ldr/status", statusStr);
    client.publish("/cyberacademy/esp32/led/state", ledStateStr);
    
    // Format output baru dengan emoji
    if (isDark) {
      Serial.print("🌙 DARK - LED ON | LDR: ");
    } else {
      Serial.print("☀️ LIGHT - LED OFF | LDR: ");
    }
    Serial.println(ldrValue);
  }
  
  delay(100);
}