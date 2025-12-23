#include <WiFi.h>
#include <PubSubClient.h>

// --- ตั้งค่า WiFi และ MQTT ---
const char* ssid = "YOUR_WIFI_SSID";
const char* password = "YOUR_WIFI_PASSWORD";
const char* mqtt_server = "broker.hivemq.com"; // หรือ Server ที่คุณใช้งาน

// --- กำหนดขา Pin ---
const int LDR_PIN = 34;
const int MOTOR_PIN = 26;
const int BUTTON_PIN = 25;

// --- ตัวแปรสถานะ ---
bool isAutoMode = true;
bool manualMotorState = false;
bool currentMotorActive = false;
int lastButtonState = HIGH;

WiFiClient espClient;
PubSubClient client(espClient);

void setup() {
  Serial.begin(115200);
  pinMode(MOTOR_PIN, OUTPUT);
  pinMode(BUTTON_PIN, INPUT_PULLUP);
  
  setup_wifi();
  client.setServer(mqtt_server, 1883);
  client.setCallback(callback);
}

void setup_wifi() {
  delay(10);
  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\nWiFi Connected");
}

// รับค่าจาก MQTT Dashboard
void callback(char* topic, byte* payload, unsigned int length) {
  String message;
  for (int i = 0; i < length; i++) message += (char)payload[i];

  if (String(topic) == "esp32/command/mode") {
    isAutoMode = (message == "AUTO");
  } 
  else if (String(topic) == "esp32/command/motor" && !isAutoMode) {
    manualMotorState = (message == "ON");
  }
}

void reconnect() {
  while (!client.connected()) {
    if (client.connect("ESP32_Client_001")) {
      client.subscribe("esp32/command/mode");
      client.subscribe("esp32/command/motor");
    } else {
      delay(5000);
    }
  }
}

void loop() {
  if (!client.connected()) reconnect();
  client.loop();

  // 1. อ่านค่าจากเซ็นเซอร์ (LDR) - Map 0-4095 เป็น 0-1023 ตามโจทย์
  int ldrRaw = analogRead(LDR_PIN);
  int ldrValue = map(ldrRaw, 0, 4095, 0, 1023);

  // 2. ตรวจสอบการกดปุ่มทางกายภาพ (Switch Mode)
  int buttonState = digitalRead(BUTTON_PIN);
  if (buttonState == LOW && lastButtonState == HIGH) {
    isAutoMode = !isAutoMode;
    delay(200); // Debounce
  }
  lastButtonState = buttonState;

  // 3. ตรรกะการควบคุมมอเตอร์
  if (isAutoMode) {
    if (ldrValue > 700) currentMotorActive = true;
    else if (ldrValue <= 700) currentMotorActive = false;
  } else {
    currentMotorActive = manualMotorState;
  }

  // สั่งงานมอเตอร์
  digitalWrite(MOTOR_PIN, currentMotorActive ? HIGH : LOW);

  // 4. ส่งข้อมูลไปที่ MQTT Dashboard ทุกๆ 1 วินาที (Non-blocking)
  static unsigned long lastMsg = 0;
  if (millis() - lastMsg > 1000) {
    lastMsg = millis();
    client.publish("esp32/status/ldr", String(ldrValue).c_str());
    client.publish("esp32/status/mode", isAutoMode ? "Auto" : "Manual");
    client.publish("esp32/status/motor", currentMotorActive ? "ทำงาน" : "หยุด");
  }
}