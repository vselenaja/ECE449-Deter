#include "Arduino.h"
#include <ESP8266WiFi.h>
#include <WiFiUdp.h>
#include <Servo.h>
#include <SoftwareSerial.h>
#include <DFRobotDFPlayerMini.h>

const char* ssid = "ECE449deco";
const char* password = "ece449$$";

IPAddress local_IP(192, 168, 68, 150);
IPAddress gateway(192, 168, 68, 1);
IPAddress subnet(255, 255, 255, 0);
IPAddress dns(8, 8, 8, 8);

WiFiUDP udp;
const unsigned int udpPort = 5005;

#define MUTE_PIN 5      // D1
#define SHDN_PIN 4      // D2
#define SERVO_PIN 12    // D6
#define LIGHT_PIN 15    // D8

SoftwareSerial mySoftwareSerial(13, 14);
DFRobotDFPlayerMini myDFPlayer;

Servo myServo;

const unsigned long DETER_DURATION = 10000;
unsigned long deterStartTime = 0;
bool deterActive = false;

void setup() {
  // DFPlayer FIRST (this is what worked!)
  mySoftwareSerial.begin(9600);
  
  Serial.begin(115200);
  
  Serial.println();
  Serial.println(F("DFRobot DFPlayer Mini"));
  Serial.println(F("Initializing DFPlayer ... (May take 3~5 seconds)"));
  
  if (!myDFPlayer.begin(mySoftwareSerial, true, true)) {
    Serial.println(F("Unable to begin:"));
    Serial.println(F("1.Please recheck the connection!"));
    Serial.println(F("2.Please insert the SD card!"));
    while(true){
      delay(0);
    }
  }
  Serial.println(F("DFPlayer Mini online."));
  
  myDFPlayer.volume(30);
  myDFPlayer.EQ(DFPLAYER_EQ_NORMAL);
  myDFPlayer.outputDevice(DFPLAYER_DEVICE_SD);
  delay(200);
  
  Serial.println("[RX] ========== SYSTEM INIT ==========");
  
  pinMode(MUTE_PIN, OUTPUT);
  pinMode(SHDN_PIN, OUTPUT);
  digitalWrite(SHDN_PIN, HIGH);
  digitalWrite(MUTE_PIN, LOW);
  Serial.println("[RX] MAX9744 ready (muted)");

  pinMode(SERVO_PIN, OUTPUT);
  digitalWrite(SERVO_PIN, LOW);
  Serial.println("[RX] Servo ready");

  pinMode(LIGHT_PIN, OUTPUT);
  digitalWrite(LIGHT_PIN, LOW);
  Serial.println("[RX] Light ready");
  
  randomSeed(analogRead(A0));

  WiFi.mode(WIFI_STA);
  
  if (!WiFi.config(local_IP, gateway, subnet, dns)) {
    Serial.println("[RX] Static IP failed!");
  }
  
  WiFi.begin(ssid, password);
  Serial.print("[RX] Connecting to WiFi");
  
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  
  Serial.println();
  Serial.println("[RX] WiFi connected!");
  Serial.print("[RX] IP: ");
  Serial.println(WiFi.localIP());

  udp.begin(udpPort);
  Serial.println("[RX] UDP listening on port 5005");
  Serial.println("[RX] Commands: ON, OFF, DETER");
  Serial.println("[RX] ========== READY ==========\n");
}

void playRandomAnimalSound() {
  int soundNumber = random(1, 6);
  Serial.print("[RX] Playing sound: ");
  Serial.println(soundNumber);
  myDFPlayer.playMp3Folder(soundNumber);
}

void activateDeterrence() {
  Serial.println("\n[RX] ===== DETERRENCE ACTIVATED =====");
  
  playRandomAnimalSound();
  delay(100);
  
  digitalWrite(MUTE_PIN, HIGH);
  Serial.println("[RX] Speakers ON");
  
  digitalWrite(LIGHT_PIN, HIGH);
  Serial.println("[RX] Light ON");
  
  Serial.println("[RX] Servo activating...");
  myServo.attach(SERVO_PIN);
  delay(50);
  
  // Continuous back-and-forth motion for 10 seconds
  unsigned long servoStartTime = millis();
  int pos = 0;
  int step = 1; // Direction: +1 going up, -1 going down
  
  while (millis() - servoStartTime < 10000) {
    myServo.write(pos);
    pos += step;
    // Reverse direction at endpoints
    if (pos >= 180 || pos <= 0) {
      step = -step;
    }
    // Small delay for smooth motion
    delay(1);
  }
  
  myServo.write(0);
  delay(500);
  myServo.detach();
  
  pinMode(SERVO_PIN, OUTPUT);
  digitalWrite(SERVO_PIN, LOW);
  
  Serial.println("[RX] Servo complete");
  
  deterActive = true;
  deterStartTime = millis();
}

void deactivateDeterrence() {
  Serial.println("\n[RX] ===== DETERRENCE DEACTIVATED =====");
  
  digitalWrite(MUTE_PIN, LOW);
  Serial.println("[RX] Speakers OFF");
  
  digitalWrite(LIGHT_PIN, LOW);
  Serial.println("[RX] Light OFF\n");
  
  deterActive = false;
}

void loop() {
  if (deterActive && (millis() - deterStartTime >= DETER_DURATION)) {
    deactivateDeterrence();
  }
  
  int packetSize = udp.parsePacket();
  if (packetSize) {
    char incomingPacket[255];
    int len = udp.read(incomingPacket, 255);
    if (len > 0) incomingPacket[len] = '\0';

    Serial.print("[RX] UDP: ");
    Serial.println(incomingPacket);

    if (strcmp(incomingPacket, "ON") == 0) {
      activateDeterrence();
      deterActive = false;
    } 
    else if (strcmp(incomingPacket, "OFF") == 0) {
      deactivateDeterrence();
    }
    else if (strcmp(incomingPacket, "D3") == 0) {
      activateDeterrence();
    }
    
    udp.beginPacket(udp.remoteIP(), udp.remotePort());
    udp.print("ACK");
    udp.endPacket();
  }
  
  if (Serial.available() > 0) {
    String cmd = Serial.readStringUntil('\n');
    cmd.trim();
    cmd.toUpperCase();
    
    while(Serial.available() > 0) {
      Serial.read();
    }
    
    if (cmd == "ON") {
      activateDeterrence();
      deterActive = false;
    } 
    else if (cmd == "OFF") {
      deactivateDeterrence();
    }
    else if (cmd == "D3") {
      activateDeterrence();
    }
  }
  
  yield();
  delay(10);
}