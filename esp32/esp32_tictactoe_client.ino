#include <WiFi.h>
#include <PubSubClient.h>
#include <Keypad.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>

const char* ssid = "YOUR_WIFI_NAME";
const char* password = "YOUR_WIFI_PASSWORD";
const char* mqtt_server = "evanrambishcs2600.duckdns.org";

#define SDA_PIN 13
#define SCL_PIN 14

LiquidCrystal_I2C lcd(0x27, 16, 2);

WiFiClient espClient;
PubSubClient client(espClient);

char keys[4][4] = {
  {'1', '2', '3', 'A'},
  {'4', '5', '6', 'B'},
  {'7', '8', '9', 'C'},
  {'*', '0', '#', 'D'}
};

byte rowPins[4] = {33, 27, 26, 25};
byte colPins[4] = {32, 21, 22, 23};

Keypad myKeypad = Keypad(makeKeymap(keys), rowPins, colPins, 4, 4);

String lastMode = "0";
String lastBoard = "---/---/---";
String lastTurn = "X";
String lastMessage = "Waiting";
bool gameOver = false;

unsigned long lastPageChange = 0;
int page = 0;

String keyToMove(char key) {
  switch (key) {
    case '2': return "A1";
    case '3': return "B1";
    case 'A': return "C1";
    case '5': return "A2";
    case '6': return "B2";
    case 'B': return "C2";
    case '8': return "A3";
    case '9': return "B3";
    case 'C': return "C3";
    default: return "";
  }
}

void showLCD(String line1, String line2) {
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print(line1.substring(0, 16));
  lcd.setCursor(0, 1);
  lcd.print(line2.substring(0, 16));
}

void parseStatus(String msg) {
  int m = msg.indexOf("Mode:");
  int b = msg.indexOf("Board:");
  int t = msg.indexOf("Turn:");

  if (m >= 0) lastMode = msg.substring(m + 5, m + 6);
  if (b >= 0) lastBoard = msg.substring(b + 6, b + 17);
  if (t >= 0) lastTurn = msg.substring(t + 5, t + 6);

  if (msg.indexOf("Player X wins") >= 0) {
    lastMessage = "Player X wins";
    gameOver = true;
  }
  else if (msg.indexOf("Player O wins") >= 0) {
    lastMessage = "Player O wins";
    gameOver = true;
  }
  else if (msg.indexOf("Draw") >= 0) {
    lastMessage = "Draw";
    gameOver = true;
  }
  else if (msg.indexOf("Wrong player") >= 0) {
    lastMessage = "Wrong turn";
  }
  else if (msg.indexOf("Space taken") >= 0) {
    lastMessage = "Space taken";
  }
  else if (msg.indexOf("Move accepted") >= 0) {
    lastMessage = "Move accepted";
  }
  else if (msg.indexOf("Mode selected") >= 0 || msg.indexOf("Game reset") >= 0) {
    lastMessage = "Game started";
    gameOver = false;
  }
  else {
    lastMessage = "Status update";
  }
}

void showBoardPage() {
  String r1 = lastBoard.substring(0, 3);
  String r2 = lastBoard.substring(4, 7);
  String r3 = lastBoard.substring(8, 11);

  if (lastMode == "0") {
    showLCD("Waiting laptop", "Select mode");
    return;
  }

  if (lastMode == "1" && !gameOver) {
    if (page == 0) {
      showLCD("Mode 1: AI game", "ESP32 inactive");
    } else if (page == 1) {
      showLCD("Laptop vs AI", "Use laptop only");
    } else if (page == 2) {
      showLCD("Row1 A B C", r1);
    } else if (page == 3) {
      showLCD("Row2 A B C", r2);
    } else {
      showLCD("Row3 A B C", r3);
    }
    return;
  }

  if (gameOver) {
    if (page == 0) {
      showLCD("Game Over", lastMessage);
    } else if (page == 1) {
      showLCD("Row1 A B C", r1);
    } else if (page == 2) {
      showLCD("Row2 A B C", r2);
    } else {
      showLCD("Row3 A B C", r3);
    }
    return;
  }

  if (page == 0) {
    showLCD("Mode 2: 2P", "Laptop vs ESP32");
  }
  else if (page == 1) {
    showLCD("Row1 A B C", r1);
  }
  else if (page == 2) {
    showLCD("Row2 A B C", r2);
  }
  else if (page == 3) {
    showLCD("Row3 A B C", r3);
  }
  else if (page == 4) {
    if (lastTurn == "X") {
      showLCD("Turn: X", "Laptop move");
    } else {
      showLCD("Turn: O", "ESP32 move");
    }
  }
  else if (page == 5) {
    showLCD("Keys row 1", "2=A1 3=B1 A=C1");
  }
  else if (page == 6) {
    showLCD("Keys row 2", "5=A2 6=B2 B=C2");
  }
  else {
    showLCD("Keys row 3", "8=A3 9=B3 C=C3");
  }
}

void mqttCallback(char* topic, byte* payload, unsigned int length) {
  String msg = "";

  for (unsigned int i = 0; i < length; i++) {
    msg += (char)payload[i];
  }

  Serial.println("Status received:");
  Serial.println(msg);

  parseStatus(msg);
  page = 0;
  showBoardPage();
}

void setup_wifi() {
  showLCD("Connecting", "WiFi...");
  WiFi.begin(ssid, password);

  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }

  Serial.println("\nWiFi connected");
  showLCD("WiFi connected", WiFi.localIP().toString());
  delay(1000);
}

void reconnect() {
  while (!client.connected()) {
    showLCD("Connecting", "MQTT...");
    Serial.print("Connecting to MQTT...");

    if (client.connect("ESP32_TTT_Client")) {
      Serial.println("connected");
      showLCD("MQTT connected", "Ready");
      client.subscribe("tictactoe/status");
    } else {
      Serial.print("failed, rc=");
      Serial.println(client.state());
      showLCD("MQTT failed", String(client.state()));
      delay(1000);
    }
  }
}

void setup() {
  Serial.begin(115200);

  Wire.begin(SDA_PIN, SCL_PIN);

  lcd.init();
  lcd.backlight();

  showLCD("TicTacToe", "Starting...");

  setup_wifi();

  client.setServer(mqtt_server, 1883);
  client.setCallback(mqttCallback);
}

void loop() {
  if (!client.connected()) {
    reconnect();
  }

  client.loop();

  if (millis() - lastPageChange > 1500) {
    lastPageChange = millis();
    page++;

    if (gameOver) {
      if (page > 3) page = 0;
    } else if (lastMode == "1") {
      if (page > 4) page = 0;
    } else {
      if (page > 7) page = 0;
    }

    showBoardPage();
  }

  char key = myKeypad.getKey();

  // ESP32 only plays O in Mode 2.
  if (key && !gameOver && lastMode == "2" && lastTurn == "O") {
    String move = keyToMove(key);

    if (move != "") {
      String msg = "O:" + move;
      client.publish("tictactoe/move", msg.c_str());

      Serial.println("Sent: " + msg);
      showLCD("Sent move", msg);
      delay(700);
    }
  }
  else if (key && lastMode == "1") {
    showLCD("Mode 1 active", "ESP32 inactive");
    delay(700);
  }
  else if (key && lastMode == "2" && lastTurn == "X") {
    showLCD("Wait", "Laptop turn");
    delay(700);
  }
}