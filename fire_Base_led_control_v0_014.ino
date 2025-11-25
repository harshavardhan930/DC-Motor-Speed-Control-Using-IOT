#include <WiFi.h>
#include <Firebase_ESP_Client.h>
#include <TFT_eSPI.h>
#include <BluetoothSerial.h>

BluetoothSerial SerialBT; 

/* 1. Define the WiFi credentials */
#define WIFI_SSID "Moto Link"
#define WIFI_PASSWORD "The_speed_control"

/* 2. Define the API Key */
#define API_KEY "AIzaSyDYg4lpp_IFbsABiwJy6aXTN0aYhJatg50"

/* 3. Define the RTDB URL */
#define DATABASE_URL "https://air-monitoring-2ec51-default-rtdb.firebaseio.com/" 

/* 4. Define the user Email and password */
#define USER_EMAIL "raju2292003@gmail.com"
#define USER_PASSWORD "harsha@8002"
#define BUZZER_PIN 25  // Replace with your buzzer pin

// Define Firebase Data object
FirebaseData fbdo;
FirebaseAuth auth;
FirebaseConfig config;

unsigned long sendDataPrevMillis = 0;

// Motor Driver Pins (L293D)
const int motor1Pin1 = 27;  
const int motor1Pin2 = 26;  
const int enable1Pin = 14;  
const int screenled = 12;  


// PWM properties
const int freq = 30000;
const int pwmChannel = 0;
const int resolution = 8;

// Motor Control Variables
int SPEED = 0;       // Motor speed (0-225)
int Direction = 1;   // Motor direction (1 = forward, 0 = backward)
int ledState = 0;    // Motor ON/OFF state
int timer = 0;       // Motor timer in minutes
// TFT Display
TFT_eSPI tft = TFT_eSPI();

void setup() {
  Serial.begin(115200);

SerialBT.begin("MOTO LINK"); // Set a name for Bluetooth server

  uint16_t calData[5] = { 306, 3494, 339, 3272, 7 };
  tft.setTouch(calData);
  
  pinMode(motor1Pin1, OUTPUT);
  pinMode(motor1Pin2, OUTPUT);
  pinMode(enable1Pin, OUTPUT);
  pinMode(screenled, OUTPUT);
  pinMode(BUZZER_PIN, OUTPUT);

  digitalWrite(screenled, HIGH);  // turn the LED on (HIGH is the voltage level)

  // Configure PWM channel
  ledcSetup(pwmChannel, freq, resolution);
  ledcAttachPin(enable1Pin, pwmChannel);

  // Initialize TFT Display
  tft.init();
  tft.setRotation(1);
  tft.fillScreen(TFT_BLACK);
  tft.setTextColor(TFT_WHITE);
  tft.setTextSize(2);


  tft.setCursor(50, 10);
  tft.setTextColor(TFT_ORANGE);
  tft.setTextSize(4);
  tft.print("MOTO LINK");
  
  tft.setTextColor(TFT_GREEN);
  tft.setTextSize(2);
  tft.setCursor(10, 50);
  tft.print("Set Your Mobile/Router");
   tft.setCursor(10, 80);
  tft.print("hotspot Credentials ");
  tft.setTextColor(TFT_WHITE);
  tft.setCursor(10, 110);
  tft.print("Wifi : Moto Link");
  tft.setCursor(10, 140);
  tft.print("Pass : The_speed_control");
  delay(2000);

  // Connect to Wi-Fi
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  Serial.print("Connecting to Wi-Fi");
  while (WiFi.status() != WL_CONNECTED) {
    Serial.print(".");
     tft.setCursor(50, 170);
  tft.setTextColor(TFT_RED);
  tft.print("Wifi not Connected");
 digitalWrite(BUZZER_PIN, HIGH);  // turn the LED on (HIGH is the voltage level)
  delay(50);                      // wait for a second
  digitalWrite(BUZZER_PIN, LOW);   // turn the LED off by making the voltage LOW
  delay(1000);  

  }
  Serial.println("\nConnected to Wi-Fi");
  tft.fillScreen(TFT_BLACK);

  // Firebase Setup
  config.api_key = API_KEY;
  auth.user.email = USER_EMAIL;
  auth.user.password = USER_PASSWORD;
  config.database_url = DATABASE_URL;

  Firebase.reconnectNetwork(true);
  fbdo.setBSSLBufferSize(4096, 1024);
  fbdo.setResponseSize(2048);
  Firebase.begin(&config, &auth);
  Firebase.setDoubleDigits(5);
  config.timeout.serverResponse = 10 * 1000;
}

unsigned long motorStartTime = 0;
bool motorRunning = false;
bool timerEnabled = false;
const float motorVoltage = 12.0;





void loop() {
  Touch();
  updateDisplay();


  if (Firebase.ready() && (millis() - sendDataPrevMillis > 10 || sendDataPrevMillis == 0)) {
    sendDataPrevMillis = millis();

    // Read ledState from Firebase
    String ledStateStr;
    if (Firebase.RTDB.getString(&fbdo, "/led/state", &ledStateStr)) {
      ledState = ledStateStr.toInt();
      Serial.print("Led State: ");
      Serial.println(ledState);
    } else { 
      Serial.println(fbdo.errorReason().c_str());
      Firebase.RTDB.setInt(&fbdo, "/led/state", 0);
    }
    Touch();
    
    // Read motor speed from Firebase
    String SPEEDStr;
    if (Firebase.RTDB.getString(&fbdo, "/led/SPEED", &SPEEDStr)) {
      SPEED = SPEEDStr.toInt();
      Serial.print("Speed: ");
      Serial.println(SPEED);
    } else {
      Serial.println(fbdo.errorReason().c_str());
      Firebase.RTDB.setInt(&fbdo, "/led/SPEED", 225);
    }
    Touch();

    // Read direction from Firebase
    String DirectionStr;
    if (Firebase.RTDB.getString(&fbdo, "/led/Direction", &DirectionStr)) {
      Direction = DirectionStr.toInt();
      Serial.print("Direction: ");
      Serial.println(Direction);
    } else {
      Serial.println(fbdo.errorReason().c_str());
      Firebase.RTDB.setInt(&fbdo, "/led/Direction", 1);
    }
    Touch();

    // Read timer value from Firebase
    String timerStr;
    if (Firebase.RTDB.getString(&fbdo, "/led/timer", &timerStr)) {
      timer = timerStr.toInt();
      Serial.print("Timer: ");
      Serial.print(timer);
      Serial.println(" minutes");
    } else {
      Serial.println(fbdo.errorReason().c_str());
      Firebase.RTDB.setInt(&fbdo, "/led/timer", 1);
    }
    Touch();

    // Read timer enabled flag from Firebase
    String timerEnabledStr;
    if (Firebase.RTDB.getString(&fbdo, "/led/timer_enabled", &timerEnabledStr)) {
      timerEnabled = timerEnabledStr.toInt();
      Serial.print("Timer Enabled: ");
      Serial.println(timerEnabled);
    } else {
      Serial.println(fbdo.errorReason().c_str());
      Firebase.RTDB.setInt(&fbdo, "/led/timer_enabled", 0);
    }
    Touch();
//-----------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------motor control logic
    // Motor Control Logic
    if (ledState == 0) {
      
      // Stop motor if ledState is 0
      Serial.println("Motor Stopped");
      digitalWrite(motor1Pin1, LOW);
      digitalWrite(motor1Pin2, LOW);
      ledcWrite(pwmChannel, 0);
      motorRunning = false;
      Firebase.RTDB.setInt(&fbdo, "/led/time_left", 0);
    } else {
      digitalWrite(BUZZER_PIN, HIGH);  // turn the LED on (HIGH is the voltage level)
      delay(50);                      // wait for a second
      digitalWrite(BUZZER_PIN, LOW);   // turn the LED off by making the voltage LOW 
      // If motor is not already running, start it
      if (!motorRunning) {
        Serial.println("Starting Motor...");
        motorStartTime = millis();
        motorRunning = true;
      }

      // Run motor in the set direction
      if (Direction == 1) {
        Serial.println("Motor Moving Forward");
        digitalWrite(motor1Pin1, HIGH);
        digitalWrite(motor1Pin2, LOW);
      } else {
        Serial.println("Motor Moving Backward");
        digitalWrite(motor1Pin1, LOW);
        digitalWrite(motor1Pin2, HIGH);
      }
      ledcWrite(pwmChannel, SPEED); // Set motor speed

      // Calculate motor speed estimation
      float pwmDutyCycle = SPEED / 255.0; // Convert PWM value to duty cycle (0 to 1)
      float estimatedRPM = pwmDutyCycle * motorVoltage * 10; // Example calculation (modify based on motor specs)
      Serial.print("Estimated Motor Speed: ");
      Serial.print(estimatedRPM);
      Serial.println(" RPM");
      Firebase.RTDB.setFloat(&fbdo, "/led/motor_speed", estimatedRPM);
    }
    //-----------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------motor control logic
  }

  // Check if timer is enabled and motor is running
  if (timerEnabled && motorRunning) {
    unsigned long elapsedTime = millis() - motorStartTime;
    unsigned long remainingTime = (timer * 60 * 1000) - elapsedTime;
    unsigned long remainingSeconds = remainingTime / 1000;
    Serial.print("Time left: ");
    Serial.print(remainingSeconds);
    Serial.println(" seconds");
    tft.setTextColor(TFT_WHITE);
    tft.fillRect(0, 200, 120, 200, TFT_BLACK); // ON
    tft.setCursor(10, 210);
    tft.println(remainingSeconds);

    Firebase.RTDB.setInt(&fbdo, "/led/time_left", remainingSeconds);

    if (elapsedTime >= (timer * 60 * 1000)) {
      digitalWrite(BUZZER_PIN, HIGH);  // turn the LED on (HIGH is the voltage level)
      delay(1000);                      // wait for a second
      digitalWrite(BUZZER_PIN, LOW);   // turn the LED off by making the voltage LOW 
      delay(500);
      digitalWrite(BUZZER_PIN, HIGH);  // turn the LED on (HIGH is the voltage level)
      delay(500);                      // wait for a second
      digitalWrite(BUZZER_PIN, LOW);   // turn the LED off by making the voltage LOW 
      Serial.println("Timer completed. Stopping Motor...");
      digitalWrite(motor1Pin1, LOW);
      digitalWrite(motor1Pin2, LOW);
      ledcWrite(pwmChannel, 0);
      motorRunning = false;
      
      Firebase.RTDB.setInt(&fbdo, "/led/state", 0);
      Firebase.RTDB.setInt(&fbdo, "/led/time_left", 0);
    }
  }
  SerialBT.print(ledState);
  SerialBT.print(",");
  SerialBT.print(Direction);
  SerialBT.print(",");
  SerialBT.print(SPEED);
  SerialBT.print(",");
}
int button1_x = 135, button1_y = 10, button_w = 80, button_h = 60;
int button2_x = 225, button2_y = 10;
int button3_x = 135, button3_y = 90;
int button4_x = 225, button4_y = 90;
int button5_x = 135, button5_y = 170;
int button6_x = 225, button6_y = 170;

uint16_t button1_color = TFT_RED;
uint16_t button2_color = TFT_GREEN;
uint16_t button3_color = TFT_BLUE;
uint16_t button4_color = TFT_YELLOW;
uint16_t button5_color = TFT_WHITE;
uint16_t button6_color = TFT_ORANGE;

void updateDisplay() {
  //tft.fillScreen(TFT_BLACK);
  tft.fillRect(0, 0, 120, 200, TFT_BLACK); // ON

  
  // Display Motor Status
  tft.setCursor(10, 10);
  tft.setTextColor(TFT_WHITE);
  tft.print("Status:");
  tft.setCursor(10, 30);
  tft.println(ledState == 1 ? "ON" : "OFF");

     tft.setCursor(10, 60);
  tft.print("Direction:");
  tft.setCursor(10, 90);
  tft.println(Direction == 1 ? "Forward" : "Backward");

 tft.setCursor(10, 120);
  tft.print("Speed:");
    tft.setCursor(10, 150);
  tft.println(SPEED);

  tft.setCursor(10, 180);
  tft.print("Timer :");


  

  // Draw buttons with colors using variables
  tft.fillRect(button1_x, button1_y, button_w, button_h, button1_color); // ON
  tft.fillRect(button2_x, button2_y, button_w, button_h, button2_color); // OFF
  tft.fillRect(button3_x, button3_y, button_w, button_h, button3_color); // Forward
  tft.fillRect(button4_x, button4_y, button_w, button_h, button4_color); // Backward
  tft.fillRect(button5_x, button5_y, button_w, button_h, button5_color); // Increase Speed
  tft.fillRect(button6_x, button6_y, button_w, button_h, button6_color); // Decrease Speed

  // Add text labels
  tft.setTextColor(TFT_BLACK);
  tft.setCursor(button1_x + 20, button1_y + 25);
  tft.print("ON");

  tft.setCursor(button2_x + 20, button2_y + 25);
  tft.print("OFF");

  tft.setCursor(button3_x + 10, button3_y + 25);
  tft.print("FWD");

  tft.setCursor(button4_x + 20, button4_y + 25);
  tft.print("BWD");

  tft.setCursor(button5_x + 37, button5_y + 25);
  tft.print("+");

  tft.setCursor(button6_x + 37, button6_y + 25);
  tft.print("-");
}

void Touch() {
  uint16_t x, y;
  if (tft.getTouch(&x, &y)) {
    if (x > button1_x && x < button1_x + button_w && y > button1_y && y < button1_y + button_h) {
      digitalWrite(BUZZER_PIN, HIGH);  // turn the LED on (HIGH is the voltage level)
      delay(50);                      // wait for a second
      digitalWrite(BUZZER_PIN, LOW);   // turn the LED off by making the voltage LOW 
      ledState = 1;
      updateDisplay();
      Firebase.RTDB.setInt(&fbdo, "/led/state", 1);
      
    } else if (x > button2_x && x < button2_x + button_w && y > button2_y && y < button2_y + button_h) {
      digitalWrite(BUZZER_PIN, HIGH);  // turn the LED on (HIGH is the voltage level)
      delay(50);                      // wait for a second
      digitalWrite(BUZZER_PIN, LOW);   // turn the LED off by making the voltage LOW 
      ledState = 0;
      updateDisplay();
      Firebase.RTDB.setInt(&fbdo, "/led/state", 0);

    } else if (x > button3_x && x < button3_x + button_w && y > button3_y && y < button3_y + button_h) {
      digitalWrite(BUZZER_PIN, HIGH);  // turn the LED on (HIGH is the voltage level)
      delay(50);                      // wait for a second
      digitalWrite(BUZZER_PIN, LOW);   // turn the LED off by making the voltage LOW 
      Direction = 1;
      updateDisplay();
      Firebase.RTDB.setInt(&fbdo, "/led/Direction", 1);

    } else if (x > button4_x && x < button4_x + button_w && y > button4_y && y < button4_y + button_h) {
      digitalWrite(BUZZER_PIN, HIGH);  // turn the LED on (HIGH is the voltage level)
      delay(50);                      // wait for a second
      digitalWrite(BUZZER_PIN, LOW);   // turn the LED off by making the voltage LOW 
      Direction = 0;
      updateDisplay();
      Firebase.RTDB.setInt(&fbdo, "/led/Direction", 0);

    } else if (x > button5_x && x < button5_x + button_w && y > button5_y && y < button5_y + button_h) {
      digitalWrite(BUZZER_PIN, HIGH);  // turn the LED on (HIGH is the voltage level)
      delay(50);                      // wait for a second
      digitalWrite(BUZZER_PIN, LOW);   // turn the LED off by making the voltage LOW 
      SPEED = min(SPEED + 10, 255);
      updateDisplay();
      Firebase.RTDB.setInt(&fbdo, "/led/SPEED", SPEED);
 
    } else if (x > button6_x && x < button6_x + button_w && y > button6_y && y < button6_y + button_h) {
      digitalWrite(BUZZER_PIN, HIGH);  // turn the LED on (HIGH is the voltage level)
      delay(50);                      // wait for a second
      digitalWrite(BUZZER_PIN, LOW);   // turn the LED off by making the voltage LOW 
      SPEED = max(SPEED - 10, 130);
      updateDisplay();
      Firebase.RTDB.setInt(&fbdo, "/led/SPEED", SPEED);
    }
    // Motor Control Logic
    if (ledState == 0) {
      // Stop motor if ledState is 0
      Serial.println("Motor Stopped");
      digitalWrite(motor1Pin1, LOW);
      digitalWrite(motor1Pin2, LOW);
      ledcWrite(pwmChannel, 0);
      motorRunning = false;
      Firebase.RTDB.setInt(&fbdo, "/led/time_left", 0);
    } else {
      // If motor is not already running, start it
      if (!motorRunning) {
        Serial.println("Starting Motor...");
        motorStartTime = millis();
        motorRunning = true;
      }

      // Run motor in the set direction
      if (Direction == 1) {
        Serial.println("Motor Moving Forward");
        digitalWrite(motor1Pin1, HIGH);
        digitalWrite(motor1Pin2, LOW);
      } else {
        Serial.println("Motor Moving Backward");
        digitalWrite(motor1Pin1, LOW);
        digitalWrite(motor1Pin2, HIGH);
      }
      ledcWrite(pwmChannel, SPEED); // Set motor speed

      // Calculate motor speed estimation
      float pwmDutyCycle = SPEED / 255.0; // Convert PWM value to duty cycle (0 to 1)
      float estimatedRPM = pwmDutyCycle * motorVoltage * 10; // Example calculation (modify based on motor specs)
      Serial.print("Estimated Motor Speed: ");
      Serial.print(estimatedRPM);
      Serial.println(" RPM");
      Firebase.RTDB.setFloat(&fbdo, "/led/motor_speed", estimatedRPM);
    }
  }
}