#define LOUDNESS_PIN A0
#define LED_PIN 4

int baseline = 0;
const int sensitivity = 10;  // Sensitivity margin
bool calibrated = false;

void setup() {
  pinMode(LED_PIN, OUTPUT);
  Serial.begin(115200);

  // Auto-calibrate background sound
  Serial.println("Calibrating background noise...");
  long total = 0;
  for (int i = 0; i < 20; i++) {
    int val = analogRead(LOUDNESS_PIN);
    total += val;
    Serial.print("Reading ");
    Serial.print(i + 1);
    Serial.print(": ");
    Serial.println(val);
    delay(100);
  }
  baseline = total / 20;
  Serial.print("Baseline set to: ");
  Serial.println(baseline);
  calibrated = true;
}

void loop() {
  int loudness = analogRead(LOUDNESS_PIN);
  Serial.print("Loudness: ");
  Serial.print(loudness);
  Serial.print(" | Baseline: ");
  Serial.print(baseline);
  Serial.print(" | Diff: ");
  Serial.println(loudness - baseline);

  if (loudness > baseline + sensitivity) {
    Serial.println("⚠️ Noise detected!");
    digitalWrite(LED_PIN, HIGH);  // optional visual indicator
  } else {
    digitalWrite(LED_PIN, LOW);
  }

  delay(200);
}
