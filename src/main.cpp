#include <M5Unified.h>
#include <WiFi.h>
#include <DNSServer.h>
#include <WebServer.h>
#include "photo.h"

const char* AP_SSID = "Free Wi-Fi";
const char* AP_PASS = "";

const byte DNS_PORT = 53;
DNSServer dnsServer;
WebServer server(80);

bool apRunning = false;
String lastConnectedIP = "Waiting...";
int connectedCount = 0;
bool needRedraw = true;

const char HTML_PAGE[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html>
<head>
  <meta name="viewport" content="width=device-width, initial-scale=1.0">
  <meta charset="UTF-8">
  <title>Free Wi-Fi</title>
  <style>
    body { margin: 0; background: #000; display: flex; justify-content: center; align-items: center; min-height: 100vh; }
    img { max-width: 100%; max-height: 100vh; height: auto; display: block; }
  </style>
</head>
<body>
  <img src="/photo.jpg" alt="photo">
</body>
</html>
)rawliteral";

void handleRoot() {
  server.send(200, "text/html", HTML_PAGE);
}

void handlePhoto() {
  server.sendHeader("Cache-Control", "max-age=86400");
  server.send_P(200, "image/jpeg", (const char*)PHOTO_JPG, PHOTO_JPG_LEN);
}

void onWiFiEvent(arduino_event_id_t event, arduino_event_info_t info) {
  if (event == ARDUINO_EVENT_WIFI_AP_STACONNECTED) {
    connectedCount = WiFi.softAPgetStationNum();
    needRedraw = true;
  } else if (event == ARDUINO_EVENT_WIFI_AP_STAIPASSIGNED) {
    IPAddress ip(info.wifi_ap_staipassigned.ip.addr);
    lastConnectedIP = ip.toString();
    connectedCount = WiFi.softAPgetStationNum();
    needRedraw = true;
  } else if (event == ARDUINO_EVENT_WIFI_AP_STADISCONNECTED) {
    connectedCount = WiFi.softAPgetStationNum();
    if (connectedCount == 0) lastConnectedIP = "Waiting...";
    needRedraw = true;
  }
}

void drawUI() {
  M5.Display.fillScreen(TFT_BLACK);
  M5.Display.setTextSize(1);

  if (!apRunning) {
    M5.Display.setTextColor(TFT_CYAN, TFT_BLACK);
    M5.Display.setCursor(10, 10);
    M5.Display.setTextSize(2);
    M5.Display.println("Wi-Fi AP");

    M5.Display.setTextSize(1);
    M5.Display.setTextColor(TFT_LIGHTGREY, TFT_BLACK);
    M5.Display.setCursor(10, 45);
    M5.Display.println("SSID: Free Wi-Fi");

    M5.Display.fillRoundRect(10, 75, M5.Display.width() - 20, 45, 8, TFT_DARKGREEN);
    M5.Display.drawRoundRect(10, 75, M5.Display.width() - 20, 45, 8, TFT_GREEN);
    M5.Display.setTextColor(TFT_WHITE, TFT_DARKGREEN);
    M5.Display.setTextSize(2);
    M5.Display.setCursor(35, 90);
    M5.Display.println("START");
  } else {
    M5.Display.setTextColor(TFT_GREEN, TFT_BLACK);
    M5.Display.setCursor(10, 8);
    M5.Display.setTextSize(2);
    M5.Display.println("AP ACTIVE");

    M5.Display.setTextSize(1);
    M5.Display.setTextColor(TFT_YELLOW, TFT_BLACK);
    M5.Display.setCursor(10, 32);
    M5.Display.printf("SSID: %s\n", AP_SSID);

    M5.Display.setTextColor(TFT_WHITE, TFT_BLACK);
    M5.Display.setCursor(10, 48);
    M5.Display.printf("Clients: %d\n", connectedCount);

    M5.Display.drawLine(0, 65, M5.Display.width(), 65, TFT_DARKGREY);
    M5.Display.setCursor(10, 75);
    M5.Display.setTextColor(TFT_CYAN, TFT_BLACK);
    M5.Display.println("Client IP:");

    M5.Display.setCursor(10, 92);
    M5.Display.setTextSize(2);
    M5.Display.setTextColor(TFT_WHITE, TFT_BLACK);
    M5.Display.println(lastConnectedIP);

    M5.Display.setTextSize(1);
    M5.Display.setTextColor(TFT_RED, TFT_BLACK);
    M5.Display.setCursor(10, M5.Display.height() - 18);
    M5.Display.println("[BtnA] STOP AP");
  }
}

void setup() {
  auto cfg = M5.config();
  M5.begin(cfg);
  M5.Display.setRotation(1);
  M5.Display.setBrightness(100);

  WiFi.onEvent(onWiFiEvent);
  WiFi.mode(WIFI_OFF);

  // Роуты веб-сервера + редирект всех остальных запросов (Captive Portal)
  server.on("/", handleRoot);
  server.on("/photo.jpg", handlePhoto);
  server.onNotFound(handleRoot);

  drawUI();
}

void loop() {
  M5.update();

  if (M5.BtnA.wasPressed()) {
    if (!apRunning) {
      WiFi.mode(WIFI_AP);
      WiFi.softAP(AP_SSID, AP_PASS);
      dnsServer.start(DNS_PORT, "*", WiFi.softAPIP());
      server.begin();
      apRunning = true;
      connectedCount = 0;
      lastConnectedIP = "Waiting...";
    } else {
      dnsServer.stop();
      server.stop();
      WiFi.softAPdisconnect(true);
      WiFi.mode(WIFI_OFF);
      apRunning = false;
      connectedCount = 0;
      lastConnectedIP = "Waiting...";
    }
    needRedraw = true;
  }

  if (apRunning) {
    dnsServer.processNextRequest();
    server.handleClient();
  }

  if (needRedraw) {
    needRedraw = false;
    drawUI();
  }

  delay(5);
}
