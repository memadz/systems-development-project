#include <Ultrasonic.h>

#define ULTRASONIC_PIN 2
#define LOUDNESS_PIN A0
#define SPEAKER_PIN 6

Ultrasonic ultrasonic(ULTRASONIC_PIN);

const long motionThreshold = 100; // cm
const float alpha = 0.95; // smoothing factor for baseline
int baseline = 0;
const int spikeThreshold = 7;

// Timing variables
unsigned long lastBeepTime = 0;
const unsigned long beepCooldown = 1000; // Beep cooldown in ms

unsigned long lastSensorReadTime = 0;
const unsigned long sensorInterval = 200; // Read sensors every 200ms

void setup() {
  Serial.begin(115200);
  pinMode(SPEAKER_PIN, OUTPUT);
}

void loop() {
  unsigned long currentMillis = millis();

  // Only read sensors every 200ms
  if (currentMillis - lastSensorReadTime >= sensorInterval) {
    lastSensorReadTime = currentMillis;

    long distance = ultrasonic.MeasureInCentimeters();
    int loudness = analogRead(LOUDNESS_PIN);

    baseline = alpha * baseline + (1 - alpha) * loudness;
    int delta = loudness - baseline;

    bool motion = (distance > 0 && distance < motionThreshold);
    bool sound = (delta > spikeThreshold);

    Serial.print("Distance: ");
    Serial.print(distance);
    Serial.print(" cm | Loudness: ");
    Serial.print(loudness);
    Serial.print(" | Baseline: ");
    Serial.print(baseline);
    Serial.print(" | ΔSound: ");
    Serial.print(delta);

    if (motion || sound) {
      Serial.print(" | Triggered by: ");
      if (motion && sound) Serial.println("MOTION + SOUND");
      else if (motion) Serial.println("MOTION");
      else Serial.println("SOUND");

      if (currentMillis - lastBeepTime >= beepCooldown) {
        tone(SPEAKER_PIN, 1000, 300); // Play 300ms tone
        lastBeepTime = currentMillis;
      }
    } else {
      Serial.println(" | No intrusion");
    }
  }
}
