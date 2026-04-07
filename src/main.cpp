#include <Arduino.h>
#include <WiFi.h> 
#include <WebServer.h>

// --- Network Configuration ---
#define WIFI_NETWORK "RestrictedNetwork" 
#define WIFI_PASSWORD "hellothisisme"
#define WIFI_TIMEOUT_MS 20000
WebServer server(80);

// --- Motor Pin Definitions ---
// Driver 1: Left Motors
const int ENA_FL = 4;  const int IN3_FL = 7;  const int IN4_FL = 15;  // Front Left
const int ENB_BL = 16; const int IN1_BL = 5;  const int IN2_BL = 6; // Back Left

// Driver 2: Right Motors
const int ENA_FR = 17; const int IN1_FR = 18; const int IN2_FR = 8;  // Front Right
const int ENB_BR = 11; const int IN3_BR = 9;  const int IN4_BR = 10; // Back Right

// Global Speed Setting (0-255)
const int motorSpeed = 200; 

// --- HTML Page Generation ---
String getHTML() {
  String html = "<!DOCTYPE html><html><head>";
  html += "<meta name=\"viewport\" content=\"width=device-width, initial-scale=1, maximum-scale=1, user-scalable=no\">";
  html += "<title>Rover Control</title>";
  html += "<style>";
  html += "body { font-family: sans-serif; background-color: #222; color: white; text-align: center; margin: 0; padding: 20px; user-select: none; }";
  html += "h2 { color: #00FFCC; }";
  html += ".container { display: flex; justify-content: space-around; align-items: center; margin-top: 50px; }";

  // Enlarged pad to fit 8 buttons comfortably
  html += ".pad { width: 200px; height: 200px; background-color: #333; border-radius: 50%; position: relative; box-shadow: inset 0 0 20px #000; }";
  html += ".btn { position: absolute; width: 55px; height: 55px; background-color: #4CAF50; border-radius: 50%; border: none; color: white; font-size: 20px; font-weight: bold; touch-action: manipulation; cursor: pointer; }";
  html += ".btn:active { background-color: #3e8e41; transform: scale(0.95); }";

  // Cardinal directions (movement pad)
  html += "#btnFwd   { top: 10px;  left: 72px; }";
  html += "#btnBwd   { bottom: 10px; left: 72px; }";
  html += "#btnCrbL  { top: 72px;  left: 10px; }";
  html += "#btnCrbR  { top: 72px;  right: 10px; }";

  // Diagonal corners
  html += "#btnFwdL  { top: 18px;  left: 18px; }";
  html += "#btnFwdR  { top: 18px;  right: 18px; }";
  html += "#btnBwdL  { bottom: 18px; left: 18px; }";
  html += "#btnBwdR  { bottom: 18px; right: 18px; }";

  // Turn pad
  html += "#btnLeft  { top: 72px;  left: 10px; }";
  html += "#btnRight { top: 72px;  right: 10px; }";

  html += "</style></head><body>";

  html += "<h2>Mecanum Rover Control</h2>";
  html += "<div class=\"container\">";

  // === Movement Pad (8-direction) ===
  html += "<div class=\"pad\">";
  html += "<button class=\"btn\" id=\"btnFwd\"  onmousedown=\"send('Forward')\"       onmouseup=\"send('Stop')\" ontouchstart=\"send('Forward')\"       ontouchend=\"send('Stop')\">&#8593;</button>";
  html += "<button class=\"btn\" id=\"btnBwd\"  onmousedown=\"send('Backward')\"      onmouseup=\"send('Stop')\" ontouchstart=\"send('Backward')\"      ontouchend=\"send('Stop')\">&#8595;</button>";
  html += "<button class=\"btn\" id=\"btnCrbL\" onmousedown=\"send('Crableft')\"      onmouseup=\"send('Stop')\" ontouchstart=\"send('Crableft')\"      ontouchend=\"send('Stop')\">&#8592;</button>";
  html += "<button class=\"btn\" id=\"btnCrbR\" onmousedown=\"send('Crabright')\"     onmouseup=\"send('Stop')\" ontouchstart=\"send('Crabright')\"     ontouchend=\"send('Stop')\">&#8594;</button>";
  html += "<button class=\"btn\" id=\"btnFwdL\" onmousedown=\"send('Forwardleft')\"   onmouseup=\"send('Stop')\" ontouchstart=\"send('Forwardleft')\"   ontouchend=\"send('Stop')\">&#8598;</button>";
  html += "<button class=\"btn\" id=\"btnFwdR\" onmousedown=\"send('Forwardright')\"  onmouseup=\"send('Stop')\" ontouchstart=\"send('Forwardright')\"  ontouchend=\"send('Stop')\">&#8599;</button>";
  html += "<button class=\"btn\" id=\"btnBwdL\" onmousedown=\"send('Backwardleft')\"  onmouseup=\"send('Stop')\" ontouchstart=\"send('Backwardleft')\"  ontouchend=\"send('Stop')\">&#8601;</button>";
  html += "<button class=\"btn\" id=\"btnBwdR\" onmousedown=\"send('Backwardright')\" onmouseup=\"send('Stop')\" ontouchstart=\"send('Backwardright')\" ontouchend=\"send('Stop')\">&#8600;</button>";
  html += "</div>";

  // === Turn Pad (left/right rotation only) ===
  html += "<div class=\"pad\">";
  html += "<button class=\"btn\" id=\"btnLeft\"  onmousedown=\"send('TurnLeft')\"  onmouseup=\"send('Stop')\" ontouchstart=\"send('TurnLeft')\"  ontouchend=\"send('Stop')\">&#8634;</button>";
  html += "<button class=\"btn\" id=\"btnRight\" onmousedown=\"send('TurnRight')\" onmouseup=\"send('Stop')\" ontouchstart=\"send('TurnRight')\" ontouchend=\"send('Stop')\">&#8635;</button>";
  html += "</div></div>";

  html += "<script>";
  html += "function send(cmd) {";
  html += "  if(event && event.type === 'touchstart') event.preventDefault();";
  html += "  fetch('/action?cmd=' + cmd);";
  html += "}";
  html += "</script>";
  html += "</body></html>";

  return html;
}

// --- Motor Control Functions ---
// Right side motors are inverted (LOW/HIGH) so they drive forward in the same physical direction as left side

void setMotorSpeed(int speed) {
  analogWrite(ENA_FL, speed); analogWrite(ENB_BL, speed);
  analogWrite(ENA_FR, speed); analogWrite(ENB_BR, speed);
}

void moveForward() {
  digitalWrite(IN3_FL, HIGH); digitalWrite(IN4_FL, LOW);
  digitalWrite(IN1_BL, HIGH); digitalWrite(IN2_BL, LOW);
  digitalWrite(IN1_FR, LOW);  digitalWrite(IN2_FR, HIGH); // Inverted for physical symmetry
  digitalWrite(IN3_BR, LOW);  digitalWrite(IN4_BR, HIGH);
  setMotorSpeed(motorSpeed);
}

void moveBackward() {
  digitalWrite(IN3_FL, LOW);  digitalWrite(IN4_FL, HIGH);
  digitalWrite(IN1_BL, LOW);  digitalWrite(IN2_BL, HIGH);
  digitalWrite(IN1_FR, HIGH); digitalWrite(IN2_FR, LOW); 
  digitalWrite(IN3_BR, HIGH); digitalWrite(IN4_BR, LOW);
  setMotorSpeed(motorSpeed);
}

void turnLeft() {
  // Left wheels backward, Right wheels forward
  digitalWrite(IN3_FL, LOW);  digitalWrite(IN4_FL, HIGH);
  digitalWrite(IN1_BL, LOW);  digitalWrite(IN2_BL, HIGH);
  digitalWrite(IN1_FR, LOW);  digitalWrite(IN2_FR, HIGH); 
  digitalWrite(IN3_BR, LOW);  digitalWrite(IN4_BR, HIGH);
  setMotorSpeed(motorSpeed);
}

void turnRight() {
  // Left wheels forward, Right wheels backward
  digitalWrite(IN3_FL, HIGH); digitalWrite(IN4_FL, LOW);
  digitalWrite(IN1_BL, HIGH); digitalWrite(IN2_BL, LOW);
  digitalWrite(IN1_FR, HIGH); digitalWrite(IN2_FR, LOW); 
  digitalWrite(IN3_BR, HIGH); digitalWrite(IN4_BR, LOW);
  setMotorSpeed(motorSpeed);
}
void forwardRight() {
  digitalWrite(IN3_FL, HIGH); digitalWrite(IN4_FL, LOW);
  digitalWrite(IN1_BL, LOW); digitalWrite(IN2_BL, LOW);
  digitalWrite(IN1_FR, LOW); digitalWrite(IN2_FR, LOW);
  digitalWrite(IN3_BR, LOW); digitalWrite(IN4_BR, HIGH);
  setMotorSpeed(motorSpeed);
}

void backwardRight() {
  digitalWrite(IN3_FL, LOW); digitalWrite(IN4_FL, LOW);
  digitalWrite(IN1_BL, HIGH); digitalWrite(IN2_BL, LOW);
  digitalWrite(IN1_FR, HIGH); digitalWrite(IN2_FR, LOW);
  digitalWrite(IN3_BR, LOW); digitalWrite(IN3_BR, LOW);
  setMotorSpeed(motorSpeed);
}

void backwardLeft() {
  digitalWrite(IN3_FL, LOW); digitalWrite(IN4_FL, LOW);
  digitalWrite(IN1_BL, HIGH); digitalWrite(IN2_BL, LOW);
  digitalWrite(IN1_FR, HIGH); digitalWrite(IN2_FR, LOW);
  digitalWrite(IN3_BR, LOW); digitalWrite(IN3_BR, LOW);
  setMotorSpeed(motorSpeed); 
}

void crabRight() {
  digitalWrite(IN3_FL, HIGH); digitalWrite(IN4_FL, LOW);
  digitalWrite(IN1_BL, LOW); digitalWrite(IN2_BL, HIGH);
  digitalWrite(IN1_FR, HIGH); digitalWrite(IN2_FR, LOW);
  digitalWrite(IN3_BR, LOW); digitalWrite(IN4_BR, HIGH);
  setMotorSpeed(motorSpeed);
  
}

void stopMotors() {
  setMotorSpeed(0); // Cut power
  // Set all IN pins LOW to brake
  digitalWrite(IN3_FL, LOW); digitalWrite(IN4_FL, LOW);
  digitalWrite(IN1_BL, LOW); digitalWrite(IN2_BL, LOW);
  digitalWrite(IN1_FR, LOW); digitalWrite(IN2_FR, LOW);
  digitalWrite(IN3_BR, LOW); digitalWrite(IN4_BR, LOW);
}

void frontleftwheel() {
  digitalWrite(IN3_FL, HIGH); digitalWrite(IN4_FL, LOW);
  setMotorSpeed(motorSpeed);
}

void frontrightwheel() {
  digitalWrite(IN1_FR, HIGH); digitalWrite(IN2_FR, LOW);
  setMotorSpeed(motorSpeed);
}

void backleftwheel() {
  digitalWrite(IN1_BL, HIGH); digitalWrite(IN2_BL, LOW);
  setMotorSpeed(motorSpeed);
}

void backrightwheel() {
  digitalWrite(IN3_BR, HIGH); digitalWrite(IN4_BR, LOW);
  setMotorSpeed(motorSpeed);
}
// --- Server Routing ---
void handleRoot() {
  server.send(200, "text/html", getHTML());
}

void handleAction() {
  server.sendHeader("Access-Control-Allow-Origin", "*");
  if (server.hasArg("cmd")) {
    String command = server.arg("cmd");
    Serial.println("Executing: " + command);

    if (command == "Forward") moveForward();
    else if (command == "Backward") moveBackward();
    else if (command == "TurnLeft") turnLeft();
    else if (command == "TurnRight") turnRight();
    else if (command == "Forwardright") forwardRight();
    else if (command == "Backwardright") backwardRight();
    else if (command == "Backwardleft"); // backwardleft() ;
    else if (command == "Forwardleft"); //forwardleft() ;
    else if (command == "Crabright") crabRight();
    else if (command == "Stop") stopMotors();

    server.send(200, "text/plain", "OK");
  } else {
    server.send(400, "text/plain", "Error");
  }
}

void handleNotFound() {
  if (server.uri() == "/favicon.ico"){
    server.send(204);
    return;
  }
  Serial.print("Unkown path: ");
  Serial.println(server.uri());
  server.send(404, "text/plain", "404 Not Found");
}

bool connectWiFi() {
  Serial.println("\nConnecting to WiFi...");

  // FIX: Full radio reset sequence for ESP32-S3
  WiFi.disconnect(true);
  WiFi.mode(WIFI_OFF);
  delay(300);  // Give radio time to fully shut down

  WiFi.mode(WIFI_STA);
  WiFi.setHostname("ESP32-S3-Rover");

  
  WiFi.setTxPower(WIFI_POWER_8_5dBm);  // Try 11dBm or 15dBm if this is too low

  WiFi.begin(WIFI_NETWORK, WIFI_PASSWORD);

  unsigned long startTime = millis();
  while (WiFi.status() != WL_CONNECTED) {
    if (millis() - startTime >= WIFI_TIMEOUT_MS) {
      Serial.println("\nConnection timed out!");
      return false;  // Return failure instead of hanging forever
    }
    delay(500);
    Serial.print(".");
  }

  Serial.println("\nWiFi connected!");
  Serial.print("IP Address: ");
  Serial.println(WiFi.localIP());
  Serial.print("Signal strength (RSSI): ");
  Serial.print(WiFi.RSSI());
  Serial.println(" dBm");
  return true;
}


// --- Main Setup ---
void setup() {
  
  // Initialize all motor pins as OUTPUT
  const int motorPins[] = {ENA_FL, IN3_FL, IN4_FL, ENB_BL, IN1_BL, IN2_BL, ENA_FR, IN1_FR, IN2_FR, ENB_BR, IN3_BR, IN4_BR};
  for (int i = 0; i < 12; i++) {
    pinMode(motorPins[i], OUTPUT);
  }
  Serial.begin(115200);
  delay(500);
  stopMotors(); // Ensure motors are off at boot

  int attempts = 0;
  while (!connectWiFi() && attempts < 3) {
    Serial.println("Retrying...");
    attempts++;
    delay(1000);
  }

  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("FAILED after 3 attempts. Restarting in 5s...");
    delay(5000);
    ESP.restart();  // Hard reboot — often clears radio stuck states
  }


  server.on("/", handleRoot);
  server.on("/action", handleAction);
  server.begin();
}

void loop() {
  server.handleClient();
  delay(1); 
}