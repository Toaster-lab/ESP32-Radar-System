#include <WiFi.h>
#include <WebServer.h>
#include <WebSocketsServer.h>  // Library Manager: "WebSockets" by Markus Sattler
#include <ESP32Servo.h>

const char* ssid = ":)";
const char* password = ":)";

#define TRIG_PIN 4
#define ECHO_PIN 5
#define SERVO_PIN 6

const int MIN_ANGLE = 15;
const int MAX_ANGLE = 165;
const int STEP = 2;                      // smaller steps = smoother sweep
const int NUM_POINTS = (MAX_ANGLE - MIN_ANGLE) / STEP + 1;
const unsigned long STEP_INTERVAL = 50;  // ms per step (HC-SR04 wants at least ~50 ms between pings)
const unsigned long ECHO_TIMEOUT = 12000; // us, about 2 m range. Shorter timeout = less blocking

WebServer server(80);
WebSocketsServer ws(81);
Servo myServo;

int pos = MIN_ANGLE;
int dir = STEP;
float distances[NUM_POINTS];
bool wifiOk = false;

const char PAGE[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html>
<head>
<meta name="viewport" content="width=device-width, initial-scale=1">
<meta charset="utf-8">
<title>ESP32 Radar</title>
<style>
  body { margin: 0; background: #000; color: #3f3; font-family: monospace; text-align: center; }
  canvas { width: 100%; max-width: 800px; }
</style>
</head>
<body>
<h2>ESP32-S3 Radar</h2>
<canvas id="c" width="800" height="440"></canvas>
<p id="info">connecting...</p>
<script>
const MAX_CM = 200;      // anything farther is not drawn
const FADE_MS = 4000;    // how long a detected point stays visible
const c = document.getElementById('c');
const ctx = c.getContext('2d');
const cx = 400, cy = 420, R = 380;

const points = {};       // angle -> { cm, t }
let targetAngle = 90;
let shownAngle = 90;
let direction = 1;
let lastText = '';

function toXY(angle, r) {
  const a = angle * Math.PI / 180;
  return [cx + r * Math.cos(a), cy - r * Math.sin(a)];
}

function connect() {
  const ws = new WebSocket('ws://' + location.hostname + ':81/');
  ws.onopen = () => { document.getElementById('info').textContent = 'connected'; };
  ws.onmessage = (e) => {
    const [a, cm] = e.data.split(',').map(Number);
    if (a !== targetAngle) direction = Math.sign(a - targetAngle);
    targetAngle = a;
    points[a] = { cm: cm, t: performance.now() };
    lastText = 'Angle: ' + a + '°   Distance: ' + (cm > 0 ? cm.toFixed(1) + ' cm' : 'out of range');
  };
  ws.onclose = () => {
    document.getElementById('info').textContent = 'connection lost, retrying...';
    setTimeout(connect, 1000);
  };
}

function drawGrid() {
  ctx.strokeStyle = '#0a4';
  ctx.fillStyle = '#0a4';
  ctx.lineWidth = 1;
  ctx.font = '14px monospace';
  for (let i = 1; i <= 4; i++) {
    const r = R * i / 4;
    ctx.beginPath();
    ctx.arc(cx, cy, r, Math.PI, 2 * Math.PI);
    ctx.stroke();
    ctx.fillText((MAX_CM * i / 4) + ' cm', cx + r - 50, cy - 6);
  }
  for (let a = 0; a <= 180; a += 30) {
    const [x, y] = toXY(a, R);
    ctx.beginPath();
    ctx.moveTo(cx, cy);
    ctx.lineTo(x, y);
    ctx.stroke();
  }
}

function frame(now) {
  ctx.fillStyle = '#000';
  ctx.fillRect(0, 0, c.width, c.height);
  drawGrid();

  // glide towards the last received angle instead of jumping
  shownAngle += (targetAngle - shownAngle) * 0.2;

  // fading trail behind the sweep line
  for (let i = 12; i >= 0; i--) {
    const a = shownAngle - direction * i * 1.5;
    const [x, y] = toXY(a, R);
    ctx.strokeStyle = 'rgba(51, 255, 51, ' + (1 - i / 13) * 0.6 + ')';
    ctx.lineWidth = i === 0 ? 3 : 2;
    ctx.beginPath();
    ctx.moveTo(cx, cy);
    ctx.lineTo(x, y);
    ctx.stroke();
  }

  // detected points fade out over time
  for (const a in points) {
    const p = points[a];
    const age = now - p.t;
    if (p.cm <= 0 || p.cm > MAX_CM || age > FADE_MS) continue;
    const [x, y] = toXY(Number(a), p.cm / MAX_CM * R);
    ctx.fillStyle = 'rgba(255, 60, 60, ' + (1 - age / FADE_MS) + ')';
    ctx.beginPath();
    ctx.arc(x, y, 5, 0, 2 * Math.PI);
    ctx.fill();
  }

  if (lastText) document.getElementById('info').textContent = lastText;
  requestAnimationFrame(frame);
}

connect();
requestAnimationFrame(frame);
</script>
</body>
</html>
)rawliteral";

float measureDistance() {
  digitalWrite(TRIG_PIN, LOW);
  delayMicroseconds(2);
  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG_PIN, LOW);

  long duration = pulseIn(ECHO_PIN, HIGH, ECHO_TIMEOUT);
  if (duration == 0) return -1;
  return duration * 0.0343 / 2.0;
}

void handleRoot() {
  server.send_P(200, "text/html; charset=utf-8", PAGE);
}

void onWsEvent(uint8_t num, WStype_t type, uint8_t* payload, size_t length) {
  if (type == WStype_CONNECTED) {
    // send the whole current sweep to a new browser so it doesn't start empty
    char msg[24];
    for (int i = 0; i < NUM_POINTS; i++) {
      snprintf(msg, sizeof(msg), "%d,%.1f", MIN_ANGLE + i * STEP, distances[i]);
      ws.sendTXT(num, msg);
    }
  }
}

void setup() {
  Serial.begin(115200);
  delay(2000);

  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);

  myServo.setPeriodHertz(50);
  myServo.attach(SERVO_PIN, 500, 2400);
  myServo.write(pos);

  for (int i = 0; i < NUM_POINTS; i++) distances[i] = -1;

  Serial.println("Starting Wi-Fi...");
  WiFi.mode(WIFI_STA);
  WiFi.setSleep(false);  // WiFi power saving adds random 100+ ms delays
  WiFi.begin(ssid, password);

  int attempts = 0;
  while (WiFi.status() != WL_CONNECTED && attempts < 20) {
    delay(500);
    Serial.print(".");
    attempts++;
  }

  if (WiFi.status() == WL_CONNECTED) {
    wifiOk = true;
    Serial.println("\nConnected!");
    Serial.print("Open this in your browser: http://");
    Serial.println(WiFi.localIP());

    server.on("/", handleRoot);
    server.begin();
    ws.begin();
    ws.onEvent(onWsEvent);
    Serial.println("Web server and WebSocket started!");
  } else {
    Serial.println("\nWi-Fi connection failed!");
  }
}

void loop() {
  if (wifiOk) {
    server.handleClient();
    ws.loop();
  }

  static unsigned long last = 0;
  if (millis() - last >= STEP_INTERVAL) {
    last = millis();

    float d = measureDistance();
    distances[(pos - MIN_ANGLE) / STEP] = d;

    char msg[24];
    snprintf(msg, sizeof(msg), "%d,%.1f", pos, d);
    if (wifiOk) ws.broadcastTXT(msg);  // push right away, no waiting for the browser to ask

    pos += dir;
    if (pos >= MAX_ANGLE || pos <= MIN_ANGLE) dir = -dir;
    myServo.write(pos);
  }
}
