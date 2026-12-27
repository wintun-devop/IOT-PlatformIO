#include <Arduino.h>
#include <ESP8266WebServer.h>
#include <ESP8266WiFi.h>
#include <LittleFS.h>

#include "wifi_credentials.h"

constexpr uint16_t WEB_SERVER_PORT = 8085;
ESP8266WebServer server(WEB_SERVER_PORT);

// GPIO numbers exposed by the NodeMCU ESP8266 board.
constexpr uint8_t STATUS_PINS[] = {0, 1, 2, 3, 4, 5, 12, 13, 14, 15, 16};

const char *pinLabel(uint8_t pin)
{
    switch (pin)
    {
    case 0: return "D3";
    case 1: return "TX";
    case 2: return "D4";
    case 3: return "RX";
    case 4: return "D2";
    case 5: return "D1";
    case 12: return "D6";
    case 13: return "D7";
    case 14: return "D5";
    case 15: return "D8";
    case 16: return "D0";
    default: return "";
    }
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
        if (i > 0) response += ',';
        const uint8_t pin = STATUS_PINS[i];
        response += "{\"gpio\":";
        response += String(pin);
        response += ",\"label\":\"";
        response += pinLabel(pin);
        response += "\",\"level\":";
        response += String(digitalRead(pin) ? 1 : 0);
        response += '}';
    }
    response += "],\"analog\":";
    response += String(analogRead(A0));
    response += '}';
    server.send(200, "application/json", response);
}

void showNetworkAddress(const IPAddress &address)
{
    Serial.print("Open http://");
    Serial.print(address);
    Serial.print(':');
    Serial.println(WEB_SERVER_PORT);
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
        Serial.println();
        Serial.print("Connected. ");
        showNetworkAddress(WiFi.localIP());
        return;
    }

    Serial.println("\nWi-Fi connection failed; starting fallback access point.");
    WiFi.mode(WIFI_AP);
    WiFi.softAP(FALLBACK_AP_SSID, FALLBACK_AP_PASSWORD);
    Serial.print("Connect to Wi-Fi network '");
    Serial.print(FALLBACK_AP_SSID);
    Serial.println("'.");
    showNetworkAddress(WiFi.softAPIP());
}

void setup()
{
    Serial.begin(115200);

    if (!LittleFS.begin())
        Serial.println("LittleFS mount failed");

    connectWiFi();

    server.on("/", HTTP_GET, serveIndex);
    server.on("/api/gpio", HTTP_GET, sendGpioStatus);
    server.onNotFound([] { server.send(404, "text/plain", "Not found"); });
    server.begin();
    Serial.println("Web server started on port 8085");
}

void loop()
{
    server.handleClient();
}

