#include <WiFi.h>
#include <PubSubClient.h>
#include <DHT.h>

// Broches
const int PIN_DHT = 4;            // capteur de temperature
const int PIN_LDR = 34;           // capteur de luminosite
const int PIN_LAMPE = 18;         // LED jaune
const int PIN_VENTILATEUR = 23;   // LED bleue

// Seuils : deux valeurs par equipement pour eviter le clignotement
const float TEMP_ON  = 25.0;      // ventilateur ON au-dessus de 25 C
const float TEMP_OFF = 24.0;      // ventilateur OFF en dessous de 24 C
const float LUX_ON   = 300.0;     // lampe ON en dessous de 300 lux
const float LUX_OFF  = 350.0;     // lampe OFF au-dessus de 350 lux

// Reseau : Wi-Fi virtuel de Wokwi et broker MQTT public
const char* WIFI_NOM = "Wokwi-GUEST";
const char* BROKER = "broker.hivemq.com";
const int PORT_MQTT = 1883;

// Sujets MQTT (debut unique, car le broker est public)
const char* SUJET_TEMPERATURE = "domotique-2i2s-k7x4/temperature";
const char* SUJET_LUMINOSITE  = "domotique-2i2s-k7x4/luminosite";
const char* SUJET_VENTILATEUR = "domotique-2i2s-k7x4/ventilateur";
const char* SUJET_LAMPE       = "domotique-2i2s-k7x4/lampe";

// Etat actuel des equipements
bool ventilateur = false;
bool lampe = false;

unsigned long derniereMesure = 0;
unsigned long dernierEssai = 0;

DHT dht(PIN_DHT, DHT22);
WiFiClient wifi;
PubSubClient mqtt(wifi);

// Convertit la valeur lue (0 a 4095) en lux
float lireLux() {
  int brut = analogRead(PIN_LDR);
  brut = constrain(brut, 1, 4094);                       // evite la division par zero
  float resistance = 10000.0 * brut / (4095.0 - brut);   // resistance du capteur
  return pow(50000.0 * pow(10, 0.7) / resistance, 1 / 0.7);
}

void setup() {
  Serial.begin(115200);
  pinMode(PIN_LAMPE, OUTPUT);
  pinMode(PIN_VENTILATEUR, OUTPUT);
  dht.begin();

  // Test : les 2 LED s'allument 2 secondes au demarrage
  digitalWrite(PIN_LAMPE, HIGH);
  digitalWrite(PIN_VENTILATEUR, HIGH);
  delay(2000);
  digitalWrite(PIN_LAMPE, LOW);
  digitalWrite(PIN_VENTILATEUR, LOW);

  WiFi.begin(WIFI_NOM, "", 6);          // pas de mot de passe, canal 6
  mqtt.setServer(BROKER, PORT_MQTT);
}

// Se connecte au broker ; un essai toutes les 5 secondes
void verifierConnexion() {
  if (mqtt.connected() || WiFi.status() != WL_CONNECTED) return;
  if (dernierEssai != 0 && millis() - dernierEssai < 5000) return;
  dernierEssai = millis();

  String identifiant = "esp32-" + String(random(0xFFFFFF), HEX);
  if (mqtt.connect(identifiant.c_str())) Serial.println("MQTT connecte");
  else Serial.printf("MQTT echec, code %d\n", mqtt.state());
}

// Decide si chaque equipement doit etre ON ou OFF
void appliquerRegles(float temperature, float lux) {
  // Si la lecture a echoue (nan), le ventilateur garde son etat
  if (!isnan(temperature)) {
    if (temperature > TEMP_ON)  ventilateur = true;
    if (temperature < TEMP_OFF) ventilateur = false;
  }
  if (lux < LUX_ON)  lampe = true;
  if (lux > LUX_OFF) lampe = false;

  digitalWrite(PIN_VENTILATEUR, ventilateur ? HIGH : LOW);
  digitalWrite(PIN_LAMPE, lampe ? HIGH : LOW);
}

// Envoie les mesures et les etats au broker
void publier(float temperature, float lux) {
  if (!mqtt.connected()) return;
  if (!isnan(temperature)) mqtt.publish(SUJET_TEMPERATURE, String(temperature, 1).c_str());
  mqtt.publish(SUJET_LUMINOSITE, String(lux, 0).c_str());
  mqtt.publish(SUJET_VENTILATEUR, ventilateur ? "ON" : "OFF");
  mqtt.publish(SUJET_LAMPE, lampe ? "ON" : "OFF");
}

void loop() {
  verifierConnexion();
  mqtt.loop();                          // garde la connexion MQTT active

  if (millis() - derniereMesure >= 2000) {
    derniereMesure = millis();
    float temperature = dht.readTemperature();
    float lux = lireLux();
    appliquerRegles(temperature, lux);
    publier(temperature, lux);

    Serial.printf("Temperature : %.1f C | Luminosite : %.0f lux | Ventilateur : %s | Lampe : %s | MQTT : %s\n",
                  temperature, lux, ventilateur ? "ON" : "OFF", lampe ? "ON" : "OFF",
                  mqtt.connected() ? "OK" : "non connecte");
  }
  delay(10);
}
