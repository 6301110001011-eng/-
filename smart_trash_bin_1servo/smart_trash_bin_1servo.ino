/*
 * ถังขยะอัตโนมัติ - เซอร์โว 180 องศา ตัวเดียว + เบรดบอร์ด
 *
 * การต่อสาย
 *   Arduino 5V   -> ราง + ของเบรดบอร์ด
 *   Arduino GND  -> ราง - ของเบรดบอร์ด
 *   HC-SR04 VCC  -> ราง +     GND -> ราง -
 *   HC-SR04 Trig -> D9        Echo -> D10
 *   Servo แดง    -> ราง +     น้ำตาล -> ราง -     ส้ม -> D5
 *
 * ตอนเปิดเครื่อง เซอร์โวจะทดสอบ เปิด-ปิด 1 รอบ
 * พิมพ์ t ใน Serial Monitor เพื่อทดสอบอีกครั้ง
 */

#include <Servo.h>

const int SERVO_PIN = 5;
const int TRIG_PIN  = 9;
const int ECHO_PIN  = 10;

// ---------- ค่าที่ปรับได้ ----------
const int  DETECT_DISTANCE_CM    = 25;    // ระยะตรวจจับ (ซม.)
const int  CLOSED_ANGLE          = 0;     // มุมฝาปิด (ถ้ามีเสียงหึ่งตอนปิด ลองเป็น 5-10)
const int  OPEN_ANGLE            = 90;    // มุมฝาเปิด
const unsigned long OPEN_TIME_MS = 3000;  // เปิดค้าง 3 วินาที
const int  STEP_DELAY_MS         = 0;     // 0 = หมุนเร็วสุด, 5-15 = ค่อย ๆ หมุนนุ่มนวล

Servo servo1;
int  currentAngle = CLOSED_ANGLE;
bool lidOpen = false;
unsigned long lastDetectTime = 0;
int badReadings = 0;

void moveTo(int target) {
  if (STEP_DELAY_MS == 0) {
    servo1.write(target);          // ไปทันที
    delay(400);                    // รอให้หมุนถึง
  } else {
    int step = (target > currentAngle) ? 1 : -1;
    while (currentAngle != target) {
      currentAngle += step;
      servo1.write(currentAngle);
      delay(STEP_DELAY_MS);
    }
  }
  currentAngle = target;
}

void servoSelfTest() {
  Serial.println("[TEST] เปิดฝา...");
  moveTo(OPEN_ANGLE);
  delay(500);
  Serial.println("[TEST] ปิดฝา...");
  moveTo(CLOSED_ANGLE);
  Serial.println("[TEST] เสร็จ");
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

  Serial.println("Smart Trash Bin (180) ready");
  servoSelfTest();
}

void loop() {
  if (Serial.available()) {
    char c = Serial.read();
    if (c == 't' || c == 'T') servoSelfTest();
  }

  long distance = readDistance();
  Serial.print("Distance: ");
  Serial.print(distance);
  Serial.println(" cm");

  if (distance < 0) {
    if (++badReadings == 20) {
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
      moveTo(OPEN_ANGLE);
      lidOpen = true;
    }
  } else if (lidOpen && millis() - lastDetectTime >= OPEN_TIME_MS) {
    Serial.println("-> CLOSE");
    moveTo(CLOSED_ANGLE);
    lidOpen = false;
  }

  delay(60);
}
