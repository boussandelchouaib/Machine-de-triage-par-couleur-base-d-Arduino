/*
 * Machine de triage par couleur - Arduino UNO + capteur TCS230/TCS3200
 * ---------------------------------------------------------------------
 * Projet de fin de cycle - Licence Electronique, Université de Jijel (2024-2025)
 * Auteurs : Keddam Yahia, Bousendal Chouaib, Bouhanika Idris
 *
 * Fonctionnement :
 *   1. Calibration sur un objet BLANC (appui sur le bouton, broche D10).
 *   2. Lecture des 3 canaux R, G, B du TCS230 (période du signal de sortie).
 *   3. Conversion en intensité relative (1.0 = blanc de référence).
 *   4. Classification : canal dominant parmi R, G, B.
 *   5. LED de la couleur allumée, servomoteur correspondant activé,
 *      compteur mis à jour sur l'écran LCD I2C.
 *
 * Bibliothèques (Gestionnaire de bibliothèques de l'IDE Arduino) :
 *   - "LiquidCrystal I2C" (Frank de Brabander)
 *   - "Servo" (incluse par défaut)
 */

#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <Servo.h>

// ===================== BROCHAGE =====================
// Capteur TCS230
const uint8_t PIN_S0  = 2;
const uint8_t PIN_S1  = 3;
const uint8_t PIN_S2  = 4;
const uint8_t PIN_S3  = 8;
const uint8_t PIN_OUT = 9;

// Bouton de calibration (entre D10 et GND, résistance pull-up interne)
const uint8_t PIN_BUTTON = 10;

// Index des couleurs : 0 = Rouge, 1 = Vert, 2 = Bleu
const uint8_t SERVO_PINS[3] = {5, 6, 7};
const uint8_t LED_PINS[3]   = {11, 12, 13};
const char    COLOR_CHARS[3] = {'R', 'G', 'B'};

// ===================== PARAMETRES =====================
const int SERVO_REST_POS[3]   = {0, 0, 0};
const int SERVO_ACTIVE_POS[3] = {90, 90, 90};
const uint8_t SERVO_STEP_DELAY_MS = 10;
const unsigned int SERVO_HOLD_MS  = 300;

const uint8_t       SAMPLE_COUNT      = 7;      // mesures par canal (moyenne tronquée)
const unsigned long PULSE_TIMEOUT_US  = 30000UL; // évite le blocage de pulseIn()
const uint8_t       FILTER_SETTLE_MS  = 10;     // stabilisation après changement de filtre
const unsigned int  DETECTION_DELAY_MS = 50;

// Seuils de classification (à ajuster expérimentalement)
const float   MIN_INTENSITY    = 0.25;  // en dessous : pas d'objet (fond noir)
const float   DOMINANCE_RATIO  = 1.4;   // canal dominant >= 1.4 x le second canal
const uint8_t CONFIRM_READINGS = 3;     // lectures identiques consécutives requises

const uint8_t STACK_SIZE = 12;          // nombre d'objets par pile

const bool DEBUG_SERIAL = true;

// ===================== ETAT =====================
Servo colorServos[3];
LiquidCrystal_I2C lcd(0x27, 16, 2);     // essayer 0x3F si l'écran reste vide

unsigned long whiteReference[3] = {1, 1, 1}; // périodes mesurées sur le blanc
uint8_t counts[3] = {0, 0, 0};
uint8_t stacks[3] = {1, 1, 1};

int8_t  lastColor    = -1;
uint8_t stableCount  = 0;
bool    objectHandled = false;

// ===================== PROTOTYPES =====================
void calibrateWithWhite();
unsigned long readChannel(bool s2, bool s3);
unsigned long getFilteredReading();
void readIntensities(float out[3]);
int8_t classifyColor(const float in[3]);
void processColor(uint8_t colorIndex);
void sweepServo(uint8_t index, int target);
void activateServo(uint8_t index);
void updateLCD();

// ===================== SETUP =====================
void setup() {
  if (DEBUG_SERIAL) Serial.begin(9600);

  pinMode(PIN_S0, OUTPUT);
  pinMode(PIN_S1, OUTPUT);
  pinMode(PIN_S2, OUTPUT);
  pinMode(PIN_S3, OUTPUT);
  pinMode(PIN_OUT, INPUT);
  pinMode(PIN_BUTTON, INPUT_PULLUP);

  // Echelle de fréquence 20 % : S0 = HIGH, S1 = LOW (recommandé pour Arduino)
  digitalWrite(PIN_S0, HIGH);
  digitalWrite(PIN_S1, LOW);

  for (uint8_t i = 0; i < 3; i++) {
    pinMode(LED_PINS[i], OUTPUT);
    digitalWrite(LED_PINS[i], LOW);
    colorServos[i].attach(SERVO_PINS[i]);
    colorServos[i].write(SERVO_REST_POS[i]);
  }

  lcd.init();
  lcd.backlight();
  lcd.print(F("Calibrating..."));
  delay(500);

  calibrateWithWhite();

  lcd.clear();
  lcd.print(F("System Ready"));
  delay(1000);
  updateLCD();
}

// ===================== BOUCLE PRINCIPALE =====================
void loop() {
  float in[3];
  readIntensities(in);

  float maxV = max(in[0], max(in[1], in[2]));

  if (DEBUG_SERIAL) {
    Serial.print(F("Intensites R:")); Serial.print(in[0], 2);
    Serial.print(F(" G:"));           Serial.print(in[1], 2);
    Serial.print(F(" B:"));           Serial.println(in[2], 2);
  }

  // Aucun objet devant le capteur : on réarme la détection
  if (maxV < MIN_INTENSITY) {
    objectHandled = false;
    lastColor = -1;
    stableCount = 0;
    delay(DETECTION_DELAY_MS);
    return;
  }

  // L'objet courant a déjà été trié : attendre qu'il quitte la zone
  if (objectHandled) {
    delay(DETECTION_DELAY_MS);
    return;
  }

  int8_t c = classifyColor(in);
  if (c >= 0 && c == lastColor) {
    stableCount++;
  } else {
    lastColor = c;
    stableCount = (c >= 0) ? 1 : 0;
  }

  if (c >= 0 && stableCount >= CONFIRM_READINGS) {
    processColor((uint8_t)c);
    objectHandled = true;
    lastColor = -1;
    stableCount = 0;
  }

  delay(DETECTION_DELAY_MS);
}

// ===================== CALIBRATION =====================
void calibrateWithWhite() {
  lcd.clear();
  lcd.print(F("Place WHITE"));
  lcd.setCursor(0, 1);
  lcd.print(F("and press button"));

  while (digitalRead(PIN_BUTTON) != LOW) {
    delay(10);
  }
  delay(200); // anti-rebond

  whiteReference[0] = readChannel(LOW,  LOW);   // Rouge
  whiteReference[1] = readChannel(HIGH, HIGH);  // Vert
  whiteReference[2] = readChannel(LOW,  HIGH);  // Bleu

  for (uint8_t i = 0; i < 3; i++) {
    if (whiteReference[i] == 0) whiteReference[i] = 1; // évite division par zéro
  }

  if (DEBUG_SERIAL) {
    Serial.print(F("Reference blanc (us) R:")); Serial.print(whiteReference[0]);
    Serial.print(F(" G:")); Serial.print(whiteReference[1]);
    Serial.print(F(" B:")); Serial.println(whiteReference[2]);
  }

  lcd.clear();
  lcd.print(F("Calibration OK"));
  delay(1000);
}

// ===================== LECTURE CAPTEUR =====================
// Sélection du filtre (S2,S3) : LL=Rouge, LH=Bleu, HL=Clair, HH=Vert
unsigned long readChannel(bool s2, bool s3) {
  digitalWrite(PIN_S2, s2);
  digitalWrite(PIN_S3, s3);
  delay(FILTER_SETTLE_MS);
  return getFilteredReading();
}

// Moyenne tronquée (on retire la valeur min et la valeur max)
unsigned long getFilteredReading() {
  unsigned long readings[SAMPLE_COUNT];

  for (uint8_t i = 0; i < SAMPLE_COUNT; i++) {
    unsigned long v = pulseIn(PIN_OUT, LOW, PULSE_TIMEOUT_US);
    readings[i] = (v == 0) ? PULSE_TIMEOUT_US : v; // timeout = très sombre
    delay(5);
  }

  unsigned long minVal = readings[0];
  unsigned long maxVal = readings[0];
  unsigned long total  = 0;
  for (uint8_t i = 0; i < SAMPLE_COUNT; i++) {
    if (readings[i] < minVal) minVal = readings[i];
    if (readings[i] > maxVal) maxVal = readings[i];
    total += readings[i];
  }
  return (total - minVal - maxVal) / (SAMPLE_COUNT - 2);
}

// Intensité relative : plus la période est courte, plus la lumière est forte.
// intensité = période_blanc / période_mesurée  (1.0 = aussi clair que le blanc)
void readIntensities(float out[3]) {
  unsigned long p[3];
  p[0] = readChannel(LOW,  LOW);
  p[1] = readChannel(HIGH, HIGH);
  p[2] = readChannel(LOW,  HIGH);

  for (uint8_t i = 0; i < 3; i++) {
    if (p[i] == 0) p[i] = 1;
    out[i] = (float)whiteReference[i] / (float)p[i];
  }
}

// ===================== CLASSIFICATION =====================
// Retourne 0 (R), 1 (G), 2 (B) ou -1 (indéterminé)
int8_t classifyColor(const float in[3]) {
  uint8_t best = 0;
  for (uint8_t i = 1; i < 3; i++) {
    if (in[i] > in[best]) best = i;
  }

  float second = 0;
  for (uint8_t i = 0; i < 3; i++) {
    if (i != best && in[i] > second) second = in[i];
  }

  if (in[best] >= MIN_INTENSITY && in[best] >= second * DOMINANCE_RATIO) {
    return (int8_t)best;
  }
  return -1;
}

// ===================== ACTION =====================
void processColor(uint8_t colorIndex) {
  digitalWrite(LED_PINS[colorIndex], HIGH);

  counts[colorIndex]++;
  if (counts[colorIndex] > STACK_SIZE) {
    counts[colorIndex] = 1;
    stacks[colorIndex]++;
    lcd.clear();
    lcd.print(F("New Stack "));
    lcd.print(COLOR_CHARS[colorIndex]);
    lcd.print(stacks[colorIndex]);
    delay(1000);
  }

  activateServo(colorIndex);
  digitalWrite(LED_PINS[colorIndex], LOW);
  updateLCD();
}

// Déplacement progressif du servo vers la position cible
void sweepServo(uint8_t index, int target) {
  int pos = colorServos[index].read();
  while (pos != target) {
    pos += (pos < target) ? 1 : -1;
    colorServos[index].write(pos);
    delay(SERVO_STEP_DELAY_MS);
  }
}

void activateServo(uint8_t index) {
  sweepServo(index, SERVO_ACTIVE_POS[index]);
  delay(SERVO_HOLD_MS);
  sweepServo(index, SERVO_REST_POS[index]);
}

// ===================== AFFICHAGE =====================
// Format : lettre + n° de pile + ":" + nombre d'objets dans la pile
void updateLCD() {
  lcd.clear();

  lcd.setCursor(0, 0);
  lcd.print('R'); lcd.print(stacks[0]); lcd.print(':'); lcd.print(counts[0]);

  lcd.setCursor(8, 0);
  lcd.print('G'); lcd.print(stacks[1]); lcd.print(':'); lcd.print(counts[1]);

  lcd.setCursor(0, 1);
  lcd.print('B'); lcd.print(stacks[2]); lcd.print(':'); lcd.print(counts[2]);
}
