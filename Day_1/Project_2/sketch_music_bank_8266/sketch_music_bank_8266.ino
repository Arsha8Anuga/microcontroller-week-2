#include <ESP8266WiFi.h>
#include <ESP8266WebServer.h>
#include <ThingSpeak.h>

const char* ssid = "Galaxy A03s6176";
const char* password = "rvab8148";

const int buzzerPin = D1;

const char* thingspeakApiKey = "DQZX0CP696O6PK47";
const long thingspeakChannel = 3112583;
WiFiClient client;

ESP8266WebServer server(80);

const int C  = 261;
const int D  = 294;
const int E  = 329;
const int F  = 349;
const int G  = 392;
const int A  = 440;
const int B  = 493;
const int C2 = 523;

String passcode = "";

const char* html = R"rawliteral(
<!DOCTYPE html>
<html>
<head>
<meta name="viewport" content="width=device-width, initial-scale=1.0">
<title>Musik Keypad</title>
<style>
body { background: linear-gradient(to bottom, pink, white); display: flex; justify-content: center; align-items: center; height: 100vh; margin:0; }
form { text-align:center; font-size:24px; }
button { width:50px; height:50px; font-size:24px; margin:5px; border-radius:10px; cursor:pointer; }
.red-button { background:red; color:white; }
.green-button { background:green; color:white; }
</style>
</head>
<body>
<form action='/play' method='POST'>
<label for='passcode'>Masukkan Kode Musikmu:</label>
<input type='password' id='passcode' name='passcode' maxlength='4' minlength='4' required><br>
<div>
<button type='button' onclick='addToPasscode("1")'>1</button>
<button type='button' onclick='addToPasscode("2")'>2</button>
<button type='button' onclick='addToPasscode("3")'>3</button>
</div>
<div>
<button type='button' onclick='addToPasscode("4")'>4</button>
<button type='button' onclick='addToPasscode("5")'>5</button>
<button type='button' onclick='addToPasscode("6")'>6</button>
</div>
<div>
<button type='button' onclick='addToPasscode("7")'>7</button>
<button type='button' onclick='addToPasscode("8")'>8</button>
<button type='button' onclick='addToPasscode("9")'>9</button>
</div>
<div>
<button type='button' onclick='deleteLastChar()' class='red-button'>Delete</button>
<button type='submit' class='green-button'>Oke</button>
</div>
</form>
<script>
let passcode = "";
function addToPasscode(value){
  if(passcode.length < 4){
    passcode += value;
    document.getElementById('passcode').value = passcode;
  }
}
function deleteLastChar(){
  passcode = passcode.slice(0,-1);
  document.getElementById('passcode').value = passcode;
}
</script>
</body>
</html>
)rawliteral";

void playNote(int frequency) {
  tone(buzzerPin, frequency, 500); 
  delay(600);                        
  noTone(buzzerPin);                 
}

void playNoteByName(String note) {
  if(note == "C")  playNote(C);
  else if(note == "D")  playNote(D);
  else if(note == "E")  playNote(E);
  else if(note == "F")  playNote(F);
  else if(note == "G")  playNote(G);
  else if(note == "A")  playNote(A);
  else if(note == "B")  playNote(B);
  else if(note == "C2") playNote(C2);
}

void updateThingSpeak(int field, int status){
  ThingSpeak.setField(field, status);
  ThingSpeak.writeFields(thingspeakChannel, thingspeakApiKey);
}

void setup() {
  pinMode(buzzerPin, OUTPUT);
  digitalWrite(buzzerPin, LOW);

  Serial.begin(115200);


  WiFi.mode(WIFI_AP_STA);
  WiFi.softAP(ssid, password);
  WiFi.begin(ssid, password);
  while(WiFi.status() != WL_CONNECTED){
    delay(1000);
    Serial.println("Connecting to WiFi...");
  }

  Serial.println("Connecter to WiFi");
  Serial.println("Alamat IP Lokal: ");
  Serial.println(WiFi.localIP());


  ThingSpeak.begin(client);

  server.on("/", HTTP_GET, []() {
    server.send(200, "text/html", html);
  });

  server.on("/play", HTTP_POST, []() {
    passcode = server.arg("passcode");
    if(passcode == "1234") {
      updateThingSpeak(1, 1);

      String notes[] = {
        "C","E","C",
        "E","F","G",
        "G","B","C2",
        "B","C2","B",
        "G"
      };

      for(String n : notes) playNoteByName(n);
    }
    server.send(200, "text/plain", "OK");
  });

  server.begin();
  Serial.println("Server dimulai!");
}

void loop() {
  server.handleClient();
}
