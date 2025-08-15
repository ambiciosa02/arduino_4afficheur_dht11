#include <DHT.h>

// === CONFIGURATION DHT11 ===
#define DHTPIN 2
#define DHTTYPE DHT11
DHT dht(DHTPIN, DHTTYPE);

// === PINS REGISTRE A DÉCALAGE 74HC595 ===
const int data = 3;   // DS
const int latch = 4;  // ST_CP
const int clock = 5;  // SH_CP

// === PINS POUR LES 4 AFFICHEURS ===
int digitPins[] = {8, 9, 10, 11}; // De gauche à droite (1000, 100, 10, 1)

// === SEGMENTS POUR LES CHIFFRES 0-9 (ANODE COMMUNE) ===
byte digits[] = {
  0b0111111, // 0
  0b0000110, // 1
  0b1011011, // 2
  0b1001111, // 3
  0b1100110, // 4
  0b1101101, // 5
  0b1111101, // 6
  0b0000111, // 7
  0b1111111, // 8
  0b1101111  // 9
};

unsigned long lastPrint = 0;
const unsigned long printInterval = 2000; // Affichage toutes les 2 sec

void setup() {
  pinMode(data, OUTPUT);
  pinMode(clock, OUTPUT);
  pinMode(latch, OUTPUT);

  for (int i = 0; i < 4; i++) {
    pinMode(digitPins[i], OUTPUT);
    digitalWrite(digitPins[i], HIGH); // Éteindre tous les afficheurs
  }

  Serial.begin(9600);
  dht.begin();
}

void loop() {
  float temperature = dht.readTemperature(); // °C

  if (!isnan(temperature)) {
    // Affichage de la température avec 2 décimales
    displayNumber(temperature);

    // Affichage dans le moniteur série toutes les 2 secondes
    if (millis() - lastPrint > printInterval) {
      Serial.print("Température : ");
      Serial.print(temperature, 2); // Afficher 2 décimales
      Serial.println(" °C");
      lastPrint = millis();
    }
  } else {
    displayError();

    if (millis() - lastPrint > printInterval) {
      Serial.println("Erreur : capteur DHT11 non détecté !");
      lastPrint = millis();
    }
  }
}

// === AFFICHER UN NOMBRE SUR 4 DIGITS AVEC 2 CHIFFRES DÉCIMAUX ===
void displayNumber(float temp) {
  // Multiplier la température par 100 pour conserver les décimales sous forme entière
  int tempInt = (int)(temp * 100); // Exemple : 26.70 → 2670
  
  // Extraction des chiffres
  int chiffres[4] = {
    (tempInt / 1000) % 10,  // Milliers (2)
    (tempInt / 100) % 10,   // Centaines (6)
    (tempInt / 10) % 10,    // Dizaine (7)
    tempInt % 10            // Unité (0)
  };

  // Inverser l'ordre des chiffres pour afficher de droite à gauche
  for (int i = 3; i >= 0; i--) {
    eteindreTous();

    byte seg = digits[chiffres[i]];

    // Ajouter le point décimal après le 2ᵉ chiffre (les unités)
    if (i == 1) {
      seg |= 0b10000000; // Ajouter le point décimal sur le troisième afficheur
    }

    digitalWrite(latch, LOW);
    shiftOut(data, clock, MSBFIRST, seg);
    digitalWrite(latch, HIGH);

    digitalWrite(digitPins[3 - i], LOW); // Activer l’afficheur courant
    delay(2);
    digitalWrite(digitPins[3 - i], HIGH); // L’éteindre ensuite
  }
}

// === ÉTEINDRE TOUS LES AFFICHEURS ===
void eteindreTous() {
  for (int i = 0; i < 4; i++) {
    digitalWrite(digitPins[i], HIGH); // HIGH = éteint (anode commune)
  }
}

// === AFFICHE DES TIRETS EN CAS D'ERREUR ===
void displayError() {
  byte seg = 0b0000001; // Segment du tiret "-"
  for (int i = 0; i < 4; i++) {
    eteindreTous();
    digitalWrite(latch, LOW);
    shiftOut(data, clock, MSBFIRST, seg);
    digitalWrite(latch, HIGH);

    digitalWrite(digitPins[i], LOW);
    delay(2);
    digitalWrite(digitPins[i], HIGH);
  }
}
