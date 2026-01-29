// Include required libraries
#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <DHT.h>
#include <SoftwareSerial.h>
#include <BlynkSimpleEsp8266.h>
#include <ESP8266WiFi.h>

#define BLYNK_TEMPLATE_ID "TMPL3qcgg3mfB"
#define BLYNK_TEMPLATE_NAME "Coal Mining"
#define BLYNK_AUTH_TOKEN "5IffjNeMDXEMQTc11SMKdJLW4yc7_MdE"

// Define Pins
#define DHTPIN D4       // DHT11 Data pin
#define DHTTYPE DHT11
DHT dht(DHTPIN, DHTTYPE);

#define MQ_SENSOR A0    // MQ sensor Analog pin
#define FLAME_SENSOR D5 // Flame sensor Digital pin
#define BUZZER D6       // Buzzer pin

// LCD I2C Configuration
LiquidCrystal_I2C lcd(0x27, 16, 2); // LCD I2C Address 0x27

// GSM Module (SIM800C)
SoftwareSerial sim800(D7, D8); // SIM800C TX → D7, RX → D8

// Blynk Configuration
char auth[] = BLYNK_AUTH_TOKEN;
char ssid[] = "SANTHO";
char pass[] = "12345678";

void setup() {
    Serial.begin(115200);
    sim800.begin(9600);
    dht.begin();
    lcd.init();
    lcd.backlight();
    
    pinMode(MQ_SENSOR, INPUT);
    pinMode(FLAME_SENSOR, INPUT);
    pinMode(BUZZER, OUTPUT);

    lcd.setCursor(0, 0);
    lcd.print(" Miner Safety ");
    lcd.setCursor(0, 1);
    lcd.print("Monitoring... ");
    delay(2000);

    Serial.println("System Initialized!");

    connectWiFi();  // Connect WiFi initially
    Blynk.config(auth);
}

void loop() {
    ensureWiFiConnected();  // Check and reconnect WiFi if needed
    Blynk.run();
    
    float temp = dht.readTemperature();
    if (isnan(temp)) temp = -1;

    int gasLevel = analogRead(MQ_SENSOR);
    int flameStatus = digitalRead(FLAME_SENSOR);

    // Send data to Blynk
    Blynk.virtualWrite(V0, temp);
    Blynk.virtualWrite(V1, gasLevel);
    Blynk.virtualWrite(V2, flameStatus);

    // Display Data on LCD
    lcd.setCursor(0, 0);
    lcd.print("Temp: ");
    if (temp != -1) lcd.print(temp); else lcd.print("--");
    lcd.print("C  ");

    lcd.setCursor(0, 1);
    lcd.print("Gas: "); lcd.print(gasLevel); lcd.print("  ");

    Serial.print("Temp: "); Serial.print(temp); Serial.print("C | ");
    Serial.print("Gas Level: "); Serial.print(gasLevel); Serial.print(" | ");
    Serial.print("Flame: "); Serial.println(flameStatus);

    // Fire Detection
    if (flameStatus == LOW) {
        lcd.setCursor(10, 1);
        lcd.print("FIRE!");
        digitalWrite(BUZZER, HIGH);
        alertUser("🔥 Fire Detected in Mine! 🔥");
    }

    // Gas or Temperature Threshold Alert
    if (temp > 50 || gasLevel > 600) {
        digitalWrite(BUZZER, HIGH);
        alertUser("⚠ Dangerous Condition! High Gas ⚠");
    } else if (temp > 40) {
        digitalWrite(BUZZER, HIGH);
        alertUser("⚠ Dangerous Condition! High Temp ⚠");
    } else {
        digitalWrite(BUZZER, LOW);
    }

    delay(3000);
}

// Function to connect WiFi
void connectWiFi() {
    Serial.println("Connecting to WiFi...");
    WiFi.begin(ssid, pass);
    int attempts = 0;
    
    while (WiFi.status() != WL_CONNECTED && attempts < 20) {
        delay(1000);
        Serial.print(".");
        attempts++;
    }

    if (WiFi.status() == WL_CONNECTED) {
        Serial.println("\nConnected to WiFi");
    } else {
        Serial.println("\nFailed to connect to WiFi");
    }
}

// Function to ensure WiFi stays connected
void ensureWiFiConnected() {
    if (WiFi.status() != WL_CONNECTED) {
        Serial.println("WiFi disconnected! Reconnecting...");
        WiFi.disconnect();
        WiFi.begin(ssid, pass);
        
        int attempts = 0;
        while (WiFi.status() != WL_CONNECTED && attempts < 10) {
            delay(1000);
            Serial.print(".");
            attempts++;
        }

        if (WiFi.status() == WL_CONNECTED) {
            Serial.println("\nReconnected to WiFi!");
        } else {
            Serial.println("\nFailed to reconnect to WiFi");
        }
    }
}

// Function to Send SMS Alert via SIM800C
void alertUser(String message) {
    Serial.println("Sending SMS Alert...");
    
    sim800.println("AT");
    delay(1000);
    sim800.println("AT+CMGF=1");  
    delay(1000);
    sim800.println("AT+CMGS=\"+917639560872\""); 
    delay(1000);
    sim800.print(message);
    delay(1000);
    sim800.write(26); 
    delay(5000);
    
    Serial.println("SMS Sent!");
}