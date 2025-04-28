#include <rpcWiFi.h>
#include <PubSubClient.h>
#include <ArduinoJson.h>
#include <Ultrasonic.h>

#define LED_PIN 4
#define SPEAKER_PIN 6
#define LOUDNESS_PIN A0
#define ULTRASONIC_PIN 2

Ultrasonic ultrasonic(ULTRASONIC_PIN);
WiFiClient wifiClient;
PubSubClient mqttClient(wifiClient);

// WiFi + MQTT
const char* ssid = "SSID";
const char* password = "PASSWORD";
const char* mqttServer = "test.mosquitto.org";
const int mqttPort = 1883;

// Motion/Sound Detection
const long motionThreshold = 100; // cm
const float alpha = 0.95; // smoothing factor
int soundBaseline = 0;
const int spikeThreshold = 7;

// Timing
unsigned long lastSensorReadTime = 0;
const unsigned long sensorInterval = 200; // Sensor read every 200ms

unsigned long lastBeepTime = 0;
const unsigned long beepCooldown = 1000; // Cooldown between beeps

unsigned long lastReconnectAttempt = 0;
const unsigned long reconnectInterval = 5000; // Try reconnecting MQTT every 5s

void reconnect() {
  if (!mqttClient.connected()) {
    Serial.println("Attempting MQTT reconnect...");
    if (mqttClient.connect("WioTerminalClient")) {
      Serial.println("MQTT connected!");
    } else {
      Serial.println("MQTT connection failed.");
    }
  }
}

void setup() {
  Serial.begin(115200);
  pinMode(LED_PIN, OUTPUT);
  pinMode(SPEAKER_PIN, OUTPUT);

  WiFi.begin(ssid, password);
  Serial.print("Connecting to WiFi...");
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\n WiFi connected!");
  Serial.print("IP Address: ");
  Serial.println(WiFi.localIP());

  mqttClient.setServer(mqttServer, mqttPort);
}

void loop() {
  unsigned long currentMillis = millis();
  bool soundMuted = false;


  // Maintain MQTT connection
  if (!mqttClient.connected()) {
    if (currentMillis - lastReconnectAttempt > reconnectInterval) {
      lastReconnectAttempt = currentMillis;
      reconnect();
    }
  } else {
    mqttClient.loop();
  }

  // Sensor read
  if (currentMillis - lastSensorReadTime >= sensorInterval) {
    lastSensorReadTime = currentMillis;

    long distance = ultrasonic.MeasureInCentimeters();
    int loudness = analogRead(LOUDNESS_PIN);

    // Update sound baseline normally
    soundBaseline = alpha * soundBaseline + (1 - alpha) * loudness;
    int delta = loudness - soundBaseline;

    bool motion = (distance > 0 && distance < motionThreshold);

    //  Mute sound detection shortly after it beeps
    if (currentMillis - lastBeepTime < beepCooldown) {
      soundMuted = true;
    } else {
      soundMuted = false;
    }

    bool sound = (!soundMuted && (delta > spikeThreshold)); // only allow if not muted

    Serial.print("Distance: ");
    Serial.print(distance);
    Serial.print(" cm | Loudness: ");
    Serial.print(loudness);
    Serial.print(" | Baseline: ");
    Serial.print(soundBaseline);
    Serial.print(" | ΔSound: ");
    Serial.print(delta);

    if (motion || sound) {
      Serial.print(" | Triggered by: ");
      if (motion && sound) Serial.println("MOTION + SOUND");
      else if (motion) Serial.println("MOTION");
      else Serial.println("SOUND");

      digitalWrite(LED_PIN, HIGH);

      if (currentMillis - lastBeepTime >= beepCooldown) {
        tone(SPEAKER_PIN, 1000, 300);
        lastBeepTime = currentMillis;

        StaticJsonDocument<100> doc;
        doc["type"] = motion && sound ? "motion+sound" : (motion ? "motion" : "sound");
        char buffer[128];
        serializeJson(doc, buffer);
        mqttClient.publish("home/alerts", buffer);
        Serial.println("Alert sent!");
      }
    } else {
      digitalWrite(LED_PIN, LOW);
      Serial.println(" | No intrusion");
    }
  }
}
