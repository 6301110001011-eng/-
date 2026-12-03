/*
 * ถังขยะอัตโนมัติ + ไฟ LED แดง/เขียว
 * อุปกรณ์: Arduino UNO, HC-SR04, Servo 180 องศา, รางถ่าน AA 3 ก้อน, LED แดง, LED เขียว, ตัวต้านทาน 220 โอห์ม x 2
 *
 * การต่อสาย
 *   Arduino GND (แถว POWER ตัวที่ 1) -> ราง - ของเบรดบอร์ด
 *   HC-SR04  VCC -> 5V     GND -> GND (แถว POWER ตัวที่ 2)   Trig -> D9   Echo -> D10
 *   Servo    ส้ม -> D5     น้ำตาล -> GND (ข้างขา 13)          แดง -> + รางถ่าน
 *   รางถ่าน  - -> ราง - ของเบรดบอร์ด
 *   LED เขียว ขายาว -> ตัวต้านทาน 220 -> D3   ขาสั้น -> ราง -
 *   LED แดง   ขายาว -> ตัวต้านทาน 220 -> D4   ขาสั้น -> ราง -
 *
 * ไฟเขียว = ฝาเปิด (ทิ้งขยะได้), ไฟแดง = ฝาปิด
 */

#include <Servo.h>

const int SERVO_PIN     = 5;
const int TRIG_PIN      = 9;
const int ECHO_PIN      = 10;
const int GREEN_LED_PIN = 3;
const int RED_LED_PIN   = 4;

// ---------- ค่าที่ปรับได้ ----------
const int  DETECT_DISTANCE_CM    = 25;    // ระยะตรวจจับ (ซม.)
const int  CLOSED_ANGLE          = 0;     // มุมฝาปิด
const int  OPEN_ANGLE            = 90;    // มุมฝาเปิด
const unsigned long OPEN_TIME_MS = 3000;  // เปิดค้าง 3 วินาที

Servo servo1;
bool lidOpen = false;
unsigned long lastDetectTime = 0;

void showOpen() {
  digitalWrite(GREEN_LED_PIN, HIGH);
  digitalWrite(RED_LED_PIN, LOW);
}

void showClosed() {
  digitalWrite(GREEN_LED_PIN, LOW);
  digitalWrite(RED_LED_PIN, HIGH);
}

long readDistance() {
  digitalWrite(TRIG_PIN, LOW);  delayMicroseconds(2);
  digitalWrite(TRIG_PIN, HIGH); delayMicroseconds(10);
  digitalWrite(TRIG_PIN, LOW);
  long duration = pulseIn(ECHO_PIN, HIGH, 30000);
  if (duration == 0) return -1;
  return duration / 58;  // เซนติเมตร
}

void setup() {
  Serial.begin(9600);
  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);
  pinMode(GREEN_LED_PIN, OUTPUT);
  pinMode(RED_LED_PIN, OUTPUT);

  // ทดสอบไฟตอนเปิดเครื่อง: เขียว 1 วินาที แล้วแดง
  digitalWrite(GREEN_LED_PIN, HIGH);
  delay(1000);
  digitalWrite(GREEN_LED_PIN, LOW);

  servo1.attach(SERVO_PIN);
  servo1.write(CLOSED_ANGLE);
  showClosed();
  delay(500);

  Serial.println("Smart Trash Bin + LED ready");
}

void loop() {
  long distance = readDistance();
  Serial.print("Distance: ");
  Serial.print(distance);
  Serial.println(" cm");

  if (distance > 0 && distance <= DETECT_DISTANCE_CM) {
    lastDetectTime = millis();
    if (!lidOpen) {
      Serial.println("-> OPEN");
      showOpen();
      servo1.write(OPEN_ANGLE);
      lidOpen = true;
    }
  } else if (lidOpen && millis() - lastDetectTime >= OPEN_TIME_MS) {
    Serial.println("-> CLOSE");
    servo1.write(CLOSED_ANGLE);
    delay(400);          // รอฝาปิดสนิทก่อนเปลี่ยนเป็นไฟแดง
    showClosed();
    lidOpen = false;
  }

  delay(60);
}
