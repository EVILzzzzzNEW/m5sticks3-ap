#include <M5Unified.h>
#include <WiFi.h>
#include "esp_wifi.h"
#include "esp_netif.h"

const char* AP_SSID = "Free Wi-Fi";
const char* AP_PASS = ""; // Пустая строка = открытая сеть без пароля

bool apRunning = false;
String lastConnectedIP = "Waiting...";
int connectedCount = 0;
unsigned long lastCheckTime = 0;

void drawUI() {
  M5.Display.fillScreen(TFT_BLACK);
  M5.Display.setTextSize(1);
  M5.Display.setTextColor(TFT_WHITE, TFT_BLACK);

  if (!apRunning) {
    // Экран ожидания
    M5.Display.setTextColor(TFT_CYAN, TFT_BLACK);
    M5.Display.setCursor(10, 10);
    M5.Display.setTextSize(2);
    M5.Display.println("Wi-Fi AP");

    M5.Display.setTextSize(1);
    M5.Display.setTextColor(TFT_LIGHTGREY, TFT_BLACK);
    M5.Display.setCursor(10, 45);
    M5.Display.println("SSID: Free Wi-Fi");

    // Рисуем кнопку "Начать" (Start)
    M5.Display.fillRoundRect(10, 75, M5.Display.width() - 20, 45, 8, TFT_DARKGREEN);
    M5.Display.drawRoundRect(10, 75, M5.Display.width() - 20, 45, 8, TFT_GREEN);
    M5.Display.setTextColor(TFT_WHITE, TFT_DARKGREEN);
    M5.Display.setTextSize(2);
    M5.Display.setCursor(35, 90);
    M5.Display.println("START");
  } else {
    // Активная точка доступа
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

    // Блок отображения IP
    M5.Display.drawLine(0, 65, M5.Display.width(), 65, TFT_DARKGREY);
    M5.Display.setCursor(10, 75);
    M5.Display.setTextColor(TFT_CYAN, TFT_BLACK);
    M5.Display.println("Client IP:");

    M5.Display.setCursor(10, 92);
    M5.Display.setTextSize(2);
    M5.Display.setTextColor(TFT_WHITE, TFT_BLACK);
    M5.Display.println(lastConnectedIP);

    // Подсказка внизу
    M5.Display.setTextSize(1);
    M5.Display.setTextColor(TFT_RED, TFT_BLACK);
    M5.Display.setCursor(10, M5.Display.height() - 18);
    M5.Display.println("[BtnA] STOP AP");
  }
}

void checkConnectedClients() {
  wifi_sta_list_t wifi_sta_list;
  esp_netif_sta_list_t netif_sta_list;

  memset(&wifi_sta_list, 0, sizeof(wifi_sta_list));
  memset(&netif_sta_list, 0, sizeof(netif_sta_list));

  esp_wifi_ap_get_sta_list(&wifi_sta_list);
  esp_netif_get_sta_list(&wifi_sta_list, &netif_sta_list);

  int currentCount = netif_sta_list.num;
  String newIP = "Waiting...";

  if (currentCount > 0) {
    // Берем IP последнего подключившегося устройства в списке
    esp_netif_sta_info_t station = netif_sta_list.sta[currentCount - 1];
    IPAddress ip(station.ip.addr);
    newIP = ip.toString();
  }

  // Перерисовываем экран только если что-то изменилось
  if (currentCount != connectedCount || newIP != lastConnectedIP) {
    connectedCount = currentCount;
    lastConnectedIP = newIP;
    drawUI();
  }
}

void setup() {
  auto cfg = M5.config();
  M5.begin(cfg);

  M5.Display.setRotation(1); // Горизонтальная ориентация (если нужно вертикально, поменяйте на 0)
  M5.Display.setBrightness(100);

  WiFi.mode(WIFI_OFF);
  drawUI();
}

void loop() {
  M5.update();

  // Нажатие на главную кнопку (BtnA) запускает или останавливает точку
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
    }
    drawUI();
  }

  // Если точка запущена, проверяем клиентов каждые 500 мс
  if (apRunning && (millis() - lastCheckTime > 500)) {
    lastCheckTime = millis();
    checkConnectedClients();
  }

  delay(20);
}
