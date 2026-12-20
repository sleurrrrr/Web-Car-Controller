#include <Arduino.h>
#include <WiFi.h>
#include <WebServer.h>
#include <WebSocketsServer.h>
#include <ctype.h>
#include <stdlib.h>
#include <string.h>
#include "web_ui.h"

// ==================== PIN WIRING (TIDAK DIUBAH) ====================
#define IN1 26 // Motor A (Kiri)
#define IN2 27 // Motor A (Kiri)
#define IN3 32 // Motor B (Kanan)
#define IN4 33 // Motor B (Kanan)

#define TRIG_PIN 18 // HC-SR04 TRIG
#define ECHO_PIN 19 // HC-SR04 ECHO (via pembagi tegangan 1k & 2k)

#define BUZZER_PIN 25
#define LED1_PIN 23
#define LED2_PIN 22

// Catatan: GPIO 4 terpasang potensio, namun di ESP32 ADC2 diblokir saat Wi-Fi aktif.
// Kabel tetap aman terpasang; batas kecepatan diatur lewat Web UI (100-255).
#define POT_PIN 4

// ==================== KONFIGURASI WI-FI ACCESS POINT ====================
const char *AP_SSID = "mobil remot ngawi";
const char *AP_PASS = "12345678";
const uint8_t AP_CHANNEL = 6;

WebServer server(80);
WebSocketsServer webSocket(81);

// ==================== PARAMETER TUNING ZERO-DELAY ====================
#define SPEED_MIN 100
#define SPEED_MAX_LIMIT 255
#define DEFAULT_SPEED 200

// Soft-start cepat & non-blocking (~40 ms menuju full speed).
// Ubah RAMP_STEP ke 255 & DIR_CHANGE_DEADTIME_MS ke 0 jika baterai kuat untuk torsi instan 0 ms.
#define RAMP_STEP 35
#define RAMP_INTERVAL_MS 10
#define DIR_CHANGE_DEADTIME_MS 12

#define JARAK_REM 17
#define SENSOR_INTERVAL_MS 25
#define TELEMETRY_INTERVAL_MS 120

// Volume buzzer via PWM (0-255): lebih kecil = suara lebih pelan
#define BUZZER_VOL_PWM 40
#define BRAKE_BEEP_ON_MS 40
#define BRAKE_BEEP_PERIOD_MS 450

// ==================== STATE KENDALI ====================
char currentCmd = 'S';
char pendingCmd = 'S';
bool waitingDeadtime = false;
unsigned long deadtimeStartMs = 0;

int targetSpeed = DEFAULT_SPEED;
int currentSpeed = 0;
unsigned long lastRampMs = 0;

// ==================== STATE SENSOR & TELEMETRI ====================
bool ultrasonicEnabled = true;
bool autoBrakeActive = false;
long lastDistanceCm = 0;
unsigned long lastSensorMs = 0;
unsigned long lastTelemetryMs = 0;
bool telemetryDirty = true;

// ==================== STATE KONEKSI & INDIKATOR ====================
uint32_t connectedMask = 0;

// Klakson 'Y' ("tett tett"): 70ms ON - 60ms OFF - 70ms ON (non-blocking)
uint8_t hornStage = 0;
unsigned long hornStageStartMs = 0;

// Pola koneksi WebSocket: 3x kedip (60ms ON / 70ms OFF)
uint8_t connectBlinkRemaining = 0;
bool connectBlinkOn = false;
unsigned long connectBlinkStartMs = 0;
unsigned long brakeBeepStartMs = 0;

// ==================== HELPER MOTOR ====================
bool isValidMoveOrStopCmd(char c)
{
  return (c == 'F' || c == 'B' || c == 'L' || c == 'R' ||
          c == 'G' || c == 'H' || c == 'I' || c == 'J' || c == 'S');
}

bool isForwardCmd(char c)
{
  return (c == 'F' || c == 'G' || c == 'H');
}

void gerakMotor(char cmd, int spd)
{
  switch (cmd)
  {
  case 'F': // Maju lurus: Kiri maju + Kanan maju
    analogWrite(IN1, spd);
    analogWrite(IN2, 0);
    analogWrite(IN3, 0);
    analogWrite(IN4, spd);
    break;

  case 'B': // Mundur lurus: Kiri mundur + Kanan mundur
    analogWrite(IN1, 0);
    analogWrite(IN2, spd);
    analogWrite(IN3, spd);
    analogWrite(IN4, 0);
    break;

  case 'L': // Putar/belok Kiri: Kiri mundur + Kanan maju
    analogWrite(IN1, 0);
    analogWrite(IN2, spd);
    analogWrite(IN3, 0);
    analogWrite(IN4, spd);
    break;

  case 'R': // Putar/belok Kanan: Kiri maju + Kanan mundur
    analogWrite(IN1, spd);
    analogWrite(IN2, 0);
    analogWrite(IN3, spd);
    analogWrite(IN4, 0);
    break;

  case 'G': // Maju Kiri: kiri stop, kanan maju
    analogWrite(IN1, 0);
    analogWrite(IN2, 0);
    analogWrite(IN3, 0);
    analogWrite(IN4, spd);
    break;

  case 'I': // Mundur Kiri: kiri stop, kanan mundur
    analogWrite(IN1, 0);
    analogWrite(IN2, 0);
    analogWrite(IN3, spd);
    analogWrite(IN4, 0);
    break;

  case 'H': // Maju Kanan: kiri maju, kanan stop
    analogWrite(IN1, spd);
    analogWrite(IN2, 0);
    analogWrite(IN3, 0);
    analogWrite(IN4, 0);
    break;

  case 'J': // Mundur Kanan: kiri mundur, kanan stop
    analogWrite(IN1, 0);
    analogWrite(IN2, spd);
    analogWrite(IN3, 0);
    analogWrite(IN4, 0);
    break;

  case 'S':
  default:
    analogWrite(IN1, 0);
    analogWrite(IN2, 0);
    analogWrite(IN3, 0);
    analogWrite(IN4, 0);
    break;
  }
}

void forceStopAll()
{
  waitingDeadtime = false;
  pendingCmd = 'S';
  currentCmd = 'S';
  currentSpeed = 0;
  gerakMotor('S', 0);
  telemetryDirty = true;
}

void forceStopForward()
{
  if (isForwardCmd(currentCmd) || (waitingDeadtime && isForwardCmd(pendingCmd)))
  {
    forceStopAll();
  }
}

// ==================== INDIKATOR & KLAKSON NON-BLOCKING ====================
void honkTettTett()
{
  hornStage = 1;
  hornStageStartMs = millis();
}

void startConnectBlink()
{
  connectBlinkRemaining = 6; // 3x ON + 3x OFF
  connectBlinkOn = true;
  connectBlinkStartMs = millis();
}

void updateIndicators(unsigned long now)
{
  bool buzzerOn = false;
  bool ledsOn = false;

  // 1. Klakson 'Y' ("tett tett")
  if (hornStage > 0)
  {
    unsigned long elapsed = now - hornStageStartMs;
    if (hornStage == 1)
    {
      if (elapsed < 70)
      {
        buzzerOn = true;
      }
      else
      {
        hornStage = 2;
        hornStageStartMs = now;
      }
    }
    else if (hornStage == 2)
    {
      if (elapsed < 60)
      {
        buzzerOn = false;
      }
      else
      {
        hornStage = 3;
        hornStageStartMs = now;
        buzzerOn = true;
      }
    }
    else if (hornStage == 3)
    {
      if (elapsed < 70)
      {
        buzzerOn = true;
      }
      else
      {
        hornStage = 0;
      }
    }
  }

  // 2. Pola kedip koneksi baru (3x)
  if (connectBlinkRemaining > 0)
  {
    unsigned long interval = connectBlinkOn ? 60 : 70;
    if (now - connectBlinkStartMs >= interval)
    {
      connectBlinkStartMs = now;
      connectBlinkRemaining--;
      connectBlinkOn = !connectBlinkOn;
    }
    if (connectBlinkRemaining > 0 && connectBlinkOn)
    {
      ledsOn = true;
      if (hornStage == 0)
        buzzerOn = true;
    }
  }

  // 3. Peringatan Auto-Brake HC-SR04 (<= 17 cm): LED menyala terus, buzzer bip lembut putus-putus
  if (autoBrakeActive)
  {
    ledsOn = true;
    if (hornStage == 0 && ((now - brakeBeepStartMs) % BRAKE_BEEP_PERIOD_MS < BRAKE_BEEP_ON_MS))
    {
      buzzerOn = true;
    }
  }

  analogWrite(BUZZER_PIN, buzzerOn ? BUZZER_VOL_PWM : 0);
  digitalWrite(LED1_PIN, ledsOn ? HIGH : LOW);
  digitalWrite(LED2_PIN, ledsOn ? HIGH : LOW);
}

// ==================== SENSOR ULTRASONIK ====================
void updateUltrasonic(unsigned long now)
{
  if (!ultrasonicEnabled)
    return;
  if (now - lastSensorMs < SENSOR_INTERVAL_MS)
    return;
  lastSensorMs = now;

  digitalWrite(TRIG_PIN, LOW);
  delayMicroseconds(2);
  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG_PIN, LOW);

  unsigned long duration = pulseIn(ECHO_PIN, HIGH, 4500);
  long dist = 0;
  if (duration > 0)
  {
    dist = (long)(duration / 58UL);
    if (dist == 0)
      dist = 1;
  }

  bool prevBrake = autoBrakeActive;
  long prevDist = lastDistanceCm;
  lastDistanceCm = dist;

  autoBrakeActive = (dist > 0 && dist <= JARAK_REM);
  if (autoBrakeActive && !prevBrake)
  {
    brakeBeepStartMs = now;
  }
  if (autoBrakeActive)
  {
    forceStopForward();
  }

  if (prevBrake != autoBrakeActive || abs(prevDist - dist) >= 2)
  {
    telemetryDirty = true;
  }
}

// ==================== PROSES PERINTAH & RAMPING ====================
void applyIncomingCommand(char cmd)
{
  if (cmd == 'Y' || cmd == 'y')
  {
    honkTettTett();
    return;
  }

  cmd = (char)toupper((unsigned char)cmd);
  if (!isValidMoveOrStopCmd(cmd))
    return;

  if (autoBrakeActive && isForwardCmd(cmd))
  {
    forceStopAll();
    return;
  }

  if (cmd == 'S')
  {
    if (currentCmd != 'S' || waitingDeadtime)
    {
      forceStopAll();
    }
    return;
  }

  if (cmd == currentCmd && !waitingDeadtime)
    return;

  if (currentCmd == 'S')
  {
    waitingDeadtime = false;
    currentCmd = cmd;
    currentSpeed = min(SPEED_MIN, targetSpeed);
    lastRampMs = millis();
    gerakMotor(currentCmd, currentSpeed);
    telemetryDirty = true;
    return;
  }

  gerakMotor('S', 0);
  currentSpeed = 0;
  pendingCmd = cmd;
  waitingDeadtime = true;
  deadtimeStartMs = millis();
  telemetryDirty = true;
}

void applySpeedCommand(const uint8_t *payload, size_t length)
{
  char buf[8];
  size_t copyLen = min(length - 1, sizeof(buf) - 1);
  memcpy(buf, payload + 1, copyLen);
  buf[copyLen] = '\0';

  int val = atoi(buf);
  int clamped = constrain(val, SPEED_MIN, SPEED_MAX_LIMIT);
  if (clamped != targetSpeed)
  {
    targetSpeed = clamped;
    telemetryDirty = true;
    if (currentCmd != 'S' && !waitingDeadtime)
    {
      currentSpeed = targetSpeed;
      gerakMotor(currentCmd, currentSpeed);
    }
  }
}

void applyUltrasonicCommand(const uint8_t *payload, size_t length)
{
  bool nextState = (length >= 2) ? (payload[1] != '0') : !ultrasonicEnabled;
  if (nextState == ultrasonicEnabled)
    return;

  ultrasonicEnabled = nextState;
  if (!ultrasonicEnabled)
  {
    autoBrakeActive = false;
    lastDistanceCm = 0;
  }
  else
  {
    lastSensorMs = millis() - SENSOR_INTERVAL_MS;
  }
  telemetryDirty = true;
}

void updateMotorRamp(unsigned long now)
{
  if (waitingDeadtime)
  {
    if (now - deadtimeStartMs >= DIR_CHANGE_DEADTIME_MS)
    {
      waitingDeadtime = false;
      currentCmd = pendingCmd;
      pendingCmd = 'S';
      currentSpeed = min(SPEED_MIN, targetSpeed);
      lastRampMs = now;
      gerakMotor(currentCmd, currentSpeed);
      telemetryDirty = true;
    }
    return;
  }

  if (currentCmd == 'S')
    return;

  if (currentSpeed < targetSpeed && (now - lastRampMs >= RAMP_INTERVAL_MS))
  {
    lastRampMs = now;
    currentSpeed = min(currentSpeed + RAMP_STEP, targetSpeed);
    gerakMotor(currentCmd, currentSpeed);
  }
}

void sendTelemetry(unsigned long now)
{
  if (connectedMask == 0)
    return;
  if (!telemetryDirty && (now - lastTelemetryMs < TELEMETRY_INTERVAL_MS))
    return;

  lastTelemetryMs = now;
  telemetryDirty = false;

  char buf[44];
  snprintf(buf, sizeof(buf), "T:%ld,%d,%d,%c,%d",
           lastDistanceCm, targetSpeed, autoBrakeActive ? 1 : 0, currentCmd, ultrasonicEnabled ? 1 : 0);
  webSocket.broadcastTXT(buf);
}

// ==================== CALLBACK WEBSOCKET ====================
void webSocketEvent(uint8_t num, WStype_t type, uint8_t *payload, size_t length)
{
  switch (type)
  {
  case WStype_CONNECTED:
    if (num < 32)
    {
      if (connectedMask == 0)
      {
        startConnectBlink();
      }
      connectedMask |= (1UL << num);
    }
    forceStopAll();
    break;

  case WStype_DISCONNECTED:
    if (num < 32)
    {
      connectedMask &= ~(1UL << num);
    }
    if (connectedMask == 0)
    {
      forceStopAll();
    }
    break;

  case WStype_TEXT:
  case WStype_BIN:
    if (length == 0)
      return;
    if ((payload[0] == 'V' || payload[0] == 'v') && length >= 2)
    {
      applySpeedCommand(payload, length);
    }
    else if (payload[0] == 'U' || payload[0] == 'u')
    {
      applyUltrasonicCommand(payload, length);
    }
    else
    {
      applyIncomingCommand((char)payload[0]);
    }
    break;

  default:
    break;
  }
}

// ==================== SETUP & LOOP ====================
void setup()
{
  Serial.begin(115200);

  pinMode(IN1, OUTPUT);
  pinMode(IN2, OUTPUT);
  pinMode(IN3, OUTPUT);
  pinMode(IN4, OUTPUT);
  gerakMotor('S', 0);

  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);
  pinMode(BUZZER_PIN, OUTPUT);
  analogWrite(BUZZER_PIN, 0);
  pinMode(LED1_PIN, OUTPUT);
  pinMode(LED2_PIN, OUTPUT);
  pinMode(POT_PIN, INPUT);

  // Setup Wi-Fi Access Point (IP default ESP32 AP: 192.168.4.1, daya pancar & latensi optimal)
  WiFi.mode(WIFI_AP);
  WiFi.setSleep(false);
  WiFi.softAP(AP_SSID, AP_PASS, AP_CHANNEL, 0, 2);
  WiFi.setTxPower(WIFI_POWER_19_5dBm);

  Serial.print("Wi-Fi AP aktif! SSID: ");
  Serial.println(AP_SSID);
  Serial.print("Buka di browser: http://");
  Serial.println(WiFi.softAPIP());

  // Web server port 80 untuk menyajikan WebCarController langsung dari ESP32
  server.on("/", HTTP_GET, []()
            { server.send_P(200, "text/html", INDEX_HTML); });
  server.onNotFound([]()
                    {
    server.sendHeader("Location", "/", true);
    server.send(302, "text/plain", ""); });
  server.begin();

  // WebSocket server port 81 dengan heartbeat fail-safe
  webSocket.begin();
  webSocket.onEvent(webSocketEvent);
  webSocket.enableHeartbeat(1500, 500, 2);

  // Indikator boot selesai (2x kedip lembut)
  for (int i = 0; i < 2; i++)
  {
    analogWrite(BUZZER_PIN, BUZZER_VOL_PWM);
    digitalWrite(LED1_PIN, HIGH);
    digitalWrite(LED2_PIN, HIGH);
    delay(50);
    analogWrite(BUZZER_PIN, 0);
    digitalWrite(LED1_PIN, LOW);
    digitalWrite(LED2_PIN, LOW);
    delay(70);
  }
}

void loop()
{
  unsigned long now = millis();

  webSocket.loop();
  server.handleClient();

  updateUltrasonic(now);
  webSocket.loop(); // Cek ulang segera setelah pulseIn agar perintah mendadak tetap 0 delay

  updateMotorRamp(now);
  updateIndicators(now);
  sendTelemetry(now);
}
