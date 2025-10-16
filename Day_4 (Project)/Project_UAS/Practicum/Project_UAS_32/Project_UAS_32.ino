  #include <WiFi.h>
  #include <HTTPClient.h>

  #define TOKEN "BBUS-YwvmGiHqEtEx00Df7LauF0NGF80qkE"
  #define WIFISSID "Wokwi-GUEST"
  #define PASSWORD ""
  #define DEVICE_LABEL "esp32_node"

  const int motorPin1 = 16;
  const int motorPin2 = 17;
  const int LED_PIN = 18;
  const int BUZZER_PIN = 5;

  enum State {
    IDLE,
    CLOCKWISE,
    COUNTER_CLOCKWISE,
    STOP
  };

  State currentState = IDLE;

  uint8_t CWDirection = 0;
  uint8_t CCWDirection = 0;
  uint8_t IsMotorOn = 0;
  bool isPlaying = false;

  int melody[] = {
    262, 262, 294, 330, 330, 294, 262, 247, 220, 220,
    247, 262, 262, 247, 247
  };
  int noteDurations[] = {
    2, 4, 4, 3, 4, 4, 2, 4, 4, 4,
    4, 4, 4, 4, 2
  };

  float getValueFromUbidots(String variableLabel);
  void postToUbidots();
  void updateState();
  void motorInterface(uint8_t cw, uint8_t ccw, uint8_t led, const char* msg);
  void statusUpdate();
  void playOdeToJoy();

  void setup() {
    Serial.begin(115200);

    pinMode(motorPin1, OUTPUT);
    pinMode(motorPin2, OUTPUT);
    pinMode(LED_PIN, OUTPUT);
    pinMode(BUZZER_PIN, OUTPUT);

    digitalWrite(motorPin1, LOW);
    digitalWrite(motorPin2, LOW);
    digitalWrite(LED_PIN, LOW);
    noTone(BUZZER_PIN);

    Serial.println("Menghubungkan ke WiFi...");
    WiFi.begin(WIFISSID, PASSWORD);
    while (WiFi.status() != WL_CONNECTED) {
      delay(500);
      Serial.print(".");
    }
    Serial.println("\nTerhubung ke WiFi!");
    Serial.print("IP ESP32: ");
    Serial.println(WiFi.localIP());
  }

  void loop() {
    CWDirection = getValueFromUbidots("CWDirection");
    CCWDirection = getValueFromUbidots("CCWDirection");
    IsMotorOn = getValueFromUbidots("IsMotorOn");

    if (isnan(CWDirection) || isnan(CCWDirection) || isnan(IsMotorOn)) {
      Serial.println("Gagal ambil data dari Ubidots");
      delay(2000);
      return;
    }

    updateState();
    statusUpdate();
    postToUbidots();

    delay(1000);
  }

  void updateState() {
    if (IsMotorOn == 0 || (CWDirection == CCWDirection)) {
      currentState = STOP;
    } else if (CWDirection == 1 && CCWDirection == 0) {
      currentState = CLOCKWISE;
    } else if (CCWDirection == 1 && CWDirection == 0) {
      currentState = COUNTER_CLOCKWISE;
    } else {
      currentState = IDLE;
    }

    Serial.print("State baru: ");
    switch (currentState) {
      case STOP: Serial.println("STOP"); break;
      case CLOCKWISE: Serial.println("CLOCKWISE"); break;
      case COUNTER_CLOCKWISE: Serial.println("COUNTER_CLOCKWISE"); break;
      case IDLE: Serial.println("IDLE"); break;
    }
  }

  void statusUpdate() {
    switch (currentState) {
      case STOP:
        motorInterface(LOW, LOW, LOW, "Motor STOP");
        noTone(BUZZER_PIN);
        isPlaying = false;
        break;

      case CLOCKWISE:
        motorInterface(HIGH, LOW, HIGH, "Motor CW");
        noTone(BUZZER_PIN);
        isPlaying = false;
        break;

      case COUNTER_CLOCKWISE:
        motorInterface(LOW, HIGH, LOW, "Motor CCW + Buzzer");
        if (!isPlaying) {
          isPlaying = true;
          playOdeToJoy();
        }
        break;

      case IDLE:
        motorInterface(LOW, LOW, LOW, "Idle");
        noTone(BUZZER_PIN);
        isPlaying = false;
        break;
    }
  }

  void motorInterface(uint8_t cw, uint8_t ccw, uint8_t led, const char* msg) {
    digitalWrite(motorPin1, cw);
    digitalWrite(motorPin2, ccw);
    digitalWrite(LED_PIN, led);
    Serial.println(msg);
  }

  void playOdeToJoy() {
    for (int i = 0; i < (sizeof(melody) / sizeof(int)); i++) {
      int noteDuration = 1000 / noteDurations[i];
      tone(BUZZER_PIN, melody[i], noteDuration);
      delay(noteDuration * 1.3);
    }
    noTone(BUZZER_PIN);
  }

  float getValueFromUbidots(String variableLabel) {
    if (WiFi.status() != WL_CONNECTED) return NAN;

    WiFiClient client;
    HTTPClient http;
    String url = "http://industrial.api.ubidots.com/api/v1.6/devices/";
    url += DEVICE_LABEL;
    url += "/";
    url += variableLabel;
    url += "/lv";

    http.begin(client, url);
    http.addHeader("X-Auth-Token", TOKEN);
    int httpCode = http.GET();
    if (httpCode == 200) {
      String payload = http.getString();
      http.end();
      return payload.toFloat();
    } else {
      Serial.print("HTTP Error: ");
      Serial.println(httpCode);
      http.end();
      return NAN;
    }
  }

  void postToUbidots() {
    if (WiFi.status() != WL_CONNECTED) return;

    WiFiClient client;
    HTTPClient http;
    String url = "http://industrial.api.ubidots.com/api/v1.6/devices/";
    url += DEVICE_LABEL;

    http.begin(client, url);
    http.addHeader("Content-Type", "application/json");
    http.addHeader("X-Auth-Token", TOKEN);

    int motorDirection = (currentState == CLOCKWISE ? 1 :
                        (currentState == COUNTER_CLOCKWISE ? -1 : 0));

    String body = "{";
    body += "\"IsBuzzerOn\":" + String(currentState == COUNTER_CLOCKWISE ? 1 : 0) + ",";
    body += "\"IsLedOn\":" + String(digitalRead(LED_PIN)) + ",";
    body += "\"MotorDirection\":" + String(motorDirection);
    body += "}";

    int httpCode = http.POST(body);
    if (httpCode > 0) {
      Serial.print("[POST] OK: ");
      Serial.println(httpCode);
    } else {
      Serial.print("[POST] Error: ");
      Serial.println(httpCode);
    }

    http.end();
  }
