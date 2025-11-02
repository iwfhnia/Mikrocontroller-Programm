// Bibliotheken einbinden
#include <LiquidCrystal.h>
#include <DHT.h>
#include <Servo.h>

// LCD Pins: RS, E, DB4, DB5, DB6, DB7
LiquidCrystal lcd(7, 6, 5, 4, 3, 2);

//DHT-Sensor
#define DHTPIN  A1
#define DHTTYPE DHT11
DHT dht(DHTPIN, DHTTYPE);

// Arduino-Pins definieren
const int ledGruen  = A5; // LED-Ampel
const int ledGelb   = A4;
const int ledRot    = A3;
const int ALSPin    = A0; // Lichtsensor
const int fanPin    = 9;  // DC-Motor
const int servoPin  = 10; // Servomotor
const int ledPWMPin = 11; // LED-System

// Definition der Betriebsbereiche
// Temperatur (°C)
const float tempOptMin   = 18.0;
const float tempOptMax   = 24.0;
const float tempGrenzMin = 25.0;
const float tempGrenzMax = 35.0;
//Luftfeuchtigkeit (%)
const float humOptMin    = 60.0;
const float humOptMax    = 80.0;
const float humGrenzMin  = 81.0;
const float humGrenzMax  = 90.0;
// Lichtintensität (lx)
const int lichtOptMin   = 10000; 
const int lichtOptMax   = 12000; 
const int lichtGrenzMin = 12001; 
const int lichtGrenzMax = 14000;

// Servo-Objekt + Variablen
Servo klappenServo;
float temp = NAN, hum = NAN;
int lichtWert = 0; 

void setup() {
  lcd.begin(16,2);              //LCD initialisieren
  lcd.print("System Start...");
  delay(1000);
  lcd.clear();
  dht.begin();                  //DHT-Sensor initialisieren

  //Pin-Modi Setzten
  pinMode(ledGruen, OUTPUT); pinMode(ledGelb, OUTPUT); pinMode(ledRot, OUTPUT);
  pinMode(fanPin, OUTPUT); analogWrite(fanPin, 0);
  pinMode(ledPWMPin, OUTPUT); analogWrite(ledPWMPin, 0);
  klappenServo.attach(servoPin); klappenServo.write(0);
}

void loop() {
  // Sensorwerte einlesen
  temp      = dht.readTemperature();
  hum       = dht.readHumidity();
  lichtWert = analogRead(ALSPin);

  // Prüfung der Betreibsbereiche
  // Temperatur-Bereiche
  bool tempKritisch = (temp > tempGrenzMax);
  bool tempGrenz    = (!tempKritisch) && (temp >= tempGrenzMin && temp <= tempGrenzMax);
  bool tempOptimal  = (!tempKritisch && !tempGrenz) && (temp >= tempOptMin && temp <= tempOptMax);
  // Feuchte-Bereiche
  bool humKritisch = (hum > humGrenzMax);
  bool humGrenz    = (!humKritisch) && (hum >= humGrenzMin && hum <= humGrenzMax);
  bool humOptimal  = (!humKritisch && !humGrenz) && (hum >= humOptMin && hum <= humOptMax);
  // Licht-Bereiche 
  bool lichtKritisch = (lichtWert > lichtGrenzMax);
  bool lichtGrenz    = (!lichtKritisch) && (lichtWert >= lichtGrenzMin && lichtWert <= lichtGrenzMax);
  bool lichtOptimal  = (!lichtKritisch && !lichtGrenz) && (lichtWert >= lichtOptMin && lichtWert <= lichtOptMax);

  // kombiniertes Ampel-Status 
  bool anyKritisch = tempKritisch || humKritisch || lichtKritisch;
  bool anyGrenz    = (!anyKritisch) && (tempGrenz || humGrenz || lichtGrenz);
  bool allOptimal  = (!anyKritisch) && (!anyGrenz) && tempOptimal && humOptimal && lichtOptimal;

  digitalWrite(ledRot,   anyKritisch ? HIGH : LOW);
  digitalWrite(ledGelb,  (!anyKritisch && anyGrenz) ? HIGH : LOW);
  digitalWrite(ledGruen, allOptimal ? HIGH : LOW);

  // Aktorsteuerung
  // DC-Motor
  int fanPercent = tempKritisch ? 100 : (tempGrenz ? 50 : 0);
  analogWrite(fanPin, map(fanPercent, 0, 100, 0, 255));
  // Servomotor
  int angle = humKritisch ? 90 : (humGrenz ? 45 : 0);
  klappenServo.write(angle);
  // LED-Beleuchtung
  int ledPercent = lichtKritisch ? 100 : (lichtGrenz ? 50 : 0);
  int ledPWM = map(ledPercent, 0, 100, 0, 255);
  analogWrite(ledPWMPin, constrain(ledPWM, 0, 255));

  // LCD-Ausgabe
  lcd.setCursor(0,0);
  lcd.print("T:"); lcd.print((int)temp); 
  lcd.print(" H:"); lcd.print((int)hum);
  lcd.print(" L:"); lcd.print(lichtWert); lcd.print(" ")

  lcd.setCursor(0,1);
  lcd.print("M:"); lcd.print(fanPercent);
  lcd.print(" W:"); lcd.print(angle); 
  lcd.print(" D:"); lcd.print(ledPercent); lcd.print("     ")

  delay(1000); //Aktualisierung der Messung und Anzeige jede Sekunde
}


