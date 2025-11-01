#include <LiquidCrystal.h>
#include <paj7620.h>
#include <Wire.h>
#include <Servo.h>
#include <Keypad.h>

// Initialisation de l'écran LCD
LiquidCrystal lcd(8, 9, 2, 3, 5, 6);

// Définition des servomoteurs pour les volets
Servo servoV1, servoS;

// Variables pour stocker les mesures actuelles et statistiques
float speed, temp, hum, lum;
float maxSpeed = 0, minSpeed = 100000, maxTemp = 0, minTemp = 100000, maxHum = 0, minHum = 100000, maxLum = 0, minLum = 100000;
float sumSpeed = 0, sumTemp = 0, sumHum = 0, sumLum = 0;
int countMeasures = 0;

// Variables pour la navigation des pages
int currentPage = 0; // 0 pour la page d'accueil, 1 pour la vitesse, etc.
unsigned long lastPageTime = 0; // Temps de la dernière rotation de la page d'accueil
const unsigned long pageTime = 15000; // 15 secondes par page

// Configuration du clavier
const byte ROWS = 4; // Quatre rangées
const byte COLS = 3; // Trois colonnes
char keys[ROWS][COLS] = {
  {'1','2','3'},
  {'4','5','6'},
  {'7','8','9'},
  {'*','0','#'}
};

byte rowPins[ROWS] = {25, 26, 27, 28}; // Connecter aux pins du Arduino
byte colPins[COLS] = {22,23, 24};
Keypad keypad = Keypad( makeKeymap(keys), rowPins, colPins, ROWS, COLS);

void setup() {
  Serial.begin(9600);
  lcd.begin(16, 2); // Configure le LCD pour 16 colonnes et 2 lignes
  Wire.begin();

  // Attacher les servomoteurs aux pins
  servoV1.attach(7);
  servoS.attach(4);

  // Initialiser les servos en position fermée (90 degrés)
  servoV1.write(90);
  servoS.write(90);

  // Initialiser le capteur de gestes
  if (paj7620Init() == 0) {
    Serial.println("Gesture Sensor initialized successfully!");
  } else {
    Serial.println("Error initializing Gesture Sensor!");
  }

  lastPageTime = millis();
}

void loop() {
  uint8_t gesture = 0;
  paj7620ReadReg(0x43, 1, &gesture);

  // Gestion des gestes pour changer de page
  if (gesture == GES_LEFT_FLAG) {
    currentPage = (currentPage + 1) % 5; // Circuler entre 5 pages
    lastPageTime = millis(); // Réinitialiser le timer pour la page d'accueil
  } else if (gesture == GES_UP_FLAG) {
    currentPage = 0; // Retour à la page d'accueil
    lastPageTime = millis();
  }

  // Gestion du clavier
  char key = keypad.getKey();
  if (key) {
    switch (key) {
      case '1':
        toggleServo(servoV1);
        break;
      case '*':
        toggleServo(servoS);
        break;
    }
  }

  // Lire les données des capteurs
  if (Serial.available()) {
    String message = Serial.readStringUntil('\n');
    int firstComma = message.indexOf(',');
    int secondComma = message.indexOf(',', firstComma + 1);
    int thirdComma = message.indexOf(',', secondComma + 1);
    speed = message.substring(0, firstComma).toFloat();
    lum = message.substring(firstComma + 1, secondComma).toFloat();
    hum = message.substring(secondComma + 1, thirdComma).toFloat();
    temp = message.substring(thirdComma + 1).toFloat();

    // Mise à jour des statistiques
    updateStatistics(speed, temp, hum, lum);

    // Mise à jour automatique des volets en fonction des conditions
    controlShutters();
  }

  // Affichage basé sur la page actuelle
  switch (currentPage) {
    case 0: displayHomePage(); break;
    case 1: displayDetailPage(speed, maxSpeed, minSpeed, sumSpeed / countMeasures, "Vitesse"); break;
    case 2: displayDetailPage(temp, maxTemp, minTemp, sumTemp / countMeasures, "Temp"); break;
    case 3: displayDetailPage(hum, maxHum, minHum, sumHum / countMeasures, "Hum"); break;
    case 4: displayDetailPage(lum, maxLum, minLum, sumLum / countMeasures, "Lum"); break;
  }

  delay(100); // Délai pour réduire le clignotement de l'écran LCD
}

void toggleServo(Servo& servo) {
  int pos = servo.read();
  if (pos == 90) {
    servo.write(0); // Ouvrir le volet
  } else {
    servo.write(90); // Fermer le volet
  }
}

void controlShutters() {
  // Contrôle automatique basé sur la température pour V1 et l'humidité pour S
  if (temp > 25 && !servoV1.read()) {
    servoV1.write(0); // Ouvrir si la température est élevée
  } else if (temp <= 25 && servoV1.read() == 0) {
    servoV1.write(90); // Fermer si la température est basse
  }

  if (lum > 70 && !servoS.read()) {
    servoS.write(90); // Fermer si lum est élevée
  } else if (lum <= 70 && servoS.read() == 90) {
    servoS.write(0); // Ouvrir si lum est basse
  }
}

void updateStatistics(float newSpeed, float newTemp, float newHum, float newLum) {
  maxSpeed = max(maxSpeed, newSpeed);
  minSpeed = min(minSpeed, newSpeed);
  sumSpeed += newSpeed;

  maxTemp = max(maxTemp, newTemp);
  minTemp = min(minTemp, newTemp);
  sumTemp += newTemp;

  maxHum = max(maxHum, newHum);
  minHum = min(minHum, newHum);
  sumHum += newHum;

  maxLum = max(maxLum, newLum);
  minLum = min(minLum, newLum);
  sumLum += newLum;

  countMeasures++;
}

void displayHomePage() {
  lcd.clear();
  unsigned long currentTime = millis();
  int homePageSection = (currentTime - lastPageTime) / pageTime;

  switch (homePageSection % 4) {
    case 0: lcd.print("Speed: "); lcd.print(speed); lcd.print("km/h"); break;
    case 1: lcd.print("Temp: "); lcd.print(temp); lcd.print("°C"); break;
    case 2: lcd.print("Hum: "); lcd.print(hum); lcd.print("%"); break;
    case 3: lcd.print("Lum: "); lcd.print(lum); lcd.print("%"); break;
  }
  lcd.setCursor(0, 1);
  lcd.print("V1:"); lcd.print(servoV1.read() == 0 ? "O" : "F");
  lcd.print(" S:"); lcd.print(servoS.read() == 0 ? "O" : "F");
}

void displayDetailPage(float currentValue, float maxValue, float minValue, float averageValue, const String& label) {
  lcd.clear();
  lcd.print(label);
  lcd.print(":");
  lcd.print(currentValue);
  lcd.setCursor(0, 1);
  lcd.print("+");
  lcd.print(maxValue);
  lcd.print(" -");
  lcd.print(minValue);
  lcd.print(" ~");
  lcd.print(averageValue);
}
