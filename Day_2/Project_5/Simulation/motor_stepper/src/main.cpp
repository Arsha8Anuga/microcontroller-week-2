#include <WiFi.h>
#include <HTTPClient.h>

int Pin1 = 16;
int Pin2 = 17;
int Pin3 = 18;
int Pin4 = 19;

int pole1[] = {0, 0, 0, 0, 0, 1, 1, 1};
int pole2[] = {0, 0, 0, 1, 1, 1, 0, 0};
int pole3[] = {0, 1, 1, 1, 0, 0, 0, 0};
int pole4[] = {1, 1, 0, 0, 0, 0, 0, 1};

int poleStep = 0;
int dirStatus = 0;

const char* ssid = "Wokwi-GUEST";
const char* password = "";

const char* serverURL = "http://olive-icons-see.loca.lt/command";


const char *thingSpeakApiKey = "0KEUUW7VVDLQUMMA";
const char *thingSpeakField1 = "field1";
const char *thingSpeakField2 = "field2";

void driveStepper(int c) {
  digitalWrite(Pin1, pole1[c]);
  digitalWrite(Pin2, pole2[c]);
  digitalWrite(Pin3, pole3[c]);
  digitalWrite(Pin4, pole4[c]);
}

void sendDataToThingSpeak(int status, int speed) {
  HTTPClient http;
  String url = "http://api.thingspeak.com/update?api_key=";
  url += thingSpeakApiKey;
  url += "&";
  url += thingSpeakField1;
  url += "=";
  url += String(status);
  url += "&";
  url += thingSpeakField2;
  url += "=";
  url += String(speed);

  http.begin(url);
  int httpCode = http.GET();
  if (httpCode > 0) Serial.println("Data terkirim ke ThingSpeak");
  else Serial.println("Gagal kirim ke ThingSpeak");
  http.end();
}
void setup() {
  Serial.begin(115200);

  pinMode(Pin1, OUTPUT);
  pinMode(Pin2, OUTPUT);
  pinMode(Pin3, OUTPUT);
  pinMode(Pin4, OUTPUT);

  WiFi.begin(ssid, password);
  Serial.print("Connecting WiFi");
  while (WiFi.status() != WL_CONNECTED) {
    delay(1000);
    Serial.print(".");
  }
  Serial.println("\nConnected to WiFi!");
  Serial.print("IP Address: ");
  Serial.println(WiFi.localIP());
}

void loop() {

  if (WiFi.status() == WL_CONNECTED) {
    HTTPClient http;
    http.begin(serverURL);
    int httpCode = http.GET();

    if (httpCode == 200) {
      String payload = http.getString();
      Serial.println("Perintah: " + payload);

      if (payload.indexOf("cw") != -1) dirStatus = 1;
      else if (payload.indexOf("ccw") != -1) dirStatus = -1;
      else dirStatus = 0;

    } else {
      Serial.print("Gagal GET perintah. Kode: ");
      Serial.println(httpCode);
    }
    http.end();
  }

  if (dirStatus == 1) {
    poleStep++;
    driveStepper(poleStep);
  } else if (dirStatus == -1) {
    poleStep--;
    driveStepper(poleStep);
  }

  if (poleStep > 7) poleStep = 0;
  if (poleStep < 0) poleStep = 7;

  sendDataToThingSpeak(dirStatus, (dirStatus == 0 ? 0 : 250));

  delay(100);
}

