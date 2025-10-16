#include <ESP8266WiFi.h>
#include <ESP8266WebServer.h>
#include <Servo.h>
#include <ThingSpeak.h>

const char* ssid = "Galaxy A03s6176";
const char* password = "rvab8148";

unsigned long channelID = 3115944;
const char* writeAPIKey = "F18VAJ5WWBSVVDW8";

Servo myservo;
int servoOpenPos = 90;
int servoClosedPos = 0;
bool isLocked = true;
bool isUnlocking = false;
unsigned long unlockStartTime = 0;
int delayDuration = 5;  // detik

const int passwordLength = 6;
char correctPassword[passwordLength + 1] = "123456";
char enteredPassword[passwordLength + 1];

ESP8266WebServer server(80);
WiFiClient client;

const char* html = R"rawliteral(
<!DOCTYPE html>
<html>
<head>
<meta name="viewport" content="width=device-width, initial-scale=1.0">
<title>Kontrol Pintu</title>
<style>
body {
  font-family: Arial, sans-serif;
  background: linear-gradient(to bottom, #2E3192, #1BFFFF);
  display: flex;
  justify-content: center;
  align-items: center;
  height: 100vh;
  margin: 0;
}
.container {
  background-color: rgba(255,255,255,0.95);
  padding: 30px;
  border-radius: 12px;
  box-shadow: 0 0 15px rgba(0,0,0,0.2);
  text-align: center;
  max-width: 400px;
  width: 90%;
}
h1 { margin-bottom: 20px; color: #333; }
.status { font-size: 20px; margin-bottom: 15px; }
#error { color: red; margin-bottom: 15px; min-height: 20px; }
.password-input {
  font-size: 22px; padding: 8px; width: 80px;
  text-align: center; border: 1px solid #ccc;
  border-radius: 5px; margin-bottom: 15px;
}
.button-wrapper {
  display: grid;
  grid-template-columns: repeat(3, 1fr);
  gap: 10px;
  justify-items: center;
}
.button {
  padding: 15px 0; font-size: 20px;
  border: none; border-radius: 8px; cursor: pointer;
  width: 100%; color: white; transition: transform 0.1s ease-in-out;
}
.button:hover { transform: scale(1.05); }
.button-number { background-color: #3498db; }
.button-clear { background-color: #e74c3c; }
.button-enter { background-color: #2ecc71; }
</style>
<script>
function appendDigit(digit) {
  var field=document.getElementById('passwordField');
  if(field.value.length<6) field.value+=digit;
}
function clearPassword() { document.getElementById('passwordField').value=''; }
function toggleDoor() {
  var pw=document.getElementById('passwordField').value;
  if(pw.length===6){
    var xhr=new XMLHttpRequest();
    xhr.open('GET','/toggle?password='+pw,true);
    xhr.onreadystatechange=function(){
      if(xhr.readyState===4){
        var statusEl=document.getElementById('status');
        var errorEl=document.getElementById('error');
        if(xhr.status===200){
          statusEl.textContent='Status Pintu: '+xhr.responseText;
          errorEl.textContent='';
          clearPassword();
        } else if(xhr.status===401){
          errorEl.textContent='Password Salah';
        } else {
          errorEl.textContent='Terjadi kesalahan server';
        }
      }
    };
    xhr.send();
  } else {
    document.getElementById('error').textContent='Panjang password tidak valid';
  }
}
</script>
</head>
<body>
<div class="container">
<h1>Kontrol Pintu</h1>
<div class="status" id="status">Status Pintu: Terkunci</div>
<div id="error"></div>
<input type="password" id="passwordField" maxlength="6" readonly class="password-input">
<div class="button-wrapper">
<button type="button" class="button button-number" onclick="appendDigit(1)">1</button>
<button type="button" class="button button-number" onclick="appendDigit(2)">2</button>
<button type="button" class="button button-number" onclick="appendDigit(3)">3</button>
<button type="button" class="button button-number" onclick="appendDigit(4)">4</button>
<button type="button" class="button button-number" onclick="appendDigit(5)">5</button>
<button type="button" class="button button-number" onclick="appendDigit(6)">6</button>
<button type="button" class="button button-number" onclick="appendDigit(7)">7</button>
<button type="button" class="button button-number" onclick="appendDigit(8)">8</button>
<button type="button" class="button button-number" onclick="appendDigit(9)">9</button>
<button type="button" class="button button-clear" onclick="clearPassword()">C</button>
<button type="button" class="button button-number" onclick="appendDigit(0)">0</button>
<button type="button" class="button button-enter" onclick="toggleDoor()">E</button>
</div>
</div>
</body>
</html>
)rawliteral";

// === Fungsi untuk update ThingSpeak ===
void updateThingSpeak() {
  ThingSpeak.setField(1, isLocked ? 0 : 1);  // 0 = terkunci, 1 = terbuka
  ThingSpeak.setField(2, isUnlocking ? 2 : (isLocked ? 0 : 1));  // 2 = proses membuka
  ThingSpeak.setField(3, delayDuration);
  int result = ThingSpeak.writeFields(channelID, writeAPIKey);
  if(result != 200) {
    Serial.println("ThingSpeak update gagal: " + String(result));
  } else {
    Serial.println("ThingSpeak updated!");
  }
}

void setup() {
  Serial.begin(115200);
  myservo.attach(D1);
  myservo.write(servoClosedPos);

  WiFi.begin(ssid, password);
  Serial.println("Menghubungkan ke WiFi...");
  while(WiFi.status() != WL_CONNECTED){
    delay(1000);
    Serial.print(".");
  }
  Serial.println("\nTerhubung ke WiFi!");
  Serial.println(WiFi.localIP());

  server.on("/", HTTP_GET, handleRoot);
  server.on("/toggle", HTTP_GET, handleToggle);
  server.begin();

  ThingSpeak.begin(client);
  Serial.println("Server siap digunakan!");

  updateThingSpeak();  // update awal
}

void loop() {
  server.handleClient();

  static unsigned long lastTSUpdate = 0;
  unsigned long currentTime = millis();

  if(currentTime - lastTSUpdate >= 15000){
    updateThingSpeak();
    lastTSUpdate = currentTime;
  }

  if(!isLocked && millis() - unlockStartTime >= (delayDuration * 1000)){
    myservo.write(servoClosedPos);
    isLocked = true;
    isUnlocking = false;
    updateThingSpeak();
    Serial.println("Pintu otomatis dikunci kembali.");
  }
}

void handleRoot(){
  server.send(200, "text/html", html);
}

void handleToggle(){
  String reqPW = server.arg("password");
  if(reqPW.length() == passwordLength){
    reqPW.toCharArray(enteredPassword, passwordLength+1);
    if(strcmp(enteredPassword, correctPassword) == 0){
      if(isLocked){
        myservo.write(servoOpenPos);
        isLocked = false;
        isUnlocking = true;
        unlockStartTime = millis();
        updateThingSpeak();
        server.send(200, "text/plain", "Terbuka");
        Serial.println("Pintu dibuka.");
      } else {
        myservo.write(servoClosedPos);
        isLocked = true;
        isUnlocking = false;
        updateThingSpeak();
        server.send(200, "text/plain", "Terkunci");
        Serial.println("Pintu dikunci.");
      }
    } else {
      server.send(401, "text/plain", "Password Salah");
      Serial.println("Percobaan password salah.");
    }
  } else {
    server.send(400, "text/plain", "Panjang password tidak valid");
    Serial.println("Panjang password tidak valid.");
  }
}
