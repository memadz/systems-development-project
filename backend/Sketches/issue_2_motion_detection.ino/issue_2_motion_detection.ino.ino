#include <Ultrasonic.h>

#define ULTRASONIC_PIN 2
#define LED_PIN 4

Ultrasonic ultrasonic(ULTRASONIC_PIN);
const long motionThreshold = 100; // cm – distance to trigger motion

void setup() {
  pinMode(LED_PIN, OUTPUT);
  Serial.begin(115200);
}

void loop() {
  long distance = ultrasonic.MeasureInCentimeters();

  Serial.print("Distance: ");
  Serial.print(distance);
  Serial.println(" cm");

  if (distance > 0 && distance < motionThreshold) {
    Serial.println("Motion detected!");
    digitalWrite(LED_PIN, HIGH);
  } else {
    digitalWrite(LED_PIN, LOW);
  }

  delay(300);
}
