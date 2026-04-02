#include <WiFi.h>
#include <HTTPClient.h>
#include <WebServer.h>
#include <SPIFFS.h>
#include <ArduinoJson.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

// OLED
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, -1);

// WIFI
const char* ssid = "UNIFI_IDO1";
const char* password = "42Bidules!";

WebServer server(80);

// ACTIONNEURS
#define RELAY_PIN 5
#define LED_PIN 4
#define BUZZER_PIN 18

// OLED
void showMessage(String msg) {
    display.clearDisplay();
    display.setCursor(0,0);
    display.setTextSize(1);
    display.setTextColor(SSD1306_WHITE);
    display.println(msg);
    display.display();
}

// WIFI
void connectWiFi() {
    int attempt = 0;

    while (WiFi.status() != WL_CONNECTED) {
        WiFi.begin(ssid, password);
        showMessage("Connexion WiFi...");
        delay(5000);

        if (WiFi.status() != WL_CONNECTED) {
            attempt++;
            showMessage("Erreur WiFi");

            if (attempt == 1) delay(15000);
            else if (attempt == 2) delay(30000);
            else delay(45000);
        }
    }

    Serial.println("WiFi connecté !");
    Serial.println(WiFi.localIP());

    showMessage("IP:\n" + WiFi.localIP().toString());
}

// DATA
void handleData() {

    HTTPClient http;
    http.begin("https://reqres.in/api/users/2");

    int httpCode = http.GET();
    int temperature = random(20, 100);
    int pressure = random(50, 120);
    int vibration = random(0, 10);

    JsonDocument doc;

    if (httpCode == 200) {
        String payload = http.getString();

        doc["api"] = payload; // données serveur
    }

    doc["temperature"] = temperature;
    doc["pressure"] = pressure;
    doc["vibration"] = vibration;

    String json;
    serializeJson(doc, json);

    server.send(200, "application/json", json);

    http.end();
}

// ACTION
void handleAction() {

    Serial.println(" /action appelée");

    int temp = server.arg("temp").toInt();
    int vib = server.arg("vib").toInt();
    int pres = server.arg("pres").toInt();

    String action = "NORMAL";

    if (temp > 70) {
        digitalWrite(RELAY_PIN, LOW);
        digitalWrite(BUZZER_PIN, HIGH);
        action = "ARRET MACHINE (SURCHAUFFE)";
    }
    else if (vib > 7) {
        digitalWrite(LED_PIN, HIGH);
        action = "ALERTE VIBRATION";
    }
    else if (pres > 100) {
        action = "PRESSION ELEVEE";
    }
    else {
        digitalWrite(RELAY_PIN, HIGH);
        digitalWrite(LED_PIN, LOW);
        digitalWrite(BUZZER_PIN, LOW);
    }

    JsonDocument doc;
    doc["action"] = action;

    String json;
    serializeJson(doc, json);

    showMessage(action);

    server.send(200, "application/json", json);
}

// FICHIERS
void handleRoot() {
    Serial.println(" / appelée");

    File file = SPIFFS.open("/index.html", "r");

    if (!file) {
        server.send(500, "text/plain", "index.html introuvable");
        return;
    }

    server.streamFile(file, "text/html");
    file.close();

    showMessage("Utilisateur connecte");
}

void handleJS() {
    Serial.println(" script.js chargé");

    File file = SPIFFS.open("/script.js", "r");

    if (!file) {
        server.send(500, "text/plain", "script.js introuvable");
        return;
    }

    server.streamFile(file, "application/javascript");
    file.close();
}

// SETUP
void setup() {
    Serial.begin(115200);

    Wire.begin();

    pinMode(RELAY_PIN, OUTPUT);
    pinMode(LED_PIN, OUTPUT);
    pinMode(BUZZER_PIN, OUTPUT);

    if (!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) {
        Serial.println("Erreur OLED");
        while(true);
    }

    if (!SPIFFS.begin(true)) {
        Serial.println("Erreur SPIFFS !");
        return;
    }

    connectWiFi();

    server.on("/", handleRoot);
    server.on("/script.js", handleJS);
    server.on("/data", handleData);
    server.on("/action", handleAction);

    // DEBUG 404
    server.onNotFound([]() {
        Serial.println(" Route inconnue !");
        server.send(404, "text/plain", "Route inconnue");
    });

    server.begin();
    Serial.println("Serveur démarré !");
}

// LOOP
void loop() {
    server.handleClient();
}