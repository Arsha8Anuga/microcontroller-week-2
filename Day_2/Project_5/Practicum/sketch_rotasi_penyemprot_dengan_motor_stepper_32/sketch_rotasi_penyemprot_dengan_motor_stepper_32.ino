#include <WiFi.h>
#include <WebServer.h>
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

String argId[] = {"cw", "ccw"};

const char* ssid = "Galaxy A03s6176";
const char* password = "rvab8148";

const char *thingSpeakApiKey = "0KEUUW7VVDLQUMMA";
const char *thingSpeakField1 = "field1";
const char *thingSpeakField2 = "field2";

WebServer server(80);

void setup() {
  Serial.begin(115200);

  pinMode(Pin1, OUTPUT);
  pinMode(Pin2, OUTPUT);
  pinMode(Pin3, OUTPUT);
  pinMode(Pin4, OUTPUT);

  WiFi.begin(ssid, password);
  Serial.print("Connecting to WiFi");
  while (WiFi.status() != WL_CONNECTED) {
    delay(1000);
    Serial.print(".");
  }
  Serial.println("\nConnected to WiFi!");
  Serial.print("IP Address: ");
  Serial.println(WiFi.localIP());

  server.on("/", HTTP_GET, handleRoot);
  server.on("/motor", HTTP_GET, motorControl);
  server.begin();
  Serial.println("Web server started");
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

void handleRoot() {
  String HTML = R"rawliteral(
<!DOCTYPE html>
<html>
<head>
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>ESP32 Stepper Motor Control</title>
<style>
body { font-family: Arial; display:flex; justify-content:center; align-items:center; height:100vh; flex-direction:column; background:#f2f2f2;}
.container{text-align:center;}
.btn{margin:5px; display:inline-block;}
.angleButton{font-size:20px;border:none;border-radius:10px;padding:15px 25px;text-decoration:none;cursor:pointer;color:white;transition:0.3s;}
.cw-btn{background:#4CAF50;}
.ccw-btn{background:#2196F3;}
.stop-btn{background:#f44336;}
.angleButton:hover{opacity:0.8;}
h1{background:#90ee90;padding:10px;width:100%;text-align:center;}
h2{background:#ffff00;padding:10px;}
</style>
</head>
<body>
<h1>ESP32 Stepper Motor Control</h1>
<div class="container">
)rawliteral";

  if (dirStatus == 1) HTML += "<h2>Motor Running in CW</h2>";
  else if (dirStatus == -1) HTML += "<h2>Motor Running in CCW</h2>";
  else HTML += "<h2>Motor OFF</h2>";

  HTML += R"rawliteral(
<div class="btn"><a class="angleButton cw-btn" href="/motor?cw=on">CW</a></div>
<div class="btn"><a class="angleButton ccw-btn" href="/motor?ccw=on">CCW</a></div>
<div class="btn"><a class="angleButton stop-btn" href="/motor?stop=on">Stop</a></div>
</div>
</body>
</html>
)rawliteral";

  server.send(200, "text/html", HTML);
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
  if (httpCode > 0) Serial.println("Data sent to ThingSpeak successfully");
  else Serial.println("Error sending data to ThingSpeak");
  http.end();
}
