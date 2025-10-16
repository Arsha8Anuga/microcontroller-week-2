#include <WiFi.h>
#include <HTTPClient.h>
#include <ESP32Servo.h>
#include <ThingSpeak.h>


const char* ssid = "Wokwi-GUEST";
const char* password = "";
const char* serverURL = "http://olive-icons-see.loca.lt/status";  // Ganti URL API FastAPI 


int servoPin = 19;
ESP32PWM pwm;
int freq = 50;
const int resolution = 16;
float dutyClosed = 0.025;    // posisi 0° (tertutup)
float dutyOpen = 0.125;      // posisi 90° (terbuka)

bool isLocked = true;
bool isUnlocking = false;
int autoLockDelay = 5; 


WiFiClient client;
unsigned long channelID = 3114887;
const char* writeAPIKey = "WUPMK8WFYC3I40T0";

void setup() {
  Serial.begin(115200);

  WiFi.begin(ssid, password);
  Serial.print("Menghubungkan WiFi");
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\nWiFi tersambung");
  Serial.print("IP ESP32: ");
  Serial.println(WiFi.localIP());

  ESP32PWM::allocateTimer(0);
  ESP32PWM::allocateTimer(1);
  ESP32PWM::allocateTimer(2);
  ESP32PWM::allocateTimer(3);
  pwm.attachPin(servoPin, freq, resolution);
  pwm.writeScaled(dutyClosed);

  ThingSpeak.begin(client);
}

void loop() {
  if (WiFi.status() == WL_CONNECTED) {
    HTTPClient http;
    http.begin(serverURL);
    int httpCode = http.GET();

    if (httpCode == 200) {
      String payload = http.getString();
      Serial.println("Data dari server: " + payload);

      bool buka = payload.indexOf("\"terbuka\":true") != -1;

      if (buka && isLocked) {
        Serial.println("➡ Membuka tirai...");
        isUnlocking = true;
        ThingSpeak.writeField(channelID, 2, 2, writeAPIKey); 

        pwm.writeScaled(dutyOpen);
        delay(500); 
        isLocked = false;
        isUnlocking = false;

        ThingSpeak.writeField(channelID, 1, 1, writeAPIKey); // 1 = terbuka
        ThingSpeak.writeField(channelID, 2, 1, writeAPIKey); // 1 = terbuka status
        ThingSpeak.writeField(channelID, 3, autoLockDelay, writeAPIKey);

        Serial.println("⏳ Menunggu auto lock...");
        delay(autoLockDelay * 1000);
        Serial.println("⬅ Menutup tirai otomatis...");
        pwm.writeScaled(dutyClosed);
        delay(500);
        isLocked = true;
        ThingSpeak.writeField(channelID, 1, 0, writeAPIKey); 
        ThingSpeak.writeField(channelID, 2, 0, writeAPIKey); 
      }

      else if (!buka && !isLocked) {
        Serial.println("⬅ Menutup tirai...");
        pwm.writeScaled(dutyClosed);
        delay(500);
        isLocked = true;
        ThingSpeak.writeField(channelID, 1, 0, writeAPIKey);
        ThingSpeak.writeField(channelID, 2, 0, writeAPIKey);
      }

    } else {
      Serial.print("Gagal GET status. HTTP code: ");
      Serial.println(httpCode);
    }

    http.end();
  } else {
    Serial.println("WiFi terputus!");
  }

  delay(2000); // cek status server tiap 2 detik
}
