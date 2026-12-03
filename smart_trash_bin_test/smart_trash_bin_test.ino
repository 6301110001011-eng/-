/*
 * โค้ดทดสอบทุกอุปกรณ์ของถังขยะอัตโนมัติ (วนทดสอบไปเรื่อย ๆ)
 *   โมดูลไฟ : IN1 -> D3, IN2 -> D4
 *   Servo   : ส้ม -> D5
 *   HC-SR04 : Trig -> D9, Echo -> D10
 * เปิด Serial Monitor ที่ 9600 เพื่อดูผล
 */

#include <Servo.h>

Servo s;

long readDistance() {
  digitalWrite(9, LOW);  delayMicroseconds(2);
  digitalWrite(9, HIGH); delayMicroseconds(10);
  digitalWrite(9, LOW);
  long d = pulseIn(10, HIGH, 30000);
  if (d == 0) return -1;
  return d / 58;
}

void setup() {
  Serial.begin(9600);
  pinMode(3, OUTPUT);
  pinMode(4, OUTPUT);
  pinMode(9, OUTPUT);
  pinMode(10, INPUT);
  s.attach(5);
  Serial.println("===== TEST START =====");
}

void loop() {
  Serial.println("[1] IN1 (ขา 3) ติด");
  digitalWrite(3, HIGH); digitalWrite(4, LOW);
  delay(1500);

  Serial.println("[2] IN2 (ขา 4) ติด");
  digitalWrite(3, LOW); digitalWrite(4, HIGH);
  delay(1500);
  digitalWrite(4, LOW);

  Serial.println("[3] Servo -> 90");
  s.write(90);
  delay(1500);

  Serial.println("[4] Servo -> 0");
  s.write(0);
  delay(1500);

  for (int i = 0; i < 5; i++) {
    long d = readDistance();
    Serial.print("[5] Distance: ");
    if (d < 0) Serial.println("-1  (เซนเซอร์อ่านไม่ได้)");
    else { Serial.print(d); Serial.println(" cm"); }
    delay(400);
  }

  Serial.println("------------------------");
}
