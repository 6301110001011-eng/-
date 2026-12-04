/*
 * ถังขยะอัตโนมัติ แบบง่าย: Ultrasonic HC-SR04 + Servo 1 ตัว (ไม่ต้องใช้เบรดบอร์ด)
 *
 * การต่อสาย (1 สาย 1 ขา ไม่ซ้ำกัน)
 *   HC-SR04 Vcc  -> D7   (ใช้ขา 7 จ่ายไฟให้เซนเซอร์)
 *   HC-SR04 Trig -> D9
 *   HC-SR04 Echo -> D10
 *   HC-SR04 Gnd  -> GND (ข้างขา 13)
 *   Servo แดง    -> 5V
 *   Servo น้ำตาล -> GND (แถว POWER)
 *   Servo ส้ม    -> D6
 */

#include <Servo.h>

const int SERVO_PIN        = 6;
const int SENSOR_POWER_PIN = 7;
const int TRIG_PIN         = 9;
const int ECHO_PIN         = 10;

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

  pinMode(SENSOR_POWER_PIN, OUTPUT);
  digitalWrite(SENSOR_POWER_PIN, HIGH);   // ขา 7 = ไฟ 5V ให้เซนเซอร์
  delay(100);

  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);

  servo1.attach(SERVO_PIN);
  servo1.write(CLOSED_ANGLE);
  delay(500);

  // ทดสอบเซอร์โวตอนเปิดเครื่อง: เปิด 90 -> ปิด 0 (1 รอบ)
  Serial.println("[TEST] Servo open");
  moveLid(OPEN_ANGLE);
  delay(500);
  Serial.println("[TEST] Servo close");
  moveLid(CLOSED_ANGLE);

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
