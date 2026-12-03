#include <WiFi.h>
#include <HTTPClient.h>
#include <WiFiClientSecure.h>
#include "DHTesp.h"

const int DHT_PIN = 15;
DHTesp dht;

// Apps Script ka Web app URL yahan paste karo.
// URL /exec par end hona chahiye. ThingSpeak API key yahan mat likho.
const char* SCRIPT_URL = "https://script.google.com/macros/s/AKfycbwnEPI_gWcOa39nAOroXAv3lhjzz1Q0k0QaYZJxt9WHKswx7BkuWUAB_0FwpjtFO7txPA/exec";

void connectWiFi() {
  Serial.print("Connecting to Wi-Fi");
  WiFi.begin("Wokwi-GUEST", "", 6);

  int attempts = 0;
  while (WiFi.status() != WL_CONNECTED && attempts < 30) {
    delay(500);
    Serial.print(".");
    attempts++;
  }

  Serial.println();

  if (WiFi.status() == WL_CONNECTED) {
    Serial.print("Connected. IP address: ");
    Serial.println(WiFi.localIP());
  } else {
    Serial.println("Wi-Fi connection failed");
  }
}

void setup() {
  Serial.begin(115200);
  dht.setup(DHT_PIN, DHTesp::DHT22);
  connectWiFi();
}

void loop() {
  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("Wi-Fi disconnected. Reconnecting...");
    connectWiFi();
  }

  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("No Wi-Fi. Retrying in 20 seconds.");
    delay(20000);
    return;
  }

  TempAndHumidity reading = dht.getTempAndHumidity();

  if (isnan(reading.temperature) || isnan(reading.humidity)) {
    Serial.println("Sensor read failed");
    delay(20000);
    return;
  }

  Serial.print("Sending temperature: ");
  Serial.print(reading.temperature, 1);
  Serial.print(" C, humidity: ");
  Serial.print(reading.humidity, 1);
  Serial.println(" %");

  WiFiClientSecure client;
  client.setInsecure();  // Wokwi demo: HTTPS certificate verify nahi hota

  HTTPClient http;
  http.setFollowRedirects(HTTPC_STRICT_FOLLOW_REDIRECTS);

  String url = String(SCRIPT_URL)
             + "?temp=" + String(reading.temperature, 1)
             + "&humidity=" + String(reading.humidity, 1);

  if (http.begin(client, url)) {
    int responseCode = http.GET();
    String response = http.getString();

    Serial.print("HTTP response code: ");
    Serial.println(responseCode);
    Serial.print("ThingSpeak entry ID (0 means not saved): ");
    Serial.println(response);

    http.end();
  } else {
    Serial.println("Could not start HTTPS request");
  }

  delay(20000);
}
