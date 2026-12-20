#include <M5Unified.h>
#include <WiFi.h>

const char* AP_SSID = "Free Wi-Fi";
const char* AP_PASS = ""; // Открытая сеть без пароля

bool apRunning = false;
String lastConnectedIP = "Waiting...";
int connectedCount = 0;
bool needRedraw = true;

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
    if (connectedCount == 0) {
      lastConnectedIP = "Waiting...";
    }
    needRedraw = true;
  }
}

void drawUI() {
  M5.Display.fillScreen(TFT_BLACK);
  M5.Display.setTextSize(1);
  M5.Display.setTextColor(TFT_WHITE, TFT_BLACK);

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
  drawUI();
}

void loop() {
  M5.update();

  if (M5.BtnA.wasPressed()) {
    if (!apRunning) {
      WiFi.mode(WIFI_AP);
      WiFi.softAP(AP_SSID, AP_PASS);
      apRunning = true;
      connectedCount = 0;
      lastConnectedIP = "Waiting...";
    } else {
      WiFi.softAPdisconnect(true);
      WiFi.mode(WIFI_OFF);
      apRunning = false;
      connectedCount = 0;
      lastConnectedIP = "Waiting...";
    }
    needRedraw = true;
  }

  if (needRedraw) {
    needRedraw = false;
    drawUI();
  }

  delay(20);
}
