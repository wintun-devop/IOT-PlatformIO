#include <Arduino.h>
#include <LittleFS.h>
#include <WebServer.h>
#include <WiFi.h>
#include <FS.h>

#include "wifi_credentials.h"

constexpr uint16_t WEB_SERVER_PORT = 80;
WebServer server(WEB_SERVER_PORT);
String networkIp;

// GPIOs available on a standard ESP32-WROOM/ESP32-D0WD board.
constexpr uint8_t STATUS_PINS[] = {0, 25, 26, 32, 33, 34, 35, 36, 37, 39};

void showIpAddress(const IPAddress &ipAddress)
{
    networkIp = ipAddress.toString();
    Serial.print("IP address: ");
    Serial.println(networkIp);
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
    Serial.begin(115200);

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
    server.handleClient();
}
