#include <ESP8266WiFi.h>
#include <ESP8266WebServer.h>
#include <WiFiClient.h>
#include <ESP8266HTTPClient.h>
#include <ThingSpeak.h>

int Pin1 = D1;
int Pin2 = D2;
int Pin3 = D5;
int Pin4 = D6;

int pole1[] = {0, 0, 0, 0, 0, 1, 1, 1, 0};
int pole2[] = {0, 0, 0, 1, 1, 1, 0, 0, 0};
int pole3[] = {0, 1, 1, 1, 0, 0, 0, 0, 0};
int pole4[] = {1, 1, 0, 0, 0, 0, 0, 1, 0};

int poleStep = 0;
int dirStatus = 0;

String buttonTitle1[] = {"CW", "CCW"};
String buttonTitle2[] = {"CW", "CCW"};
String argId[] = {"cw", "ccw"};


const char* ssid = "Galaxy A03s6176";
const char* password = "rvab8148";

const char *thingSpeakApiKey = "0KEUUW7VVDLQUMMA";
const char *thingSpeakField1 = "field1";
const char *thingSpeakField2 = "field2";

ESP8266WebServer server(80);

void motorControl();
void sendDataToThingSpeak(int status, int speed);
void driveStepper(int c);

void setup() {
    Serial.begin(115200);

    pinMode(Pin1, OUTPUT);
    pinMode(Pin2, OUTPUT);
    pinMode(Pin3, OUTPUT);
    pinMode(Pin4, OUTPUT);

    WiFi.mode(WIFI_AP);
    WiFi.softAP(ssid, password);

    WiFi.begin(ssid, password);
    Serial.println("Connecting to WiFi...");
    while (WiFi.status() != WL_CONNECTED) {
        delay(1000);
        Serial.println("Connecting...");
    }

    Serial.println("Connected to WiFi");
    Serial.print("IP Address: ");
    Serial.println(WiFi.localIP());

    server.on("/", HTTP_GET, []() {
        String HTML = R"rawliteral(
<!DOCTYPE html>
<html>
<head>
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>ESP8266 Stepper Motor Control</title>
<style>
html, body {
  width: 100%;
  height: 100%;
  margin: 0;
  display: flex;
  justify-content: center;
  align-items: center;
  flex-direction: column;
  background: #f2f2f2;
  font-family: Arial, sans-serif;
}
.container { text-align: center; }
.btn { margin: 5px; display: inline-block; }
.angleButton {
  font-size: 20px;
  border: none;
  border-radius: 10px;
  padding: 15px 25px;
  text-decoration: none;
  cursor: pointer;
  color: white;
  display: inline-block;
  transition: background-color 0.3s;
}
.cw-btn { background-color: #4CAF50; }
.ccw-btn { background-color: #2196F3; }
.stop-btn { background-color: #f44336; }
.angleButton:hover { opacity: 0.8; }
h1 { background-color: #90ee90; padding: 10px; width: 100%; text-align: center; }
h2 { background-color: #ffff00; padding: 10px; }
</style>
</head>
<body>
<h1>ESP8266 Stepper Motor Control</h1>
<div class="container">
)rawliteral";

        if (dirStatus == 1)
            HTML += "<h2>Motor Running in CW</h2>";
        else if (dirStatus == -1)
            HTML += "<h2>Motor Running in CCW</h2>";
        else
            HTML += "<h2>Motor OFF</h2>";

        HTML += R"rawliteral(
<div class="btn"><a class="angleButton cw-btn" href="/motor?cw=on">CW</a></div>
<div class="btn"><a class="angleButton ccw-btn" href="/motor?ccw=on">CCW</a></div>
<div class="btn"><a class="angleButton stop-btn" href="/motor?stop=on">Stop</a></div>
</div>
</body>
</html>
)rawliteral";

        server.send(200, "text/html", HTML);
    });

    server.on("/motor", HTTP_GET, motorControl);
    server.begin();
    Serial.println("Server started");
}

void loop() {
    server.handleClient();

    if (dirStatus == 1) {
        poleStep++;
        driveStepper(poleStep);
    } else if (dirStatus == -1) {
        poleStep--;
        driveStepper(poleStep);
    }

    if (poleStep > 7) poleStep = 0;
    if (poleStep < 0) poleStep = 7;

    delay(1);
}

void motorControl() {
    if (server.arg(argId[0]) == "on") {
        dirStatus = 1; 
        sendDataToThingSpeak(dirStatus, 250);
    } else if (server.arg(argId[1]) == "on") {
        dirStatus = -1; 
        sendDataToThingSpeak(dirStatus, 250);
    } else if (server.arg("stop") == "on") {
        dirStatus = 0; 
        sendDataToThingSpeak(dirStatus, 0);
    }

    server.sendHeader("Location", "/", true);
    server.send(303);
}

void driveStepper(int c) {
    digitalWrite(Pin1, pole1[c]);
    digitalWrite(Pin2, pole2[c]);
    digitalWrite(Pin3, pole3[c]);
    digitalWrite(Pin4, pole4[c]);
}

void sendDataToThingSpeak(int status, int speed) {
    HTTPClient http;
    WiFiClient client;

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

    http.begin(client, url);
    int httpCode = http.GET();

    if (httpCode > 0) {
        Serial.println("Data sent to ThingSpeak successfully");
    } else {
        Serial.println("Error sending data to ThingSpeak");
    }

    http.end();
}
