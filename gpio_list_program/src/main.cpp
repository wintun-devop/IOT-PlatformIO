#include <Arduino.h>
#include <LittleFS.h>
#include <M5Unified.h>
#include <WebServer.h>
#include <WiFi.h>

#include "wifi_credentials.h"

constexpr uint16_t WEB_SERVER_PORT = 80;
WebServer server(WEB_SERVER_PORT);
String networkIp;

// These pins are safe and useful to report without reconfiguring the board's
// display, sensors, buttons, or power-control pins.
constexpr uint8_t STATUS_PINS[] = {0, 25, 26, 32, 33, 34, 35, 36, 37, 39};

void updateDeviceDisplay()
{
    M5.Display.fillScreen(TFT_BLACK);
    M5.Display.setCursor(8, 8);
    M5.Display.setTextColor(TFT_WHITE, TFT_BLACK);
    M5.Display.setTextSize(2);
    M5.Display.println("GPIO List");
    M5.Display.setTextSize(1);
    M5.Display.println("M5StickC Plus2");

    if (!networkIp.isEmpty())
    {
        M5.Display.setCursor(8, 52);
        M5.Display.printf("IP: %s", networkIp.c_str());
        M5.Display.setCursor(8, 68);
        M5.Display.println("Open in browser");
    }
}

void showIpAddress(const IPAddress &ipAddress)
{
    networkIp = ipAddress.toString();
    updateDeviceDisplay();
}

void serveIndex()
{
    File index = LittleFS.open("/index.html", "r");
    if (!index)
    {
        server.send(500, "text/plain", "index.html was not found on LittleFS. Upload the filesystem image.");
        return;
    }

    server.streamFile(index, "text/html");
    index.close();
}

void sendGpioStatus()
{
    String response = "{\"pins\":[";
    for (size_t i = 0; i < sizeof(STATUS_PINS); ++i)
    {
        if (i > 0)
        {
            response += ',';
        }
        const uint8_t pin = STATUS_PINS[i];
        response += "{\"gpio\":";
        response += String(pin);
        response += ",\"level\":";
        response += String(digitalRead(pin) ? 1 : 0);
        response += '}';
    }
    response += "]}";
    server.send(200, "application/json", response);
}

void setupWebServer()
{
    server.on("/", HTTP_GET, serveIndex);
    server.on("/api/gpio", HTTP_GET, sendGpioStatus);
    server.onNotFound([] {
        server.send(404, "text/plain", "Not found");
    });
    server.begin();
}

void connectWiFi()
{
    WiFi.mode(WIFI_STA);
    WiFi.begin(WIFI_SSID, WIFI_PASSWORD);

    Serial.print("Connecting to Wi-Fi");
    const unsigned long start = millis();
    while (WiFi.status() != WL_CONNECTED && millis() - start < 15000)
    {
        delay(500);
        Serial.print('.');
    }

    if (WiFi.status() == WL_CONNECTED)
    {
        showIpAddress(WiFi.localIP());
        Serial.println();
        Serial.print("Connected. Open http://");
        Serial.println(WiFi.localIP());
        return;
    }

    Serial.println("\nWi-Fi connection failed; starting fallback access point.");
    WiFi.mode(WIFI_AP);
    WiFi.softAP(FALLBACK_AP_SSID, FALLBACK_AP_PASSWORD);
    showIpAddress(WiFi.softAPIP());
    Serial.print("Connect to Wi-Fi network '");
    Serial.print(FALLBACK_AP_SSID);
    Serial.print("' and open http://");
    Serial.println(WiFi.softAPIP());
}

void setup()
{
    auto config = M5.config();
    M5.begin(config);
    Serial.begin(115200);
    M5.Display.setRotation(1);
    updateDeviceDisplay();

    if (!LittleFS.begin(true))
    {
        Serial.println("LittleFS mount failed");
    }

    connectWiFi();
    setupWebServer();
    Serial.println("Web server started on port 80");
}

void loop()
{
    M5.update();
    server.handleClient();
}