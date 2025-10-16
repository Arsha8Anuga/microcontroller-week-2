#include <WiFi.h>
#include <HTTPClient.h>
#include <ThingSpeak.h>

const char* ssid = "Wokwi-GUEST";
const char* password = "";

// URL LocalTunnel HTTP
const char* fastapi_url = "http://lemon-states-write.loca.lt/status/";

const int ledPin1 = 19;  
const int ledPin2 = 18;   
const int ledPin3 = 16;  
const int ledPin4 = 17;  

const char* thingspeakApiKey = "TY7ELP557TCHFCSK";
const long thingspeakChannel = 3112269;

WiFiClient client;
HTTPClient http;

void setup() {
  pinMode(ledPin1, OUTPUT);
  pinMode(ledPin2, OUTPUT);
  pinMode(ledPin3, OUTPUT);
  pinMode(ledPin4, OUTPUT);

  digitalWrite(ledPin1, LOW);
  digitalWrite(ledPin2, LOW);
  digitalWrite(ledPin3, LOW);
  digitalWrite(ledPin4, LOW);

  Serial.begin(115200);
  Serial.println("Connecting to WiFi...");
  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }

  Serial.println("\nConnected to WiFi!");
  ThingSpeak.begin(client);
}

void loop() {
  if (WiFi.status() == WL_CONNECTED) {
    http.begin(fastapi_url);
    http.setFollowRedirects(HTTPC_STRICT_FOLLOW_REDIRECTS);

    int httpCode = http.GET();

    if (httpCode == HTTP_CODE_OK) {
      String payload = http.getString();
      Serial.println("Received from FastAPI: " + payload);

      int lamp[4] = {0,0,0,0};
      for (int i = 0; i < 4; i++) {
        String key = "\"lamp" + String(i + 1) + "\":";
        int start = payload.indexOf(key);
        if (start != -1) {
          start += key.length();
          lamp[i] = payload.substring(start,start+1).toInt();
        }
      }

      // Update LED fisik sesuai status
      digitalWrite(ledPin1, lamp[0]);
      digitalWrite(ledPin2, lamp[1]);
      digitalWrite(ledPin3, lamp[2]);
      digitalWrite(ledPin4, lamp[3]);

      // Kirim ke ThingSpeak
      for (int i = 0; i < 4; i++) ThingSpeak.setField(i+1,lamp[i]);
      int response = ThingSpeak.writeFields(thingspeakChannel, thingspeakApiKey);
      Serial.print("ThingSpeak update: ");
      Serial.println(response == 200 ? "Success" : "Failed");

    } else {
      Serial.print("FastAPI unreachable, code: ");
      Serial.println(httpCode);
    }

    http.end();
  } else {
    Serial.println("WiFi disconnected, reconnecting...");
    WiFi.reconnect();
  }

  delay(15000); // update tiap 15 detik
}
