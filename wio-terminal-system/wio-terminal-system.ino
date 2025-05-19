#include <rpcWiFi.h>
#include <PubSubClient.h>
#include <ArduinoJson.h>
#include <Ultrasonic.h>
#include <TFT_eSPI.h> 
#include <FlashStorage_SAMD.h>

// Button pins for Wio Terminal
#define BUTTON_A WIO_KEY_A      // Left button
#define BUTTON_B WIO_KEY_B      // Middle button
#define BUTTON_C WIO_KEY_C      // Right button
#define BUTTON_UP WIO_5S_UP     // Joystick up
#define BUTTON_DOWN WIO_5S_DOWN // Joystick down
#define BUTTON_LEFT WIO_5S_LEFT // Joystick left
#define BUTTON_RIGHT WIO_5S_RIGHT // Joystick right
#define BUTTON_PRESS WIO_5S_PRESS // Joystick press

#define LED_PIN 4
#define SPEAKER_PIN 6
#define LOUDNESS_PIN A0
#define ULTRASONIC_PIN 2
#define MAX_NETWORKS 20
#define CONFIG_FILE 0 

TFT_eSPI tft;
Ultrasonic ultrasonic(ULTRASONIC_PIN);
WiFiClient wifiClient;
PubSubClient mqttClient(wifiClient);


// WiFi Networks
int numNetworks = 0;
String networkSSIDs[MAX_NETWORKS];
int networkRSSI[MAX_NETWORKS];
int selectedNetwork = 0;
String password = "";
int keyboardSelection = 0;
int startDisplayIndex = 0;
const int MAX_DISPLAY_NETWORKS = 11;  // Maximum number of networks that can fit on screen


// Flash storage
typedef struct {
  char ssid[32];
  char password[64];
  bool valid;
} WiFiCredentials;
FlashStorage(wifi_storage, WiFiCredentials);

const char keyboard[4][10] = {
  {'1', '2', '3', '4', '5', '6', '7', '8', '9', '0'},
  {'q', 'w', 'e', 'r', 't', 'y', 'u', 'i', 'o', 'p'},
  {'a', 's', 'd', 'f', 'g', 'h', 'j', 'k', 'l', ' '},
  {'z', 'x', 'c', 'v', 'b', 'n', 'm', '<', '>', '^'}  
};
const char symbolsKeyboard[4][10] = {
  {'!', '@', '#', '$', '%', '^', '&', '*', '(', ')'},
  {'-', '_', '=', '+', '[', ']', '{', '}', '|', '\\'},
  {':', ';', '"', '\'', ',', '.', '/', '?', '~', '`'},
  {'ä', 'ö', 'å', 'æ', 'ˆ', '˜', 'µ ', '<', '>', '^'}
};
int kbRow = 0;
int kbCol = 0;


// WiFi + MQTT
String ssid = "";
String password_wifi = ""; 
const char* mqttServer = "broker.emqx.io";
const int mqttPort = 1883;

// Motion/Sound Detection
long motionThreshold = 100; // cm (default)

const float alpha = 0.95;    // smoothing factor
int soundBaseline = 0;
int spikeThreshold = 10;     // default

// Timing
unsigned long lastSensorReadTime = 0;
const unsigned long sensorInterval = 500;  // Sensor read every 500ms

unsigned long lastBeepTime = 0;
const unsigned long beepInterval = 1000;  // Beep every 1 second

unsigned long lastReconnectAttempt = 0;
const unsigned long reconnectInterval = 5000;  // Try reconnecting MQTT every 5s

unsigned long lastLedToggleTime = 0;
const unsigned long ledBlinkInterval = 500; // LED blinks every 500ms

unsigned long lastButtonDebounce = 0;
const unsigned long debounceDelay = 200; // Debounce time for buttons

const int MAX_WIFI_ATTEMPTS = 30; // Longer timeout for WiFi connection


// Flags
bool awaitingAcknowledgment = false;
bool monitoringEnabled = true; // DEFAULT: system starts as enabled
bool wifiConfigured = false;
bool setupMode = true;
bool showKeyboard = false;
bool shiftEnabled = false;
bool useSymbolsKeyboard = false;
bool ledState = false;

void reconnect() {
  if (!mqttClient.connected()) {
    Serial.println("Attempting MQTT reconnect...");
    if (mqttClient.connect("WioTerminalClient")) {
      Serial.println("MQTT connected!");
      mqttClient.subscribe("home/acknowledge");
      mqttClient.subscribe("home/monitoring");
      mqttClient.subscribe("home/settings");
    } else {
      Serial.println("MQTT connection failed.");
    }
  }
}

void mqttCallback(char* topic, byte* payload, unsigned int length) {
  payload[length] = '\0';  // Ensure the message is null-terminated
  String message = String((char*)payload);

  Serial.print("Message arrived [");
  Serial.print(topic);
  Serial.print("]: ");
  Serial.println(message);

  if (strcmp(topic, "home/acknowledge") == 0) {
    Serial.println("Acknowledgment received.");
    digitalWrite(LED_PIN, LOW);
    noTone(SPEAKER_PIN);
    awaitingAcknowledgment = false;

  } else if (strcmp(topic, "home/monitoring") == 0) {
    if (message == "enable") {
      monitoringEnabled = true;
      Serial.println("Monitoring ENABLED");
    } else if (message == "disable") {
      monitoringEnabled = false;
      Serial.println("Monitoring DISABLED");
      tft.fillScreen(TFT_BLACK);
      tft.setCursor(0, 0);
      tft.print("Monitoring: ");
      tft.setTextColor(tft.color565(96, 125, 139)); //Grey-Blue color
      tft.print("Disabled");
      tft.setTextColor(TFT_WHITE);

      // Also turn off any active alerts
      digitalWrite(LED_PIN, LOW);
      noTone(SPEAKER_PIN);
      awaitingAcknowledgment = false;
    }
    } else if (strcmp(topic, "home/settings/reset") == 0) {
      motionThreshold = 100;
      spikeThreshold = 10;
      Serial.println("Sensitivity reset to default: motion=100, sound=10");
      mqttClient.publish("home/settings/confirmation", "Settings resetting to default"); //Wio Terminal now publishes a confirmation message//


  } else if (strcmp(topic, "home/settings") == 0) {
    StaticJsonDocument<100> doc;
    DeserializationError error = deserializeJson(doc, message);
    if (!error) {
      if (doc.containsKey("motion")) {
        motionThreshold = doc["motion"];
        Serial.print("Motion threshold set to: ");
        Serial.println(motionThreshold);
      }
      if (doc.containsKey("sound")) {
        spikeThreshold = doc["sound"];
        Serial.print("Sound threshold set to: ");
        Serial.println(spikeThreshold);
      }
    } else {
      Serial.println("Failed to parse settings JSON.");
    }
  }
}

// Scan for available WiFi networks
void scanNetworks() {
  tft.fillScreen(TFT_BLACK);
  tft.setCursor(0, 0);
  tft.setTextSize(2);
  tft.println("Scanning WiFi networks...");
  
  int totalNetworks = WiFi.scanNetworks();
  numNetworks = 0;
  
  // Filter out duplicate SSIDs and empty names
  for (int i = 0; i < totalNetworks && numNetworks < MAX_NETWORKS; i++) {
    String currentSSID = WiFi.SSID(i);
    if (currentSSID.length() > 0) {
      bool isDuplicate = false;
      for (int j = 0; j < numNetworks; j++) {
        if (networkSSIDs[j] == currentSSID) {
          if (WiFi.RSSI(i) > networkRSSI[j]) {
            networkRSSI[j] = WiFi.RSSI(i);
          }
          isDuplicate = true;
          break;
        }
      }
      
      if (!isDuplicate) {
        networkSSIDs[numNetworks] = currentSSID;
        networkRSSI[numNetworks] = WiFi.RSSI(i);
        numNetworks++;
      }
    }
  }
    for (int i = 0; i < numNetworks - 1; i++) {
    for (int j = i + 1; j < numNetworks; j++) {
      if (networkRSSI[i] < networkRSSI[j]) {
        String tempSSID = networkSSIDs[i];
        int tempRSSI = networkRSSI[i];
        
        networkSSIDs[i] = networkSSIDs[j];
        networkRSSI[i] = networkRSSI[j];
        
        networkSSIDs[j] = tempSSID;
        networkRSSI[j] = tempRSSI;
      }
    }
  }
  selectedNetwork = 0;
}
// Display the available Wifi Networks
void drawWifiList() {
  tft.fillScreen(TFT_BLACK);
  tft.setCursor(0, 0);
  tft.setTextSize(2);
  tft.println("Available WiFi Networks:");

  if (selectedNetwork < startDisplayIndex) {
    startDisplayIndex = selectedNetwork;
  } else if (selectedNetwork >= startDisplayIndex + MAX_DISPLAY_NETWORKS) {
    startDisplayIndex = selectedNetwork - MAX_DISPLAY_NETWORKS + 1;
  }
  int displayNetworks = min(numNetworks - startDisplayIndex, MAX_DISPLAY_NETWORKS);
  for (int i = 0; i < displayNetworks; i++) {
    int networkIndex = startDisplayIndex + i;
    if (networkIndex == selectedNetwork) {
      tft.setTextColor(TFT_BLACK, TFT_WHITE);
    } else {
      tft.setTextColor(TFT_WHITE, TFT_BLACK);
    }

    // Calculate signal strength indicator
    int signal = 0;
    if (networkRSSI[networkIndex] > -50) signal = 4;
    else if (networkRSSI[networkIndex] > -65) signal = 3;
    else if (networkRSSI[networkIndex] > -75) signal = 2;
    else if (networkRSSI[networkIndex] > -85) signal = 1;
    
    String signalStr;
    for (int s = 0; s < signal; s++) {
      signalStr += "*";
    }
    
    // Truncate long SSIDs
    String displaySSID = networkSSIDs[networkIndex];
    if (displaySSID.length() > 15) {
      displaySSID = displaySSID.substring(0, 12) + "...";
    }

    while (displaySSID.length() < 16) {
      displaySSID += " ";
    }
    tft.println(displaySSID + " " + signalStr);
  }
    if (startDisplayIndex > 0) {
    tft.setCursor(300, 30);
    tft.print("^");  // Up indicator
  }
  if (startDisplayIndex + MAX_DISPLAY_NETWORKS < numNetworks) {
    tft.setCursor(300, 180);
    tft.print("v");  // Down indicator
  }
  tft.setTextColor(TFT_WHITE, TFT_BLACK);
  tft.setCursor(0, 220);
  tft.setTextSize(1.5);
  tft.println("Right btn:Select  Left btn:Refresh");
  tft.setTextSize(1.5);
}

void drawKeyboard() {
  tft.setTextSize(2);
  tft.fillRect(0, 80, 320, 160, TFT_BLACK);

  const char (*activeKeyboard)[10] = useSymbolsKeyboard ? symbolsKeyboard : keyboard;
  
  for (int row = 0; row < 4; row++) {
    for (int col = 0; col < 10; col++) {
      char key = activeKeyboard[row][col];
      
      String keyDisplay;
      tft.setTextSize(1.5);

      if (key == '<') keyDisplay = "DEL";
      else if (key == '>') keyDisplay = "OK";
      else if (key == '^') {
        if (useSymbolsKeyboard) {
          keyDisplay = "^";
        } else {
          keyDisplay = shiftEnabled ? "ABC" : "abc";
        }
      }
      else if (key == ' ') keyDisplay = "SPC";
      else {
        keyDisplay = String(key);
        tft.setTextSize(1.5);
        if (!useSymbolsKeyboard && shiftEnabled && key >= 'a' && key <= 'z') {
          keyDisplay.toUpperCase();
        }
      }
      
      if (row == kbRow && col == kbCol) {
        tft.setTextColor(TFT_BLACK, TFT_WHITE);
      } else {
        tft.setTextColor(TFT_WHITE, TFT_BLACK);
      }
      
      int x = col * 32;
      int y = 80 + row * 40;
      
      tft.fillRect(x, y, 30, 36, (row == kbRow && col == kbCol) ? TFT_WHITE : TFT_BLACK);
      tft.setCursor(x + 10, y + 12);
      tft.print(keyDisplay);
      tft.setTextSize(2);

    }
  }
}
// Project title and authors' name on bootup
void displayTitleScreen() {
  tft.fillScreen(TFT_BLACK);
  
  tft.setTextColor(TFT_WHITE);
  tft.setTextSize(3);
  tft.setCursor(15, 35);
  tft.println("HOME");
  tft.setCursor(15, 75);
  tft.println("MONITORING");
  tft.setCursor(15, 115);
  tft.println("SYSTEM");
  
  tft.setTextSize(1);
  tft.setCursor(10, 180);
  tft.println("Authors:");
  
  tft.setCursor(15, 195);
  tft.println("Muhammad Emad Zia");
  tft.setCursor(15, 210);
  tft.println("Yusuke Watanabe");
  
  tft.setCursor(173, 195);
  tft.println("Wesam Al-Zoainat");
  tft.setCursor(173, 210);
  tft.println("Xuyi Zhou");
  
  tft.setCursor(15, 225);
  tft.println("Husan Mubarik Qasim Waqar");
  tft.setTextSize(2);

  delay(4000); 
}
// Save the WiFi credentials
void saveWifiConfig() {
  WiFiCredentials config;
  
  config.valid = true;
  ssid.toCharArray(config.ssid, sizeof(config.ssid));
  password_wifi.toCharArray(config.password, sizeof(config.password));
  
  wifi_storage.write(config);
  Serial.println("Saved WiFi config");
}

bool loadWifiConfig() {
  WiFiCredentials config;
  wifi_storage.read(config);

  if (config.valid) {
    ssid = String(config.ssid);
    password_wifi = String(config.password);
  
    Serial.println("Loaded WiFi config");
    Serial.print("SSID: ");
    Serial.println(ssid);
    
    return true;
  }
  return false;
}

// Connect to WiFi and initialize MQTT
void connectToWifi() {
  tft.fillScreen(TFT_BLACK);
  tft.setCursor(0, 0);
  tft.println("Connecting to WiFi...");
  tft.println(ssid);
  
  WiFi.disconnect();  // Disconnect from any previous connections
  delay(1000);        // Give time to disconnect
  
  WiFi.begin(ssid.c_str(), password_wifi.c_str());
  
  int attempts = 0;
  while (WiFi.status() != WL_CONNECTED && attempts < MAX_WIFI_ATTEMPTS) {
    delay(500);
    tft.print(".");
    Serial.print(".");
    attempts++;
  }
  
  if (WiFi.status() == WL_CONNECTED) {
    Serial.println("\nWiFi connected!");
    Serial.print("Connected to: ");
    Serial.println(WiFi.SSID());
    Serial.print("IP address: ");
    Serial.println(WiFi.localIP());
    
    tft.fillScreen(TFT_BLACK);
    tft.setCursor(0, 0);
    tft.printf("WiFi connected (%s)", WiFi.SSID().c_str());

    delay(2000);
    tft.fillScreen(TFT_BLACK);
    
    mqttClient.setServer(mqttServer, mqttPort);
    mqttClient.setCallback(mqttCallback);
    reconnect();
    
    // Only save WiFi config if connection is successful
    saveWifiConfig();
    setupMode = false;
    wifiConfigured = true;
  } else {
    Serial.println("\nWiFi connection failed");
    tft.fillScreen(TFT_BLACK);
    tft.setCursor(0, 0);
    tft.println("WiFi connection failed");
    tft.println("Enter password again");
    tft.println("\nPress any button to retry");
    
    // Wait for button press
    while (digitalRead(BUTTON_A) == HIGH && 
           digitalRead(BUTTON_B) == HIGH && 
           digitalRead(BUTTON_C) == HIGH && 
           digitalRead(BUTTON_PRESS) == HIGH) {
      delay(100);
    }
    
    password = "";
    showKeyboard = true;
    setupMode = true;
    wifiConfigured = false;
    
    tft.fillScreen(TFT_BLACK);
    tft.setCursor(0, 0);
    tft.setTextSize(2);
    tft.println("Enter password for:");
    tft.println(ssid);
    tft.println("\nPassword: ");
    drawKeyboard();
    
    while (digitalRead(BUTTON_A) == LOW || 
           digitalRead(BUTTON_B) == LOW || 
           digitalRead(BUTTON_C) == LOW || 
           digitalRead(BUTTON_PRESS) == LOW) {
      delay(100);
    }
  }
}

void setup() {
  Serial.begin(115200);
  pinMode(LED_PIN, OUTPUT);
  pinMode(SPEAKER_PIN, OUTPUT);
  pinMode(BUTTON_A, INPUT_PULLUP);
  pinMode(BUTTON_B, INPUT_PULLUP);
  pinMode(BUTTON_C, INPUT_PULLUP);
  pinMode(BUTTON_UP, INPUT_PULLUP);
  pinMode(BUTTON_DOWN, INPUT_PULLUP);
  pinMode(BUTTON_LEFT, INPUT_PULLUP);
  pinMode(BUTTON_RIGHT, INPUT_PULLUP);
  pinMode(BUTTON_PRESS, INPUT_PULLUP);

  // Display on the Terminal screen
  tft.begin();
  tft.setRotation(3);
  tft.fillScreen(TFT_BLACK);
  tft.setTextColor(TFT_WHITE);
  displayTitleScreen();

  // Check for saved WiFi credentials
  if (loadWifiConfig()) {
    tft.fillScreen(TFT_BLACK);
    tft.setCursor(0, 0);
    tft.println("Checking for saved network...");
    
    int availableNetworks = WiFi.scanNetworks();
    bool networkFound = false;
    
    for (int i = 0; i < availableNetworks; i++) {
      if (WiFi.SSID(i) == ssid) {
        networkFound = true;
        break;
      }
    }
    
    if (networkFound) {
      // Only show the "Found saved network" message if it is actually available
      tft.fillScreen(TFT_BLACK);
      tft.setCursor(0, 0);
      tft.println("Found saved network:");
      tft.println(ssid);
      tft.println("\nPress left btn to connect");
      tft.println("Press right btn for new setup");
      
      while (true) {
        if (digitalRead(BUTTON_A) == LOW) {
          wifiConfigured = true;
          setupMode = false;
          connectToWifi();
          break;
        }
        if (digitalRead(BUTTON_C) == LOW) {
          scanNetworks();
          drawWifiList();
          break;
        }
        delay(100);
      }
    } else {
      // If saved network is not available, inform the user and go to network selection
      tft.fillScreen(TFT_BLACK);
      tft.setCursor(0, 0);
      tft.println("Saved network not found:");
      tft.println(ssid);
      tft.println("\nSelect a new network...");
      delay(2000);
      scanNetworks();
      drawWifiList();
    }
  } else {
    scanNetworks();
    drawWifiList();
  }
  
  if (!setupMode && wifiConfigured) {
    connectToWifi();
  }

  Serial.println("\nWiFi connected!");
  tft.fillScreen(TFT_BLACK);
  tft.setCursor(0, 0);
  tft.printf("WiFi connected (%s)", WiFi.SSID().c_str());
  delay(2000);
  tft.fillScreen(TFT_BLACK);
  Serial.print("IP Address: ");
  Serial.println(WiFi.localIP());

  mqttClient.setServer(mqttServer, mqttPort);
  mqttClient.setCallback(mqttCallback);
  mqttClient.subscribe("home/acknowledge");
  mqttClient.subscribe("home/monitoring");
  mqttClient.subscribe("home/settings");
  mqttClient.subscribe("home/settings/reset");
}
void loop() {
  unsigned long currentMillis = millis();

  // WiFi selection and configuration
  if (setupMode) {
    if (currentMillis - lastButtonDebounce > debounceDelay) {
      if (!showKeyboard) {
        if (digitalRead(BUTTON_UP) == LOW) {
          if (selectedNetwork > 0) {
            selectedNetwork--;
            drawWifiList();
          }
          lastButtonDebounce = currentMillis;
        }
        else if (digitalRead(BUTTON_DOWN) == LOW) {
          if (selectedNetwork < numNetworks - 1) {
            selectedNetwork++;
            drawWifiList();
          }
          lastButtonDebounce = currentMillis;
        }
        else if (digitalRead(BUTTON_PRESS) == LOW || digitalRead(BUTTON_A) == LOW) {
          String selectedSSID = networkSSIDs[selectedNetwork];
          
          // Check if the selected network matches the previously saved one
          WiFiCredentials savedConfig;
          wifi_storage.read(savedConfig);
          
          if (savedConfig.valid && selectedSSID == String(savedConfig.ssid)) {
            ssid = selectedSSID;
            password_wifi = String(savedConfig.password);
            
            tft.fillScreen(TFT_BLACK);
            tft.setCursor(0, 0);
            tft.setTextSize(2);
            tft.println("Using saved credentials for:");
            tft.println(ssid);
            tft.println("\nConnecting...");
            delay(1000);
            
            showKeyboard = false;
            setupMode = false;
            wifiConfigured = true;
            connectToWifi();
          } else {
            ssid = selectedSSID;
            password = "";
            showKeyboard = true;
            tft.fillScreen(TFT_BLACK);
            tft.setCursor(0, 0);
            tft.setTextSize(2);
            tft.println("Enter password for:");
            tft.println(ssid);
            tft.println("\nPassword: ");
            drawKeyboard();
          }
          lastButtonDebounce = currentMillis;
        }
        else if (digitalRead(BUTTON_C) == LOW) {
          scanNetworks();
          drawWifiList();
          lastButtonDebounce = currentMillis;
        }
      } else {
        if (digitalRead(BUTTON_UP) == LOW) {
          kbRow = (kbRow > 0) ? kbRow - 1 : 3;
          drawKeyboard();
          lastButtonDebounce = currentMillis;
        }
        else if (digitalRead(BUTTON_DOWN) == LOW) {
          kbRow = (kbRow < 3) ? kbRow + 1 : 0;
          drawKeyboard();
          lastButtonDebounce = currentMillis;
        }
        else if (digitalRead(BUTTON_LEFT) == LOW) {
          kbCol = (kbCol > 0) ? kbCol - 1 : 9;
          drawKeyboard();
          lastButtonDebounce = currentMillis;
        }
        else if (digitalRead(BUTTON_RIGHT) == LOW) {
          kbCol = (kbCol < 9) ? kbCol + 1 : 0;
          drawKeyboard();
          lastButtonDebounce = currentMillis;
        }
        else if (digitalRead(BUTTON_B) == LOW) {
          // Toggle between normal keyboard and symbols keyboard
          useSymbolsKeyboard = !useSymbolsKeyboard;
          drawKeyboard();
          lastButtonDebounce = currentMillis;
        }
        else if (digitalRead(BUTTON_PRESS) == LOW || digitalRead(BUTTON_A) == LOW) {
          char key = useSymbolsKeyboard ? symbolsKeyboard[kbRow][kbCol] : keyboard[kbRow][kbCol];
          if (key == '<') {
            if (password.length() > 0) {
              password.remove(password.length() - 1);
            }
          }
          else if (key == '>') {
            password_wifi = password;
            showKeyboard = false;
            setupMode = false;
            wifiConfigured = true;
            saveWifiConfig();
            connectToWifi();
          } else if (key == '^') {
            shiftEnabled = !shiftEnabled;
            drawKeyboard();
            lastButtonDebounce = currentMillis;
            return;
          } else {
            if (shiftEnabled && key >= 'a' && key <= 'z') {
              key = key - 32; // Convert to uppercase
            }
            password += key;
          }
          
          tft.fillRect(0, 50, 320, 20, TFT_BLACK);
          tft.setCursor(0, 50);
          tft.print("Password: ");
          tft.print(password);
          
          drawKeyboard();
          lastButtonDebounce = currentMillis;
        }
        else if (digitalRead(BUTTON_C) == LOW) {
          showKeyboard = false;
          drawWifiList();
          lastButtonDebounce = currentMillis;
        }
      }
    }
    return; 
  }
  // Attempt to reconnect WiFi if previously connected and is disconnected now
  if (WiFi.status() != WL_CONNECTED && wifiConfigured) {
    if (currentMillis - lastReconnectAttempt > reconnectInterval * 5) { // Use longer interval for WiFi
      lastReconnectAttempt = currentMillis;
      Serial.println("WiFi disconnected. Attempting to reconnect...");
      
      tft.fillScreen(TFT_BLACK);
      tft.setCursor(0, 0);
      tft.println("WiFi disconnected!");
      tft.println("Reconnecting...");
      
      connectToWifi();
    }
  }
  // Maintain MQTT connection
  if (!mqttClient.connected()) {
    if (currentMillis - lastReconnectAttempt > reconnectInterval) {
      lastReconnectAttempt = currentMillis;
      reconnect();
    }
  } else {
    mqttClient.loop();
  }

  // Only proceed if monitoring is enabled

  if (monitoringEnabled && !awaitingAcknowledgment) {
    if (currentMillis - lastSensorReadTime >= sensorInterval) {
      lastSensorReadTime = currentMillis;

      long distance = ultrasonic.MeasureInCentimeters();
      int loudness = analogRead(LOUDNESS_PIN);
      soundBaseline = alpha * soundBaseline + (1 - alpha) * loudness;
      int delta = loudness - soundBaseline;

      bool motion = (distance > 0 && distance < motionThreshold);
      bool sound = (delta > spikeThreshold);

      // Monitoring status and sensors data
      tft.fillScreen(TFT_BLACK); 
      tft.setCursor(0, 0);
      tft.setTextColor(TFT_WHITE);
      tft.print("Monitoring: ");
      // Set appropriate color based on state
      if (motion || sound) {
        tft.setTextColor(TFT_YELLOW);
        tft.println("On Hold");
      } 
      else {
        tft.setTextColor(TFT_GREEN);
        tft.println("Enabled");
      }

      tft.setTextColor(TFT_WHITE);
      tft.printf("Dist: %ld cm\n", distance);
      tft.printf("Loud: %d\n", loudness);
      
      if (motion && sound){
        tft.setTextColor(TFT_RED);
        tft.println("ALERT: Motion+Sound");
        tft.setTextColor(TFT_WHITE);
      }
      else if (motion){
        tft.setTextColor(TFT_RED);
        tft.println("ALERT: Motion");
        tft.setTextColor(TFT_WHITE);
      }
      else if (sound){
        tft.setTextColor(TFT_RED);
        tft.println("ALERT: Sound");
        tft.setTextColor(TFT_WHITE);
      }
  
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

        if (!awaitingAcknowledgment) {
          awaitingAcknowledgment = true;
          tone(SPEAKER_PIN, 1000, 300);
        }

        // Send alert message
        StaticJsonDocument<100> doc;
        doc["type"] = motion && sound ? "motion+sound" : (motion ? "motion" : "sound");
        char buffer[128];
        serializeJson(doc, buffer);
        mqttClient.publish("home/alerts", buffer);
        Serial.println("Alert sent!");
      } else {
        Serial.println(" | No intrusion");
      }
    }
  }

  // If awaiting acknowledgment, beep every second
  if (awaitingAcknowledgment && (currentMillis - lastBeepTime >= beepInterval)) {
    tone(SPEAKER_PIN, 1000, 300);
    lastBeepTime = currentMillis;
  }
  // If awaiting acknowledgment, blink LED
  if (awaitingAcknowledgment && (currentMillis - lastLedToggleTime >= ledBlinkInterval)) {
    lastLedToggleTime = currentMillis;
    ledState = !ledState;  // Toggle LED state
    digitalWrite(LED_PIN, ledState ? HIGH : LOW);
    }
    // If configuration button is pressed during normal operation
  if (digitalRead(BUTTON_C) == LOW && (currentMillis - lastButtonDebounce > debounceDelay)) {
    setupMode = true;
    scanNetworks();
    drawWifiList();
    lastButtonDebounce = currentMillis;
  }
}
