#include <WiFi.h>
#include <PubSubClient.h>
#include <DHT.h>

#define DHT_PIN     4
#define DHT_TYPE    DHT22
#define LED_VERTE   2
#define LED_ROUGE   5
#define BOUTON      18

const char* WIFI_SSID     = "Wokwi-GUEST";
const char* WIFI_PASSWORD = "";
const char* MQTT_BROKER   = "broker.hivemq.com";
const int   MQTT_PORT     = 1883;
const char* MQTT_TOPIC    = "iotmonitor/Elassad-Hiba/temperature";
const char* DEVICE_ID     = "esp32-labo-01";

const float SEUIL_BAS  = 20.0;
const float SEUIL_HAUT = 30.0;
const float TEMP_TEST  = 35.0;  
WiFiClient espClient;
PubSubClient mqtt(espClient);
DHT dht(DHT_PIN, DHT_TYPE);

bool modeTest = false;
bool dernierEtatBouton = HIGH;
unsigned long dernierAppui = 0;
unsigned long dernierCycle = 0;

void connecterWiFi() {
  Serial.print("Connexion Wi-Fi");
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println();
  Serial.println("Wi-Fi connecté");
}

void connecterMQTT() {
  while (!mqtt.connected()) {
    Serial.print("Connexion MQTT");
    String clientId = "esp32-" + String(random(0, 9999));
    if (mqtt.connect(clientId.c_str())) {
      Serial.println();
      Serial.println("MQTT connecté");
    } else {
      Serial.print(" échec, code : ");
      Serial.println(mqtt.state());
      delay(2000);
    }
  }
}

void verifierBouton() {
  bool etat = digitalRead(BOUTON);
 
  if (etat == LOW && dernierEtatBouton == HIGH && millis() - dernierAppui > 200) {
    modeTest = !modeTest;
    dernierAppui = millis();
    Serial.println(modeTest ? ">>> MODE TEST D'ALERTE activé"
                            : ">>> MODE NORMAL activé");
  }
  dernierEtatBouton = etat;
}

void setup() {
  Serial.begin(115200);
  pinMode(LED_VERTE, OUTPUT);
  pinMode(LED_ROUGE, OUTPUT);
  pinMode(BOUTON, INPUT_PULLUP);
  dht.begin();

  connecterWiFi();
  mqtt.setServer(MQTT_BROKER, MQTT_PORT);
}

void loop() {
  if (!mqtt.connected()) connecterMQTT();
  mqtt.loop();

  verifierBouton(); 
  if (millis() - dernierCycle >= 2000) {
    dernierCycle = millis();

    float temperature = dht.readTemperature();
    float humidite    = dht.readHumidity();

    if (isnan(temperature) || isnan(humidite)) {
      Serial.println("Erreur de lecture du capteur DHT22");
      return;
    }

    if (modeTest) temperature = TEMP_TEST;

    bool alerte = temperature > SEUIL_HAUT;
    bool normal = (temperature >= SEUIL_BAS && temperature <= SEUIL_HAUT);

    digitalWrite(LED_VERTE, normal ? HIGH : LOW);
    digitalWrite(LED_ROUGE, alerte ? HIGH : LOW);

    Serial.print("Température : ");
    Serial.print(temperature);
    Serial.print(" °C | Humidité : ");
    Serial.print(humidite);
    Serial.println(" %");

    if (alerte) {
      Serial.println("!!! ALERTE : température supérieure à 30 °C !!!");
    }

    String message = "{\"deviceId\":\"" + String(DEVICE_ID) + "\"," +
                     "\"temperature\":" + String(temperature, 1) + "," +
                     "\"unit\":\"C\"," +
                     "\"alert\":" + (alerte ? "true" : "false") + "}";

    mqtt.publish(MQTT_TOPIC, message.c_str());
    Serial.print("Publié sur ");
    Serial.print(MQTT_TOPIC);
    Serial.print(" : ");
    Serial.println(message);
  }
}