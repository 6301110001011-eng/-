/*
 * ถังขยะอัตโนมัติ (ไม่มีไฟเตือน)
 * อุปกรณ์: Arduino UNO, HC-SR04, Servo 180 องศา 1 ตัว
 *
 * การต่อสาย
 *   HC-SR04 : Vcc -> 5V (หรือราง +)   Gnd -> GND (หรือราง -)   Trig -> D9   Echo -> D10
 *   Servo   : แดง -> 5V (หรือ + รางถ่าน)   น้ำตาล -> GND   ส้ม/เหลือง -> D6
 *   ถ้าใช้รางถ่าน: - ของรางถ่าน ต้องต่อเข้า GND ของ Arduino ด้วย
 */

#include <Servo.h>

const int SERVO_PIN = 6;   // ถ้าสายสัญญาณเซอร์โวอยู่ขาอื่น แก้เลขตรงนี้
const int TRIG_PIN  = 9;
const int ECHO_PIN  = 10;

// ---------- ค่าที่ปรับได้ ----------
const int  DETECT_DISTANCE_CM    = 25;    // ระยะตรวจจับ (ซม.)
const int  CLOSED_ANGLE          = 0;     // มุมฝาปิด
const int  OPEN_ANGLE            = 90;    // มุมฝาเปิด
const unsigned long OPEN_TIME_MS = 3000;  // เปิดค้าง 3 วินาที
const int  STEP_DELAY_MS         = 10;    // 0 = เร็วสุด, 10-20 = ช้าและนุ่ม

Servo servo1;
int  currentAngle = CLOSED_ANGLE;
bool lidOpen = false;
unsigned long lastDetectTime = 0;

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
  servo1.write(CLOSED_ANGLE);
  delay(500);
  Serial.println("Smart Trash Bin ready");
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
      moveLid(OPEN_ANGLE);
      lidOpen = true;
    }
  } else if (lidOpen && millis() - lastDetectTime >= OPEN_TIME_MS) {
    Serial.println("-> CLOSE");
    moveLid(CLOSED_ANGLE);
    lidOpen = false;
  }

  delay(60);
}
