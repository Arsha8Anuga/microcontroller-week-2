#include <ESP8266WiFi.h>
#include <ESP8266WebServer.h>
#include <WiFiClient.h>
#include <ESP8266HTTPClient.h>

int Pin1 = D1;
int Pin2 = D2;
int Pin3 = D3;
int Pin4 = D4;

// Pola untuk CW
int poleCW1[] = {0, 0, 0, 1, 1, 1, 0, 0};
int poleCW2[] = {0, 1, 1, 1, 0, 0, 0, 0};
int poleCW3[] = {1, 1, 0, 0, 0, 1, 1, 1};
int poleCW4[] = {0, 0, 1, 1, 1, 0, 0, 1};

// Pola untuk CCW (kebalikannya)
int poleCCW1[] = {1, 1, 0, 0, 0, 0, 0, 1};
int poleCCW2[] = {0, 1, 1, 1, 0, 0, 0, 0};
int poleCCW3[] = {0, 0, 0, 1, 1, 1, 0, 0};
int poleCCW4[] = {0, 0, 0, 0, 0, 1, 1, 1};

int poleStep = 0;
int dirStatus = 0;  // 0 = OFF, 1 = CW, -1 = CCW

const char* ssid = "Galaxy A03s6176";
const char* password = "rvab8148";           
const char *thingspeakApiKey = "F18VAJ5WWBSVVDW8";
const unsigned long thingspeakChannel = 3115944;

const char *thingSpeakField1 = "field1";   // Field arah motor
const char *thingSpeakField2 = "field2";   // Field kecepatan motor

ESP8266WebServer server(80);

void motorControl();
void sendDataToThingSpeak(int status, int speed);
void driveStepper(int c);

void setup() {
  Serial.begin(115200);

  // Konfigurasi pin sebagai output
  pinMode(Pin1, OUTPUT);
  pinMode(Pin2, OUTPUT);
  pinMode(Pin3, OUTPUT);
  pinMode(Pin4, OUTPUT);

  // Koneksi ke Wi-Fi
  WiFi.begin(ssid, password);
  Serial.println("Menghubungkan ke WiFi...");
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }

  Serial.println("\nTerhubung ke WiFi!");
  Serial.print("Alamat IP Lokal: ");
  Serial.println(WiFi.localIP());

  server.on("/", HTTP_GET, []() {
    String HTML = R"rawliteral(
      <!DOCTYPE html>
      <html>
      <head>
      <title>Kontrol Motor Stepper ESP8266</title>
      <meta name="viewport" content="width=device-width, initial-scale=1">
      <style>
        body {
          font-family: Arial, sans-serif;
          background: linear-gradient(to right, #2E3192, #1BFFFF);
          text-align: center;
          margin: 0;
          padding: 0;
        }
        h1 {
          background-color: #fff;
          padding: 20px;
          border-radius: 10px;
          margin-top: 30px;
        }
        .btn {
          display: inline-block;
          font-size: 20px;
          padding: 15px 25px;
          margin: 10px;
          color: white;
          border: none;
          border-radius: 8px;
          cursor: pointer;
          transition: transform 0.2s;
        }
        .btn:hover {
          transform: scale(1.1);
        }
        .cw { background-color: #4CAF50; }
        .ccw { background-color: #2196F3; }
        .stop { background-color: #f44336; }
      </style>
      </head>
      <body>
        <h1>Kendali Motor Stepper ESP8266</h1>
        <a href="/motor?cw=on"><button class="btn cw">Putar CW</button></a>
        <a href="/motor?ccw=on"><button class="btn ccw">Putar CCW</button></a>
        <a href="/motor?stop=on"><button class="btn stop">STOP</button></a>
      </body>
      </html>
    )rawliteral";

    server.send(200, "text/html", HTML);
  });

  // Route untuk kontrol motor
  server.on("/motor", HTTP_GET, motorControl);

  // Jalankan server
  server.begin();
  Serial.println("Web server berjalan...");
}

void loop() {
  server.handleClient();

  // Logika pergerakan stepper
  if (dirStatus == 1) {
    poleStep--;
    driveStepper(poleStep);
  } else if (dirStatus == -1) {
    poleStep--;
    driveStepper(poleStep);
  }

  // Batas step
  if (poleStep > 7) poleStep = 0;
  if (poleStep < 0) poleStep = 7;

  delay(2);
}

void motorControl() {
  if (server.hasArg("cw")) {
    dirStatus = -1; // Clockwise
    sendDataToThingSpeak(dirStatus, 250);
    Serial.println("Motor berputar searah jarum jam (CW)");
  }
  else if (server.hasArg("ccw")) {
    dirStatus = 1; // Counter-clockwise
    sendDataToThingSpeak(dirStatus, 250);
    Serial.println("Motor berputar berlawanan arah jarum jam (CCW)");
  }
  else if (server.hasArg("stop")) {
    dirStatus = 0; // Stop
    sendDataToThingSpeak(dirStatus, 0);
    Serial.println("Motor berhenti");
  }

  server.sendHeader("Location", "/", true);
  server.send(303);
}

void driveStepper(int c) {
  if (dirStatus == -1) { // CW
    digitalWrite(Pin1, poleCW1[c]);
    digitalWrite(Pin2, poleCW2[c]);
    digitalWrite(Pin3, poleCW3[c]);
    digitalWrite(Pin4, poleCW4[c]);
  } else if (dirStatus == 1) { // CCW
    digitalWrite(Pin1, poleCCW1[c]);
    digitalWrite(Pin2, poleCCW2[c]);
    digitalWrite(Pin3, poleCCW3[c]);
    digitalWrite(Pin4, poleCCW4[c]);
  } else { // STOP
    digitalWrite(Pin1, LOW);
    digitalWrite(Pin2, LOW);
    digitalWrite(Pin3, LOW);
    digitalWrite(Pin4, LOW);
  }
}

void sendDataToThingSpeak(int status, int speed) {
  HTTPClient http;
  WiFiClient client;

  String url = "http://api.thingspeak.com/update?api_key=";
  url += thingspeakApiKey;
  url += "&";
  url += thingSpeakField1;
  url += "=" + String(status);
  url += "&";
  url += thingSpeakField2;
  url += "=" + String(speed);

  http.begin(client, url);
  int httpCode = http.GET();

  if (httpCode == HTTP_CODE_OK) {
    Serial.println("Data berhasil dikirim ke ThingSpeak.");
  } else {
    Serial.println("Gagal mengirim data ke ThingSpeak.");
  }

  http.end();
}