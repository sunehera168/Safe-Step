#include <WiFi.h>
#include <HTTPClient.h>
#include <TinyGPSPlus.h>
#include <HardwareSerial.h>
#include <time.h>


#define BLYNK_TEMPLATE_ID "TMPL6CPKl6Vu6"
#define BLYNK_TEMPLATE_NAME "Alert Notification"
#define BLYNK_AUTH_TOKEN "E-oAo7Vzyb5GooOqWDgjfJSQHqo_0DHu"
#define BLYNK_PRINT Serial
#include <BlynkSimpleEsp32.h>


TinyGPSPlus gps;
HardwareSerial gpsSerial(1);
#define GPS_RX 16
#define GPS_TX 17
#define GPS_BAUD 9600UL


const int SENSOR_PIN = 32;   
const int THRESHOLD = 200; 
const unsigned long WATER_SENSOR_INTERVAL = 10000UL; 
unsigned long lastWaterRead = 0;

char ssid[] = "Zubair";
char password[] = "zubair01407";


const char* serverURL = "https://www.circuitdigest.cloud/geolinker";
const char* apiKey    = "AVFFyrqQBwJy";
const char* deviceID  = "ESP-32_Tracker";


const unsigned long UPDATE_INTERVAL_MS = 5000UL; 
unsigned long lastUpdate = 0;
const int MIN_SAT_FOR_SEND = 3; 


const int TIMEZONE_OFFSET_HOURS = 6;
const int TIMEZONE_OFFSET_SECONDS = TIMEZONE_OFFSET_HOURS * 3600;


const char* ntpServer1 = "pool.ntp.org";
const char* ntpServer2 = "time.google.com";

#define Push_Button 14

char auth[] = BLYNK_AUTH_TOKEN;
String Message = "Emergency SOS Message";
unsigned long old = 0;
unsigned long current = 0;
int interval = 10;
int interval2 = 0;
bool wifiConnected = false;
bool blynkConnected = false;
bool buttonPressed = false;
bool lastButtonState = HIGH; 
unsigned long lastDebounceTime = 0;
unsigned long debounceDelay = 50;  


BLYNK_CONNECTED() {
  blynkConnected = true;
  Serial.println("✅ Blynk server connected successfully!");
  Serial.println("📱 Device is now ready to send notifications");
}

BLYNK_DISCONNECTED() {
  blynkConnected = false;
  Serial.println("❌ Blynk server disconnected!");
}


String makeBangladeshTimestampFromGPS() {
  if (gps.date.isValid() && gps.time.isValid()) {

    int hour = gps.time.hour() + TIMEZONE_OFFSET_HOURS;
    int day = gps.date.day();
    int month = gps.date.month();
    int year = gps.date.year();
    

    if (hour >= 24) {
      hour -= 24;
      day++;

      if (day > 31) {
        day = 1;
        month++;
        if (month > 12) {
          month = 1;
          year++;
        }
      }
    }
    
    char buf[32];
    sprintf(buf, "%04u-%02u-%02u %02u:%02u:%02u",
            year, month, day,
            hour, gps.time.minute(), gps.time.second());
    return String(buf);
  }
  return String("");
}

String makeBangladeshTimestampFromNTP() {
  time_t now = time(nullptr);
  if (now <= 0) return String("");
  

  time_t bangladesh_time = now + TIMEZONE_OFFSET_SECONDS;
  struct tm t;
  gmtime_r(&bangladesh_time, &t);
  
  char buf[32];
  sprintf(buf, "%04d-%02d-%02d %02d:%02d:%02d",
          t.tm_year + 1900, t.tm_mon + 1, t.tm_mday,
          t.tm_hour, t.tm_min, t.tm_sec);
  return String(buf);
}

String getBangladeshTimestamp() {
  String s = makeBangladeshTimestampFromGPS();
  if (s.length() > 0) return s;
  s = makeBangladeshTimestampFromNTP();
  if (s.length() > 0) return s;
  return String(""); 
}

void ensureWiFiConnected() {
  if (WiFi.status() == WL_CONNECTED) return;
  Serial.print("WiFi disconnected. Reconnecting to ");
  Serial.println(ssid);
  WiFi.disconnect(true);
  WiFi.begin(ssid, password);
  unsigned long start = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - start < 15000UL) {
    Serial.print(".");
    delay(500);
  }
  Serial.println();
  if (WiFi.status() == WL_CONNECTED) {
    Serial.print("WiFi reconnected, IP: ");
    Serial.println(WiFi.localIP());
    configTime(0, 0, ntpServer1, ntpServer2); 
  } else {
    Serial.println("WiFi reconnect failed.");
  }
}


void handleBlynkButton() {
  current = millis();
  interval2 = (current - old) / 1000;
  

  int reading = digitalRead(Push_Button);
  

  if (reading != lastButtonState) {
    lastDebounceTime = millis();
  }
  
  if ((millis() - lastDebounceTime) > debounceDelay) {

    if (reading != buttonPressed) {
      buttonPressed = reading;
      

      if (buttonPressed == LOW) {
        if (interval2 >= 3) {  
          Serial.println("🔄 Button pressed detected!");
          Serial.println("📤 Sending notification to Blynk server...");
          

          String enhancedMessage = Message;
          if (gps.location.isValid()) {
            enhancedMessage += " | GPS Location: Lat: " + String(gps.location.lat(), 6) + ", Lng: " + String(gps.location.lng(), 6);
            if (gps.satellites.isValid()) {
              enhancedMessage += " | Satellites: " + String(gps.satellites.value());
            }
            if (gps.date.isValid() && gps.time.isValid()) {
              String bdTime = makeBangladeshTimestampFromGPS();
              enhancedMessage += " | Time: " + bdTime;
            }
          } else {
            enhancedMessage += " | GPS Location: Not available";
          }
          
          if (wifiConnected && blynkConnected) {
            Blynk.logEvent("notification", enhancedMessage);
            Serial.println("✅ Notification sent successfully!");
            Serial.println("📩 Check your Blynk app for the emergency message");
            Serial.println("📍 Message: " + enhancedMessage);
          } else {
            Serial.println("❌ Cannot send notification - Connection issues:");
            if (!wifiConnected) Serial.println("   - WiFi not connected");
            if (!blynkConnected) Serial.println("   - Blynk not connected");
          }
          

          old = millis();
          interval2 = 0;
        } else {
          Serial.println("⏳ Cooldown active - Please wait before pressing again");
        }
      } else {

        Serial.println("🔼 Button released");
      }
    }
  }
  

  lastButtonState = reading;
}


void wifi_testing() {
  static bool lastWifiStatus = false;
  
  if (WiFi.status() != WL_CONNECTED) {
    if (wifiConnected) {
      wifiConnected = false;
      Serial.println("❌ WiFi connection lost!");
      Serial.print("🔄 Attempting to reconnect to: ");
      Serial.println(ssid);
    }
    
    Serial.print(".");
    delay(250);
    delay(250);
    
    current = millis();
    if ((current - old) / 1000 > interval) {
      Serial.println("\n🔄 WiFi connection timeout - Restarting ESP...");
      ESP.restart();
    }
  } else {
    if (!wifiConnected) {
      wifiConnected = true;
      Serial.println("\n✅ WiFi connected successfully!");
      Serial.print("📶 IP Address: ");
      Serial.println(WiFi.localIP());
      Serial.print("📶 Signal Strength: ");
      Serial.print(WiFi.RSSI());
      Serial.println(" dBm");
    }
  }
}


const unsigned long PULSE_TIMEOUT = 30000UL; 


float measureDistanceCm() {
  digitalWrite(5, LOW); 
  delayMicroseconds(2);

  digitalWrite(5, HIGH);
  delayMicroseconds(10);
  digitalWrite(5, LOW);

  unsigned long duration = pulseIn(18, HIGH, PULSE_TIMEOUT); 
  if (duration == 0) return -1.0f; 

  float distance = duration / 58.0f;
  return distance;
}

void readWaterSensor() {
  int rawValue = analogRead(SENSOR_PIN);

  Serial.print("[WATER SENSOR] Raw Value: ");
  Serial.print(rawValue);

  if (rawValue >= THRESHOLD) {
    Serial.println("  -> Wet");
  } else {
    Serial.println("  -> Dry");
  }
}


void setup() {
  Serial.begin(115200);
  delay(200);

  Serial.println();
  Serial.println("ESP32 TinyGPS++ -> GeoLinker Web App (Bangladesh Time) + Button on GPIO14 + Water Sensor + Blynk");
  Serial.print("GPS Serial on RX=");
  Serial.print(GPS_RX);
  Serial.print(" TX=");
  Serial.println(GPS_TX);

  gpsSerial.begin(GPS_BAUD, SERIAL_8N1, GPS_RX, GPS_TX);
  Serial.print("Started GPS UART @ ");
  Serial.println(GPS_BAUD);

  analogReadResolution(12); 
  analogSetPinAttenuation(SENSOR_PIN, ADC_11db); 
  Serial.println("Water sensor initialized on GPIO32");


  pinMode(5, OUTPUT);
  pinMode(18, INPUT);
  digitalWrite(5, LOW);


  pinMode(Push_Button, INPUT_PULLUP);  
  
  WiFi.mode(WIFI_STA);
  WiFi.begin(ssid, password);
  
  Serial.print("🔗 Connecting to WiFi: ");
  Serial.println(ssid);
  
  wifi_testing();
  
  Serial.println("🌐 Connecting to Blynk Server...");
  Blynk.config(auth);
  Blynk.connect();
  

  lastButtonState = digitalRead(Push_Button);
  Serial.println("✅ System initialized. Waiting for button press...");


  configTime(0, 0, ntpServer1, ntpServer2);
  Serial.println("NTP configured (UTC).");
  Serial.println("Timezone: Bangladesh (UTC+6)");

  Serial.println("Setup complete. Waiting for GPS fix...");
  Serial.println("---------------------------------------");
}

void loop() {

  Blynk.run();
  
  wifi_testing();
  
  handleBlynkButton();
  

  while (gpsSerial.available()) {
    char c = gpsSerial.read();
    gps.encode(c);
  }


  static unsigned long lastDbg = 0;
  if (millis() - lastDbg >= 2000) {
    lastDbg = millis();
    if (gps.location.isValid()) {
      Serial.print("GPS FIX ✓ ");
      Serial.print("Lat: "); Serial.print(gps.location.lat(), 6);
      Serial.print(" Lon: "); Serial.print(gps.location.lng(), 6);
      Serial.print(" Sats: ");
      Serial.println(gps.satellites.isValid() ? gps.satellites.value() : 0);
      

      if (gps.date.isValid() && gps.time.isValid()) {
        Serial.print("UTC Time: ");
        Serial.print(gps.date.year()); Serial.print("-");
        Serial.print(gps.date.month()); Serial.print("-");
        Serial.print(gps.date.day()); Serial.print(" ");
        Serial.print(gps.time.hour()); Serial.print(":");
        Serial.print(gps.time.minute()); Serial.print(":");
        Serial.println(gps.time.second());
        
        String bdTime = makeBangladeshTimestampFromGPS();
        Serial.print("BD Time:  ");
        Serial.println(bdTime);
      }
    } else {
      Serial.print("No fix yet. Sats: ");
      Serial.println(gps.satellites.isValid() ? gps.satellites.value() : 0);
    }
  }


  if (millis() - lastWaterRead >= WATER_SENSOR_INTERVAL) {
    lastWaterRead = millis();
    readWaterSensor();
  }


  if (millis() - lastUpdate >= UPDATE_INTERVAL_MS) {
    lastUpdate = millis();

    bool canSend = true;


    if (!gps.location.isValid()) {
      Serial.println("[INFO] Not sending: GPS location invalid.");
      canSend = false;
    }
    int sats = gps.satellites.isValid() ? gps.satellites.value() : 0;
    if (sats < MIN_SAT_FOR_SEND) {
      Serial.print("[INFO] Not sending: insufficient satellites (");
      Serial.print(sats);
      Serial.println(").");
      canSend = false;
    }


    String timestamp = getBangladeshTimestamp();
    if (timestamp.length() == 0) {
      Serial.println("[WARN] No timestamp available; skipping send.");
      canSend = false;
    }

    if (canSend) {
      double lat = gps.location.lat();
      double lon = gps.location.lng();
      double alt = gps.altitude.isValid() ? gps.altitude.meters() : 0.0;


      String payload = "{";
      payload += "\"device_id\":\"" + String(deviceID) + "\",";
      payload += "\"timestamp\":[\"" + timestamp + "\"],"; // Array with one timestamp
      payload += "\"lat\":[" + String(lat, 6) + "],";     // Array with one latitude
      payload += "\"long\":[" + String(lon, 6) + "]";     // Array with one longitude


      if (gps.altitude.isValid()) {
        payload += ",\"altitude\":[" + String(alt, 2) + "]";
      }

      payload += "}";

      Serial.println();
      Serial.println("[INFO] Prepared payload:");
      Serial.println(payload);


      ensureWiFiConnected();
      if (WiFi.status() != WL_CONNECTED) {
        Serial.println("[ERROR] WiFi not connected. Skipping send.");
      } else {

        HTTPClient http;
        http.begin(serverURL);
        http.addHeader("Content-Type", "application/json");
        http.addHeader("Authorization", apiKey);

        Serial.println("[INFO] Sending POST request...");
        int httpCode = http.POST(payload);

        if (httpCode > 0) {
          Serial.print("[SERVER] Response code: ");
          Serial.println(httpCode);
          String resp = http.getString();
          Serial.print("[SERVER] Body: ");
          Serial.println(resp);
          if (httpCode >= 200 && httpCode < 300) {
            Serial.println("[OK] Data accepted by server.");
          } else {
            Serial.println("[WARN] Server returned non-2xx code.");
          }
        } else {
          Serial.print("[ERROR] POST failed, err=");
          Serial.println(httpCode);
          String error = http.errorToString(httpCode);
          Serial.print("[ERROR] Error description: ");
          Serial.println(error);
        }
        http.end();
      }
    } 

  } 


  delay(10);
}