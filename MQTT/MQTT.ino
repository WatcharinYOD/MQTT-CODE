#include <WiFi.h>  
#include <MQTT.h>  

const char ssid[] = "@JumboPlusIoT";  
const char pass[] = "12345678";  

const char mqtt_broker[]="test.mosquitto.org";  
const char mqtt_topic[]="group11/command";  
const char mqtt_client_id[]="arduino_group_11"; 
int MQTT_PORT=1883;  

WiFiClient net;  
MQTTClient client;  

#define BUTT 25
#define LED 16 

// เพิ่มตัวแปรสำหรับจำสถานะปุ่ม
int lastButtonState = LOW; 

void connect() {  
  Serial.print("checking wifi...");  
  while (WiFi.status() != WL_CONNECTED) {  
    Serial.print(".");  
    delay(1000);  
  }  
  
  Serial.print("\nconnecting...");  
  while (!client.connect(mqtt_client_id)) {    
    Serial.print(".");  
    delay(1000);  
  }  
  
  Serial.println("\nconnected!");  
  client.subscribe(mqtt_topic);  
}  

void messageReceived(String &topic, String &payload) {  
  Serial.println("incoming: " + topic + " - " + payload);
  if (payload == "Auto"){
    digitalWrite(LED,HIGH);
  }  else if (payload == "OFF"){
    digitalWrite(LED,LOW);
  }
}  

void setup() {  
  Serial.begin(9600);  
  WiFi.begin(ssid, pass);

  pinMode(LED, OUTPUT);
  pinMode(BUTT, INPUT); // ถ้าปุ่มต่อแบบ Pull-down ให้ใช้ INPUT ปกติ
  
  client.begin(mqtt_broker, MQTT_PORT, net);  
  client.onMessage(messageReceived);  
  
  connect();  
}  

void loop() {  
  client.loop();  
  delay(10);  
  
  if (!client.connected()) {  
    connect();  
  }  

  // 1. อ่านค่าสถานะปุ่มปัจจุบัน
  int currentButtonState = digitalRead(BUTT);

  // 2. เช็คว่าสถานะเปลี่ยนไปจากครั้งล่าสุดหรือไม่
  if (currentButtonState != lastButtonState) {
    
    if (currentButtonState == HIGH) {
      // จังหวะที่เพิ่งกดปุ่ม
      digitalWrite(LED, HIGH);
      client.publish(mqtt_topic, "Button Pressed");
      Serial.println("Sent: Button Pressed");
    } 
    else {
      // จังหวะที่เพิ่งปล่อยปุ่ม
      digitalWrite(LED, LOW);
      client.publish(mqtt_topic, "Button Released");
      Serial.println("Sent: Button Released");
    }
    
    // 3. อัปเดตสถานะล่าสุดเก็บไว้เปรียบเทียบในรอบถัดไป
    lastButtonState = currentButtonState;
    
    // ใส่ delay เล็กน้อยเพื่อป้องกันอาการปุ่มกระเพื่อม (Debounce)
    delay(50);

  
}