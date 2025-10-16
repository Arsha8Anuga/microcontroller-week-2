#include <WiFi.h>
#include <HTTPClient.h>
#include <ThingSpeak.h>

const char* ssid = "Wokwi-GUEST";
const char* password = "";

const char* apiUrl = "http://olive-icons-see.loca.lt/command";  // URL FastAPI
const char* thingspeakApiKey = "DQZX0CP696O6PK47";
const long thingspeakChannel = 3112583;

WiFiClient client;

const int buzzerPin = 16; 
const int C  = 261;
const int D  = 294;
const int E  = 329;
const int F  = 349;
const int G  = 392;
const int A  = 440;
const int B  = 493;
const int C2 = 523;

void playNote(int frequency) {
  tone(buzzerPin, frequency, 500);
  delay(600);
  noTone(buzzerPin);
}

void playNoteByName(String note) {
  if (note == "C") playNote(C);
  else if (note == "D") playNote(D);
  else if (note == "E") playNote(E);
  else if (note == "F") playNote(F);
  else if (note == "G") playNote(G);
  else if (note == "A") playNote(A);
  else if (note == "B") playNote(B);
  else if (note == "C2") playNote(C2);
}

void updateThingSpeak(int field, int status) {
  ThingSpeak.setField(field, status);
  ThingSpeak.writeFields(thingspeakChannel, thingspeakApiKey);
}

void setup() {
  pinMode(buzzerPin, OUTPUT);
  digitalWrite(buzzerPin, LOW);

  Serial.begin(115200);
  Serial.println("Menghubungkan ke WiFi...");
  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\nTerhubung ke WiFi!");
  Serial.print("IP: ");
  Serial.println(WiFi.localIP());

  ThingSpeak.begin(client);
}

void loop() {
  if (WiFi.status() == WL_CONNECTED) {
    HTTPClient http;
    http.begin(apiUrl);
    http.setFollowRedirects(HTTPC_STRICT_FOLLOW_REDIRECTS);
    int httpCode = http.GET();

    if (httpCode == HTTP_CODE_OK) {
      String payload = http.getString();
      Serial.println("Data dari FastAPI: " + payload);

      // Ambil nilai play dari payload
      int start = payload.indexOf("\"play\":");
      bool playStatus = false;

      if (start != -1) {
        start += 7; // panjang dari "play":
        while (start < payload.length() && (payload[start] == ' ' || payload[start] == '\t')) start++;
        if (payload.substring(start, start + 4) == "true") {
          playStatus = true;
        }
      }

      if (playStatus) {
        Serial.println("Perintah PLAY diterima, memutar musik...");
        updateThingSpeak(1, 1);

        String notes[] = {
          "C","E","C",
          "E","F","G",
          "G","B","C2",
          "B","C2","B",
          "G"
        };
        for (String n : notes) playNoteByName(n);
      } else {
        Serial.println("Perintah PLAY = false, diam.");
      }
    } else {
      Serial.print("Gagal mengambil data FastAPI, kode: ");
      Serial.println(httpCode);
    }

    http.end();
  } else {
    Serial.println("WiFi terputus, mencoba reconnect...");
    WiFi.reconnect();
  }

  delay(5000); // cek perintah setiap 5 detik
}
