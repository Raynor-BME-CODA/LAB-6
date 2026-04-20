#include <WiFi.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>
#include <DHT.h>

#include "env.h"

#define LED_PIN 2
#define DHTPIN 4
#define DHTTYPE DHT22

DHT dht(DHTPIN, DHTTYPE);

unsigned long lastRequest = 0;
const unsigned long interval = 5000;

void connectWiFi()
{
    Serial.print("Connecting to WiFi");

    WiFi.begin(WIFI_SSID, WIFI_PASS);

    while (WiFi.status() != WL_CONNECTED)
    {
        delay(500);
        Serial.print(".");
    }

    Serial.println();
    Serial.println("WiFi Connected");
}

void setup()
{
    Serial.begin(115200);

    pinMode(LED_PIN, OUTPUT);

    dht.begin();

    connectWiFi();
}

void getLightState()
{
    if (WiFi.status() != WL_CONNECTED)
    {
        Serial.println("WiFi not connected");
        return;
    }

    HTTPClient http;

    String url =
        String(SERVER_BASE_URL) + "/api/light";

    http.begin(url);

    http.addHeader("api-key", API_KEY);

    int responseCode = http.GET();

    Serial.print("GET Response Code: ");
    Serial.println(responseCode);

    if (responseCode == 200)
    {
        String payload = http.getString();

        Serial.println(payload);

        DynamicJsonDocument doc(1024);

        deserializeJson(doc, payload);

        bool light = doc["light"];

        if (light)
        {
            digitalWrite(LED_PIN, HIGH);
            Serial.println("LED ON");
        }
        else
        {
            digitalWrite(LED_PIN, LOW);
            Serial.println("LED OFF");
        }
    }
    else
    {
        Serial.println("Failed to GET light state");
    }

    http.end();
}

void sendTemperature(float temp)
{
    if (WiFi.status() != WL_CONNECTED)
    {
        Serial.println("WiFi not connected");
        return;
    }

    HTTPClient http;

    String url =
        String(SERVER_BASE_URL) + "/api/temp";

    http.begin(url);

    http.addHeader("api-key", API_KEY);
    http.addHeader(
        "Content-Type",
        "application/json"
    );

    DynamicJsonDocument doc(1024);

    doc["temp"] = temp;

    String requestBody;

    serializeJson(doc, requestBody);

    int responseCode =
        http.PUT(requestBody);

    Serial.print("PUT Response Code: ");
    Serial.println(responseCode);

    http.end();
}

void loop()
{
    if (millis() - lastRequest >= interval)
    {
        lastRequest = millis();

        float temperature =
            dht.readTemperature();

        if (isnan(temperature))
        {
            Serial.println(
                "Failed to read temperature"
            );
            return;
        }

        Serial.print("Temperature: ");
        Serial.println(temperature);

        getLightState();

        sendTemperature(temperature);
    }
}