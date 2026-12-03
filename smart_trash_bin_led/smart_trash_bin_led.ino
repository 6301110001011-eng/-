/*
 * ถังขยะอัตโนมัติ + โมดูลไฟ LED แดง/เขียว
 * อุปกรณ์: Arduino UNO, HC-SR04, Servo MG996R (180 องศา), รางถ่าน AA 3 ก้อน,
 *          โมดูลไฟแดง-เขียว (ขา VCC GND IN1 IN2), เบรดบอร์ด
 *
 * การต่อสาย (ใช้ราง + และ - ฝั่งเดียวกันของเบรดบอร์ด)
 *   Arduino 5V  -> ราง +          Arduino GND -> ราง -
 *   HC-SR04     VCC -> ราง +   GND -> ราง -   Trig -> D9   Echo -> D10
 *   โมดูล LED   VCC -> ราง +   GND -> ราง -   IN1 -> D3    IN2 -> D4
 *   Servo       ส้ม -> D5      น้ำตาล -> ราง -   แดง -> + รางถ่าน
 *   รางถ่าน     - (ดำ) -> ราง -
 *   (ห้ามต่อ + รางถ่าน เข้าราง + ของเบรดบอร์ด)
 *
 * ไฟเขียว = ฝาเปิด, ไฟแดง = ฝาปิด
 */

#include <Servo.h>

const int SERVO_PIN = 5;
const int TRIG_PIN  = 9;
const int ECHO_PIN  = 10;
const int IN1_PIN   = 3;
const int IN2_PIN   = 4;

// ---------- ตั้งค่าโมดูล LED ----------
// ถ้าสีสลับกัน (เขียวตอนปิด) ให้สลับ 2 บรรทัดนี้
const int RED_PIN   = IN1_PIN;
const int GREEN_PIN = IN2_PIN;
// ถ้าไฟติดกลับกัน (ดับตอนควรติด) ให้เปลี่ยนเป็น true
const bool LED_ACTIVE_LOW = false;

// ---------- ค่าที่ปรับได้ ----------
const int  DETECT_DISTANCE_CM    = 25;    // ระยะตรวจจับ (ซม.)
const int  CLOSED_ANGLE          = 0;     // มุมฝาปิด
const int  OPEN_ANGLE            = 90;    // มุมฝาเปิด
const unsigned long OPEN_TIME_MS = 3000;  // เปิดค้าง 3 วินาที
const int  STEP_DELAY_MS         = 10;    // ความเร็วหมุน: 0 = เร็วสุด, 10-20 = ช้าและนุ่ม (ฝาไม่กระแทก)

Servo servo1;
int  currentAngle = CLOSED_ANGLE;
bool lidOpen = false;
unsigned long lastDetectTime = 0;

// ค่อย ๆ หมุนไปมุมเป้าหมาย (ช่วยให้ยกฝาหนักได้ และปิดไม่กระแทก)
void moveLid(int target) {
  if (STEP_DELAY_MS == 0) {
    servo1.write(target);
    delay(400);
    currentAngle = target;
    return;
  }
  int step = (target > currentAngle) ? 1 : -1;
  while (currentAngle != target) {
    currentAngle += step;
    servo1.write(currentAngle);
    delay(STEP_DELAY_MS);
  }
}

void setLed(int pin, bool on) {
  digitalWrite(pin, (on != LED_ACTIVE_LOW) ? HIGH : LOW);
}

void showOpen()   { setLed(GREEN_PIN, true);  setLed(RED_PIN, false); }
void showClosed() { setLed(GREEN_PIN, false); setLed(RED_PIN, true);  }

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
  pinMode(RED_PIN, OUTPUT);
  pinMode(GREEN_PIN, OUTPUT);

  // ทดสอบไฟตอนเปิดเครื่อง: แดง 1 วิ -> เขียว 1 วิ
  setLed(GREEN_PIN, false);
  setLed(RED_PIN, true);
  Serial.println("[TEST] RED");
  delay(1000);
  setLed(RED_PIN, false);
  setLed(GREEN_PIN, true);
  Serial.println("[TEST] GREEN");
  delay(1000);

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
      moveLid(OPEN_ANGLE);
      lidOpen = true;
    }
  } else if (lidOpen && millis() - lastDetectTime >= OPEN_TIME_MS) {
    Serial.println("-> CLOSE");
    moveLid(CLOSED_ANGLE);
    showClosed();
    lidOpen = false;
  }

  delay(60);
}
