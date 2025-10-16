#include <WiFi.h>
#include <WebServer.h>
#include <ThingSpeak.h>

const char* ssid = "Wokwi-Guest";
const char* password = "";

const char* thingspeakApiKey = "CIQYK7STTAGII8JJ";
const long thingspeakChannel = 3112966;

const int motorPin1 = 16; 
const int motorPin2 = 17; 

WebServer server(80);

bool tiraiTerbuka = false;
WiFiClient client;

const char* html = R"rawliteral(
<!DOCTYPE html>
<html>
<head>
  <meta name="viewport" content="width=device-width, initial-scale=1.0">
  <title>Mengontrol Tirai Jarak Jauh</title>
  <style>
    body { font-family: Arial, sans-serif; background: linear-gradient(to bottom, #2E3192, #1BFFFF); display: flex; justify-content: center; align-items: center; height: 100vh; margin:0; }
    .control-container { background-color: rgba(255,255,255,0.9); border-radius:5px; padding:20px; max-width:400px; text-align:center; }
    .button { font-size:18px; padding:10px; background-color:#2196F3; color:#fff; border:none; border-radius:5px; cursor:pointer; width:100%; margin:10px 0; transition:0.3s; }
    .button:hover { background-color:#1976D2; transform:scale(1.05); }
    h1 { color:#333; margin-bottom:20px; }
  </style>
</head>
<body>
  <div class="control-container">
    <h1>Kendalikan Tirai Jarak Jauh</h1>
    <form action='/tirai' method='POST'>
      <input class="button" type='submit' name='buka' value='Buka Tirai'>
      <input class="button" type='submit' name='tutup' value='Tutup Tirai'>
    </form>
  </div>
</body>
</html>
)rawliteral";

void updateThingSpeak(int status){
  ThingSpeak.begin(client);
  ThingSpeak.setField(1, status);
  ThingSpeak.writeFields(thingspeakChannel, thingspeakApiKey);
}

void setup() {
  pinMode(motorPin1, OUTPUT);
  pinMode(motorPin2, OUTPUT);
  digitalWrite(motorPin1, LOW);
  digitalWrite(motorPin2, LOW);

  Serial.begin(115200);

  WiFi.mode(WIFI_AP);
  WiFi.softAP(ssid, password);
  Serial.println("Access Point siap!");
  Serial.print("IP: "); Serial.println(WiFi.softAPIP());

  ThingSpeak.begin(client);

  server.on("/", HTTP_GET, []() {
    server.send(200, "text/html", html);
  });

  server.on("/tirai", HTTP_POST, []() {
    if(server.hasArg("buka") && !tiraiTerbuka){
      digitalWrite(motorPin1, LOW);
      digitalWrite(motorPin2, HIGH);
      delay(5000);
      digitalWrite(motorPin1, LOW);
      digitalWrite(motorPin2, LOW);
      updateThingSpeak(1);
      tiraiTerbuka = true;
    } else if(server.hasArg("tutup") && tiraiTerbuka){
      digitalWrite(motorPin1, HIGH);
      digitalWrite(motorPin2, LOW);
      delay(5000);
      digitalWrite(motorPin1, LOW);
      digitalWrite(motorPin2, LOW);
      updateThingSpeak(0);
      tiraiTerbuka = false;
    }
    server.send(200, "text/html", html);
  });

  server.begin();
  Serial.println("Server dimulai!");
}

void loop() {
  server.handleClient(); 
}
