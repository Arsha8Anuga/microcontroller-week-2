#include <WiFi.h>
#include <HTTPClient.h>
#include <ThingSpeak.h>

const char* ssid = "Wokwi-GUEST";
const char* password = "";

const char* apiUrl = "http://olive-icons-see.loca.lt/command";  // URL FastAPI
const char* thingspeakApiKey = "CIQYK7STTAGII8JJ";
const long thingspeakChannel = 3112966;

WiFiClient client;

const int motorPin1 = 18;
const int motorPin2 = 19;
bool tiraiTerbuka = false;

void updateThingSpeak(int status){
  ThingSpeak.setField(1, status);
  ThingSpeak.writeFields(thingspeakChannel, thingspeakApiKey);
}

void setup() {
  pinMode(motorPin1, OUTPUT);
  pinMode(motorPin2, OUTPUT);
  digitalWrite(motorPin1, LOW);
  digitalWrite(motorPin2, LOW);

  Serial.begin(115200);
  WiFi.begin(ssid, password);
  Serial.print("Menghubungkan ke WiFi");
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\nTerhubung!");
  Serial.print("IP: "); Serial.println(WiFi.localIP());
  ThingSpeak.begin(client);
}

void loop() {
  if (WiFi.status() == WL_CONNECTED) {
    HTTPClient http;
    http.begin(apiUrl);
    int httpCode = http.GET();
    if (httpCode == 200) {
      String payload = http.getString();
      Serial.println("Data dari FastAPI: " + payload);

      bool buka = payload.indexOf("\"terbuka\":true") >= 0;
      if (buka && !tiraiTerbuka) {
        Serial.println("Membuka tirai...");
        digitalWrite(motorPin1, LOW);
        digitalWrite(motorPin2, HIGH);
        delay(5000);
        digitalWrite(motorPin1, LOW);
        digitalWrite(motorPin2, LOW);
        tiraiTerbuka = true;
        updateThingSpeak(1);
      } else if (!buka && tiraiTerbuka) {
        Serial.println("Menutup tirai...");
        digitalWrite(motorPin1, HIGH);
        digitalWrite(motorPin2, LOW);
        delay(5000);
        digitalWrite(motorPin1, LOW);
        digitalWrite(motorPin2, LOW);
        tiraiTerbuka = false;
        updateThingSpeak(0);
      }
    } else {
      Serial.println("Gagal mengambil data FastAPI.");
    }
    http.end();
  }
  delay(5000); // cek tiap 5 detik
}
