#define LDR 32
#define LED 25

int LDR_Value = 0;

// ค่า threshold
int thresholdOn  = 1200;   // มืดกว่า → เปิดไฟ
int thresholdOff = 1800;   // สว่างกว่า → ปิดไฟ

int ledState = 0; // 0 = OFF, 1 = ON

void setup() {
  Serial.begin(9600);
  pinMode(LED, OUTPUT);
}

void loop() {
  LDR_Value = analogRead(LDR);

  // ---------- Hysteresis ----------
  if (LDR_Value < thresholdOn) {
    ledState = 1;  // เปิด LED
  }
  else if (LDR_Value > thresholdOff) {
    ledState = 0;  // ปิด LED
  }

  digitalWrite(LED, ledState);

  // ---------- ส่งข้อมูลไป Serial Plotter ----------
  Serial.print("LDR:");
  Serial.print(LDR_Value);
  Serial.print(",");

  Serial.print("Threshold:");
  Serial.print((thresholdOn + thresholdOff) / 2);
  Serial.print(",");

  Serial.print("LED:");
  Serial.println(ledState * 100); // 0 = OFF, 100 = ON

  delay(20);
}
