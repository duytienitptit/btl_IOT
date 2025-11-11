#include <ESP32Servo.h>

const int SERVO_PIN = 26;
const int SERVO_MIN_US = 500;
const int SERVO_MAX_US = 2400;

Servo testServo;

void setup() {
  Serial.begin(115200);
  delay(200);
  Serial.println();
  Serial.println(F("=== SERVO TEST (ESP32) ==="));
  Serial.println(F("Nhap so goc (0-180) va nhan Enter"));
  
  testServo.attach(SERVO_PIN, SERVO_MIN_US, SERVO_MAX_US);
  // Đặt góc ban đầu là 120 (đảo thành 60)
  int invertedAngle = 180 - 120;
  testServo.write(invertedAngle);
  delay(100);
  Serial.println(F("Servo ready. Goc mac dinh: 120"));
}

void loop() {
  if (Serial.available()) {
    String input = Serial.readStringUntil('\n');
    input.trim();
    
    if (input.length() > 0) {
      int angle = input.toInt();
      
      if (angle >= 0 && angle <= 180) {
        // Đảo góc để đảo chiều quay
        int invertedAngle = 180 - angle;
        testServo.write(invertedAngle);
        Serial.print(F("Goc: "));
        Serial.println(angle);
      } else {
        Serial.println(F("Goc phai tu 0-180"));
      }
    }
  }
}
