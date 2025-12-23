#include <WiFi.h>  
#include <MQTT.h>  

// --- Config ---
const char ssid[] = "@JumboPlusIoT";  
const char pass[] = "groups20";  
const char mqtt_broker[] = "test.mosquitto.org";  
const char mqtt_topic[] = "group11/command";  
const char mqtt_client_id[] = "esp32_g11_new"; 

WiFiClient net;  
MQTTClient client;  

#define BUTT 35 // ขา Input Only (ต้องมี External Pull-down)
#define LED 16 

int lastButtonState = LOW; 
String currentMode = "Auto"; 

void connect() {  
  Serial.print("\nWiFi & MQTT Connecting...");  
  while (WiFi.status() != WL_CONNECTED) { delay(500); Serial.print("."); }
  
  while (!client.connect(mqtt_client_id)) { delay(500); Serial.print("!"); }
  
  Serial.println("\nConnected!");  
  client.subscribe(mqtt_topic);  
  client.publish(mqtt_topic, currentMode); // ส่ง "Auto" เป็นค่าเริ่มต้น
}  

void messageReceived(String &topic, String &payload) {  
  Serial.println("Topic: " + topic + " | Payload: " + payload);
  
  // ยอมรับคำสั่ง ON/OFF เฉพาะเมื่ออยู่ในโหมด Manual
  if (currentMode == "Manual") {
    if (payload == "ON")  digitalWrite(LED, HIGH);
    if (payload == "OFF") digitalWrite(LED, LOW);
  }
}  

void setup() {  
  Serial.begin(9600);  // หรือใช้ 115200 ให้ตรงกับ Serial Monitor
  pinMode(LED, OUTPUT);
  pinMode(BUTT, INPUT); 
  
  WiFi.begin(ssid, pass);
  client.begin(mqtt_broker, 1883, net);  
  client.onMessage(messageReceived);  
  
  connect();  
}  

void loop() {  
  if (!client.connected()) connect();  
  client.loop();  

  int currentButtonState = digitalRead(BUTT);

  // ตรวจจับการกดปุ่ม (Edge Detection)
  if (currentButtonState == HIGH && lastButtonState == LOW) {
    // Toggle Mode
    currentMode = (currentMode == "Auto") ? "Manual" : "Auto";
    
    client.publish(mqtt_topic, currentMode);
    Serial.println(">>> Mode switched to: " + currentMode);
    
    delay(200); // Debounce ป้องกันการกดเบิ้ล
  }

  lastButtonState = currentButtonState;
  delay(10); 
}