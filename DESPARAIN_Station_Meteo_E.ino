#include <DHT.h>
#include <DHT_U.h>

// Définition des pins et types
#define DHTPIN 4
#define DHTTYPE DHT22
#define INTERRUPT_PIN 2
#define ANALOG_PIN A0

// Objets
DHT dht(DHTPIN, DHTTYPE);

// Variables pour le capteur de fréquence
volatile unsigned long pulseCount = 0;
unsigned long lastTime = 0;
unsigned long measureInterval = 1000;
float frequency = 0;
float speed = 0;

// Variables pour le capteur analogique
int sensorValue = 0;
float pourc = 0;

// Variables pour le capteur DHT
float temp = 0;
float hum = 0;

// Routine d'interruption pour compter les impulsions
void countPulse() {
  pulseCount++;
}

void setup() {
  Serial.begin(9600); // Assurez-vous que cette vitesse de transmission correspond à celle configurée sur les XBee
  
  // Configuration pour le comptage des impulsions
  pinMode(INTERRUPT_PIN, INPUT);
  attachInterrupt(digitalPinToInterrupt(INTERRUPT_PIN), countPulse, RISING);
  
  // Initialisation du capteur DHT
  dht.begin();
}

void loop() {
  unsigned long currentTime = millis();

  // Mesure et transmission pour le capteur de fréquence
  if (currentTime - lastTime >= measureInterval) {
    detachInterrupt(digitalPinToInterrupt(INTERRUPT_PIN));
    frequency = ((float)pulseCount / (float)(currentTime - lastTime)) * 1000.0;
    speed = frequency / 1.77;
    Serial.print(speed);
    pulseCount = 0;
    lastTime = currentTime;
    attachInterrupt(digitalPinToInterrupt(INTERRUPT_PIN), countPulse, RISING);
  }
  
  // Mesure et transmission pour le capteur analogique
  sensorValue = analogRead(ANALOG_PIN);
  pourc = sensorValue * (-0.10309278) + 103.0927835;
  Serial.print(",");
  Serial.print(pourc);
  
  // Mesure et transmission pour le capteur DHT
  hum = dht.readHumidity();
  temp = dht.readTemperature();
  if (isnan(hum) || isnan(temp)) {
    Serial.print(",Error:DHT");
  } else {
    Serial.print(",");
    Serial.print(hum);
    Serial.print(",");
    Serial.print(temp);
  }
  
  Serial.println(); // Envoie toutes les données dans une ligne complète
  delay(1000); // Délai pour permettre une lecture stable des capteurs
}
