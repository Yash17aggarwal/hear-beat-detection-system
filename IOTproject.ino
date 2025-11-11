#define BLYNK_TEMPLATE_ID "TMPL3zlzo32JU"
#define BLYNK_TEMPLATE_NAME "Heart beat sensor"
#define BLYNK_AUTH_TOKEN "8mhpAijHQh9HFkFBt0DGt-L2xzr3bzev"

#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <ESP8266WiFi.h>
#include <BlynkSimpleEsp8266.h>

char auth[] = BLYNK_AUTH_TOKEN;
char ssid[] = "yash_aggarwal";
char pass[] = "12345678";

#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, -1);

#define PULSE_PIN A0

int rawSignal = 0;
int filtered = 0;
int prevSignal = 0;
int threshold = 530;
unsigned long lastBeatTime = 0;
float bpm = 0;

int heartRadius = 6;
bool growing = true;

// ECG GRAPH
void drawECG() {
  display.drawLine(0, 20, 30, 20, SSD1306_WHITE);
  display.drawLine(30, 20, 35, 10, SSD1306_WHITE);
  display.drawLine(35, 10, 40, 30, SSD1306_WHITE);
  display.drawLine(40, 30, 50, 15, SSD1306_WHITE);
  display.drawLine(50, 15, 60, 20, SSD1306_WHITE);
  display.drawLine(60, 20, 70, 20, SSD1306_WHITE);
  display.drawLine(70, 20, 90, 10, SSD1306_WHITE);
  display.drawLine(90, 10, 110, 30, SSD1306_WHITE);
  display.drawLine(110, 30, 128, 20, SSD1306_WHITE);
}

// HEART GRAPHIC
void drawDynamicHeart(int x, int y, int radius) {
  display.fillCircle(x - radius / 2, y - radius / 2, radius / 2, SSD1306_WHITE);
  display.fillCircle(x + radius / 2, y - radius / 2, radius / 2, SSD1306_WHITE);
  display.fillTriangle(x - radius, y, x + radius, y, x, y + radius + 2, SSD1306_WHITE);
}

void setup() {
  Serial.begin(115200);
  Blynk.begin(auth, ssid, pass);

  if (!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) {
    Serial.println("OLED failed");
    while (1);
  }

  // ✅ WELCOME SCREEN (one time only)
  display.clearDisplay();
  display.setTextSize(2);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(10, 20);
  display.println("Heartbeat");
  display.setCursor(25, 45);
  display.println("Monitor");
  display.display();
  delay(2000);  // show welcome message once
}

void loop() {
  Blynk.run();

  rawSignal = analogRead(PULSE_PIN);
  filtered = (filtered * 8 + rawSignal * 2) / 10;


  


  unsigned long now = millis();

  // ✅ You told me not to change this logic
  if (filtered > threshold && prevSignal <= threshold) {
    unsigned long timeDiff = now - lastBeatTime;

    if (timeDiff > 300 && timeDiff < 2000) {
      bpm = 60000.0 / timeDiff;
      Serial.print("BPM: ");
      Serial.println(bpm);
      Blynk.virtualWrite(V0, bpm);

      if (bpm < 60) {
        Blynk.logEvent("low_heart_rate", "⚠️ Heart rate too low!");
      } else if (bpm > 120) {
        Blynk.logEvent("high_heart_rate", "⚠️ Heart rate too high!");
      }
    }

    lastBeatTime = now;
  }
  // ✅ Send BPM to Blynk graph at fixed rate (smooth graph)
static unsigned long lastBPMGraphUpdate = 0;
if (millis() - lastBPMGraphUpdate > 200) {   // update every 200ms
  Blynk.virtualWrite(V1, bpm);               // V1: BPM graph
  lastBPMGraphUpdate = millis();
}


  prevSignal = filtered;

  // ✅ OLED DISPLAY (clean, readable)
  display.clearDisplay();

  // ECG at top
  drawECG();

  // Heart animation in the center
  drawDynamicHeart(64, 28, heartRadius);

  // BPM at the bottom
  display.setTextSize(2);
  display.setCursor(10, 45);
  display.print("BPM:");
  display.setCursor(70, 45);
  display.print((int)bpm);

  display.display();

  // Heart animation logic
  if (growing)
    heartRadius++;
  else
    heartRadius--;

  if (heartRadius >= 8) growing = false;
  if (heartRadius <= 5) growing = true;

  delay(30);
}
