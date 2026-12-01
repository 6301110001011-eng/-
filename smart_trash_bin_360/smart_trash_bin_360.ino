/*
 * ถังขยะอัตโนมัติ - เซอร์โว 360 องศา + เบรดบอร์ด (มีโหมดเช็กตัวเอง)
 *
 * การต่อสาย
 *   Arduino 5V   -> ราง + ของเบรดบอร์ด
 *   Arduino GND  -> ราง - ของเบรดบอร์ด
 *   HC-SR04 VCC  -> ราง +     GND -> ราง -
 *   HC-SR04 Trig -> D9        Echo -> D10
 *   Servo แดง    -> ราง +     น้ำตาล -> ราง -     ส้ม -> D5
 *
 * ตอนเปิดเครื่อง เซอร์โวจะหมุนทดสอบไป-กลับ 1 รอบ
 *   - ถ้าไม่หมุนตอนนี้ = ปัญหาที่สาย/ไฟของเซอร์โว
 *   - ถ้าหมุนตอนนี้ แต่ไม่หมุนตอนเอามือบัง = ปัญหาที่เซนเซอร์
 * พิมพ์ t ใน Serial Monitor เพื่อทดสอบเซอร์โวอีกครั้งได้ทุกเมื่อ
 */

#include <Servo.h>

const int SERVO_PIN = 5;
const int TRIG_PIN  = 9;
const int ECHO_PIN  = 10;

// ---------- ค่าที่ปรับได้ ----------
const int  DETECT_DISTANCE_CM    = 25;    // ระยะตรวจจับ (ซม.)
const int  STOP_VALUE            = 90;    // ค่าที่ทำให้เซอร์โวหยุด (บางตัว 88-93)
const int  SPEED                 = 90;    // ความเร็ว 0-90 (90 = เร็วสุด/แรงสุด)
const unsigned long OPEN_RUN_MS  = 300;   // หมุนกี่ ms ตอนเปิด (ให้ได้ 90 องศา)
const unsigned long CLOSE_RUN_MS = 300;   // หมุนกี่ ms ตอนปิด
const unsigned long OPEN_TIME_MS = 3000;  // เปิดค้าง 3 วินาที
const bool REVERSE               = false; // ถ้าหมุนผิดทาง เปลี่ยนเป็น true

Servo servo1;
bool lidOpen = false;
unsigned long lastDetectTime = 0;
int badReadings = 0;

// หมุนไปทิศที่กำหนดเป็นเวลา ms แล้วหยุด
void spin(bool openDir, unsigned long ms) {
  bool dir = REVERSE ? !openDir : openDir;
  servo1.write(dir ? STOP_VALUE + SPEED : STOP_VALUE - SPEED);
  delay(ms);
  servo1.write(STOP_VALUE);
  delay(100);
}

void servoSelfTest() {
  Serial.println("[TEST] เซอร์โวหมุนไปข้างหน้า...");
  spin(true, 700);
  delay(300);
  Serial.println("[TEST] เซอร์โวหมุนกลับ...");
  spin(false, 700);
  Serial.println("[TEST] เสร็จ - ถ้าเซอร์โวไม่ขยับ ให้เช็กสายส้ม(D5) แดง(+) น้ำตาล(-)");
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

  servo1.attach(SERVO_PIN);
  servo1.write(STOP_VALUE);   // สั่งหยุดไว้ก่อน
  delay(500);

  Serial.println("Smart Trash Bin (360) ready");
  servoSelfTest();
}

void loop() {
  // พิมพ์ t ใน Serial Monitor = ทดสอบเซอร์โว
  if (Serial.available()) {
    char c = Serial.read();
    if (c == 't' || c == 'T') servoSelfTest();
  }

  long distance = readDistance();
  Serial.print("Distance: ");
  Serial.print(distance);
  Serial.println(" cm");

  if (distance < 0) {
    badReadings++;
    if (badReadings == 20) {
      Serial.println("!! เซนเซอร์อ่านค่าไม่ได้ - เช็ก VCC(+) GND(-) Trig(D9) Echo(D10)");
      badReadings = 0;
    }
  } else {
    badReadings = 0;
  }

  if (distance > 0 && distance <= DETECT_DISTANCE_CM) {
    lastDetectTime = millis();
    if (!lidOpen) {
      Serial.println("-> OPEN");
      spin(true, OPEN_RUN_MS);
      lidOpen = true;
    }
  } else if (lidOpen && millis() - lastDetectTime >= OPEN_TIME_MS) {
    Serial.println("-> CLOSE");
    spin(false, CLOSE_RUN_MS);
    lidOpen = false;
  }

  delay(60);
}
