//final code

#include <Wire.h>
#include <SPI.h>
#include <SD.h>
#include <Adafruit_Sensor.h>
#include <Adafruit_BME680.h>
#include "RTClib.h"
#include <LiquidCrystal.h>
#include <avr/sleep.h>
#include <avr/interrupt.h>
#include <avr/wdt.h>
#include <avr/power.h>
#include <SoftwareSerial.h>

#define SEALEVELPRESSURE_HPA (1013.25)
#define SD_CS 53  // SD card CS pin
#define BACKLIGHT_PIN 8
#define INACTIVITY_TIMEOUT 30000UL
#define SENSOR_INTERVAL 1000UL
#define AVG_INTERVAL 120000UL
#define RUN_DURATION 30000UL
#define BUTTON_PIN 9

Adafruit_BME680 bme;
RTC_DS3231 rtc;
File dataFile;
SoftwareSerial mySerial(10, 7);
LiquidCrystal lcd(12, 11, 6, 5, 4, 3);

const int wakePin = 2;
volatile bool interruptWake = false;
volatile bool wdtWake = false;
volatile bool sleeping = false;
bool bmePresent = false;
float temp = 0, humidity = 0, pressure = 0, gas = 0;
bool sdPresent = false;
bool lcdPresent = false;
bool rtcPresent = false;
bool windPresent = false;

unsigned long lastActivity = 0;
unsigned long lastSensorRead = 0;
unsigned long startMillis = 0;
unsigned long lastAvgTime = 0;
unsigned long lastMenuChange = 0;



int currentMenu = 0;
const int totalMenus = 2;

float maxSpeed = 0.0;
float minSpeed = 999.0;
float windSpeedSum = 0.0;
int windSpeedCount = 0;
float avgSpeed = 0.0;
int latestWindDir = 0;
float latestWindSpd = 0.0;
String inputLine = "";
char timestamp[25] ;  // globally accessible
DateTime now;                    // globally accessible
char filename[20];


ISR(WDT_vect) {
  wdtWake = true;
}

void wakeISR() {
  interruptWake = true;
  lastActivity = millis();
}

void setup() {
  Serial.begin(9600);
  mySerial.begin(9600);
  Serial1.begin(9600);
  Wire.begin();


  pinMode(BACKLIGHT_PIN, OUTPUT);
  digitalWrite(BACKLIGHT_PIN, HIGH);

  pinMode(wakePin, INPUT_PULLUP);
  attachInterrupt(digitalPinToInterrupt(wakePin), wakeISR, FALLING);

  pinMode(BUTTON_PIN, INPUT_PULLUP);

  lcd.begin(20, 4);
  lcdPresent = true;
  lcd.print("Initializing...");

  if (!SD.begin(SD_CS)) {
    Serial.println("SD card initialization failed!");
    sdPresent = false;
    if (lcdPresent) lcd.setCursor(0, 1), lcd.print("SD Fail          ");
  } else {
    Serial.println("SD card ready.");
    lcd.setCursor(0, 2), lcd.print("SD Card Ready");
    sdPresent = true;
  }

  if (!bme.begin(0x76)) {

    bmePresent = false;
    if (lcdPresent) lcd.setCursor(0, 3), lcd.print("BME680 not found!");
  } else {

  }

  if (!rtc.begin()) {
    Serial.println("Couldn't find RTC");
    rtcPresent = false;
  }  else {
    rtcPresent = true;

  if (rtc.lostPower()) {
    Serial.println("RTC lost power, setting time from sketch compile time.");
    rtc.adjust(DateTime(F(__DATE__), F(__TIME__)));
  }
  }

  bmePresent = true;
  bme.setTemperatureOversampling(BME680_OS_8X);
  bme.setHumidityOversampling(BME680_OS_2X);
  bme.setPressureOversampling(BME680_OS_4X);
  bme.setIIRFilterSize(BME680_FILTER_SIZE_3);
  bme.setGasHeater(0, 0);

  setupWatchdog();
  lastActivity = millis();
  lastSensorRead = millis();
  startMillis = millis();
  lastAvgTime = millis();
  lastMenuChange = millis();
}

void loop() {
  while (mySerial.available()) {
    char c = mySerial.read();
    if (c == '\n' || c == '\r') {
      if (inputLine.length() > 0) {
        parseGillSentence(inputLine);
        inputLine = "";
      }
    } else {
      inputLine += c;
    }
  }

  if (interruptWake) {
    interruptWake = false;
    sleeping = false;
    lcd.display();
    digitalWrite(BACKLIGHT_PIN, HIGH);
  }
  if (wdtWake) {
    wdtWake = false;
    lcd.display();
  }

  if (millis() - lastSensorRead >= SENSOR_INTERVAL) {
    lastSensorRead = millis();


      
      
     if (rtcPresent) {
  now = rtc.now();
    
  sprintf(filename, "%02d_%02d.csv", now.day(), now.month());

  sprintf(timestamp, "%02d/%02d/%04d %02d:%02d:%02d",
          now.day(), now.month(), now.year(),
          now.hour(), now.minute(), now.second());
           Serial.print("Time: ");
  Serial.print(now.year()); Serial.print('/');
  Serial.print(now.month()); Serial.print('/');
  Serial.print(now.day()); Serial.print(' ');
  Serial.print(now.hour()); Serial.print(':');
  Serial.print(now.minute()); Serial.print(':');
  Serial.println(now.second());
} else {
  strcpy(timestamp, "RTC_N/A");
}

    if (bmePresent && bme.performReading()) {
      bme.setGasHeater(320, 150);
     float temp = bme.temperature;
      float humidity = bme.humidity;
      float pressure = bme.pressure / 100.0;
      float gas = bme.gas_resistance / 1000.0;
      bmePresent = true;
    

     if (lcdPresent) displayMenu(currentMenu);

      String data = String(timestamp) + "," + temp + "C," + humidity + " %," + pressure + " hPa," + gas + " KOhm, WD " + latestWindDir + " , WS " + latestWindSpd + " Kph, Max WS " + maxSpeed + " Kph, Min WS " + minSpeed + " Kph, Avg WS " + avgSpeed + " Kph";

       if (sdPresent) {
      dataFile = SD.open(filename, FILE_WRITE);
      if (dataFile) {
         if (dataFile.size() == 0) {
           dataFile.println("Timestamp,Temp,Humidity,Pressure,Gas,WD,WS,MaxWS,MinWS,AvgWS");}
        dataFile.println(data);
        dataFile.close();
        Serial.println("Data written: "  + data);

      

Serial1.println(data);  // Transmit to receiver via XBee
  Serial.println("Sent via XBee: " + data);  // Debug log


      } else {
        Serial.println("Error opening data.csv");
        sdPresent = false;
      }
    }
    }
}

  if (millis() - lastAvgTime >= AVG_INTERVAL) {
    lastAvgTime = millis();
    if (windSpeedCount > 0) {
      avgSpeed = windSpeedSum / windSpeedCount;
    } else {
      avgSpeed = 0.0;
    }
    windSpeedSum = 0;
    windSpeedCount = 0;
  }

  if (digitalRead(BUTTON_PIN) == LOW) {
    delay(200);
    currentMenu = (currentMenu + 1) % totalMenus;
    if (lcdPresent) displayMenu(currentMenu);
  }

  if ((millis() - lastActivity > INACTIVITY_TIMEOUT) && (millis() - startMillis > RUN_DURATION)) {
    sleeping = true; 
    lcd.noDisplay();
    digitalWrite(BACKLIGHT_PIN, LOW);
    delay(50);
    goToSleep();
  }
}

void displayMenu(int menu) {
if (!lcdPresent) return;
  //DateTime now = rtc.now();
  float temp = bme.temperature;
  float hum = bme.humidity;
  float pres = bme.pressure / 100.0;
  float gas = bme.gas_resistance / 1000.0;
  
  lcd.clear();
  if (!sleeping) {
    if (rtcPresent) {
  lcd.setCursor(0, 0);
  lcd.print(now.day()); lcd.print("/"); lcd.print(now.month()); lcd.print("/"); lcd.print(now.year());
  lcd.print(" "); lcd.print(now.hour()); lcd.print(':'); lcd.print(now.minute()); lcd.print(":"); lcd.print(now.second());
    }
  
  switch (menu) {

    case 0:
      lcd.setCursor(0, 1);
      lcd.print("T:"); lcd.print(temp, 1); lcd.print(" H:"); lcd.print(hum, 0);
      lcd.setCursor(0, 2);
      lcd.print("P:"); lcd.print(pres, 1); lcd.print(" G:"); lcd.print(gas, 0);
      lcd.setCursor(13, 1);
      lcd.print("WD:"); lcd.print(latestWindDir);
      lcd.setCursor(13, 2);
      lcd.print("WS:"); lcd.print(latestWindSpd, 2);
      lcd.setCursor(0, 3);
      lcd.print("Max:"); lcd.print(maxSpeed, 1); lcd.print(" Min:"); lcd.print(minSpeed, 2);
      break;
    case 1:
      lcd.setCursor(0, 2);
      lcd.print("Avg WS: ");
      lcd.print(avgSpeed);
      lcd.print(" Kph");
      break;
  }
}
}

void parseGillSentence(String s) {
  int idx1 = s.indexOf(',');
  int idx2 = s.indexOf(',', idx1 + 1);
  int idx3 = s.indexOf(',', idx2 + 1);
  int idx4 = s.indexOf(',', idx3 + 1);

  if (idx1 > 0 && idx2 > idx1 && idx3 > idx2 && idx4 > idx3) {
    String dirStr = s.substring(idx1 + 1, idx2);
    String spdStr = s.substring(idx2 + 1, idx3);
    int windDir = dirStr.toInt();
    float windSpd = spdStr.toFloat();

    latestWindDir = windDir;
    latestWindSpd = windSpd;
    windPresent = true;

    if (windSpd > maxSpeed) {
      maxSpeed = windSpd;
    }
    if (windSpd < minSpeed && windSpd > 0.1) {
      minSpeed = windSpd;
    }

    windSpeedSum += windSpd;
    windSpeedCount++;

    Serial.print("Wind Dir: "); Serial.print(windDir);
    Serial.print("°, Speed: "); Serial.print(windSpd);
    Serial.println(" Kph");
  } else {
    Serial.print("Invalid values.\n");
  }
}

void goToSleep() {
  ADCSRA &= ~(1 << ADEN);
  ACSR |= (1 << ACD);
  power_twi_disable();
  power_spi_disable();
  power_timer0_disable();
  power_timer1_disable();
  power_timer2_disable();
  
  

  set_sleep_mode(SLEEP_MODE_PWR_DOWN);
  sleep_enable();

  noInterrupts();
  EIFR = bit(INTF0);
  wdt_reset();
  interrupts();

  sleep_cpu();
  sleep_disable();

  power_timer0_enable();
  power_timer1_enable();
  power_timer2_enable();
  power_spi_enable();
  power_twi_enable();
  ADCSRA |= (1 << ADEN);

  
}

void setupWatchdog() {
  cli();
  MCUSR &= ~(1 << WDRF);
  WDTCSR |= (1 << WDCE) | (1 << WDE);
  WDTCSR = (1 << WDIE) | (1 << WDP2) | (1 << WDP1) | (1 << WDP0);
  sei();
}
