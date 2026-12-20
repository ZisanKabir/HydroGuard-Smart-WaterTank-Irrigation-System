#include <Wire.h>
#include <LiquidCrystal_I2C.h>

// LCD setup 
LiquidCrystal_I2C lcd(0x27, 20, 4);

#define trigPin 9
#define echoPin 8
#define pumpRelay 7     // Tank Pump (Active HIGH)
#define valveRelay 6    // Soil Motor (Active HIGH)
#define soilPin A0

const int soilLowThreshold = 30;  
const int soilHighThreshold = 85; 

int distance = 0;

void setup() {
  Serial.begin(9600);

  lcd.init();
  lcd.backlight();
  
  // --- ANTI-HANG SAFETY FEATURE ---
  // যদি নয়েজের কারণে I2C লাইন হ্যাং হয়ে যায়, তবে ৩ সেকেন্ড পর আর্ডুইনো নিজে থেকেই সেটিকে রিসেট করে দেবে!
  Wire.setWireTimeout(3000, true); 

  pinMode(trigPin, OUTPUT);
  pinMode(echoPin, INPUT);

  pinMode(pumpRelay, OUTPUT);
  pinMode(valveRelay, OUTPUT);

  digitalWrite(pumpRelay, LOW);   // Pump OFF
  digitalWrite(valveRelay, LOW); // Soil Motor OFF (Active HIGH)

  lcd.setCursor(0,0);
  lcd.print("    HydroGuard ");

  lcd.setCursor(0,1);
  lcd.print("      Ready   ");

  delay(2000);
  lcd.clear();
}

void loop() {
  // যদি কোনো কারণে টাইমআউট হয়ে থাকে, সেটি ক্লিয়ার করা
  Wire.clearWireTimeoutFlag();

  // ===== ULTRASONIC SENSOR =====
  digitalWrite(trigPin, LOW);
  delayMicroseconds(2);

  digitalWrite(trigPin, HIGH);
  delayMicroseconds(10);

  digitalWrite(trigPin, LOW);

  long duration = pulseIn(echoPin, HIGH, 30000);

  if(duration > 0)
  {
    distance = duration * 0.017;
  }

  // ===== TANK PUMP CONTROL =====
  if(distance >= 8) 
  {
    digitalWrite(pumpRelay, HIGH);   // Pump ON
  }
  else if(distance <= 4 && distance > 0)
  {
    digitalWrite(pumpRelay, LOW);    // Pump OFF
  }

  // ===== SOIL MOISTURE SENSOR =====
  int rawValue = analogRead(soilPin);

  // Correct mapping
  int soilMoisture = map(rawValue, 0, 900 , 300, 0);
  soilMoisture = constrain(soilMoisture,0,100);

  // ===== SOIL MOTOR CONTROL =====
  // Tank water check first
  if(distance >= 6)
  {
    // Tank water low -> irrigation OFF
    digitalWrite(valveRelay, LOW);
  }
  else
  {
    // Normal soil logic
    if(soilMoisture < soilLowThreshold)
    {
      digitalWrite(valveRelay, HIGH);   // Soil Motor ON
    }
    else if(soilMoisture > soilHighThreshold)
    {
      digitalWrite(valveRelay, LOW);  // Soil Motor OFF
    }
  }

  // ===== LCD DISPLAY =====
  lcd.setCursor(0,0);
  lcd.print("DISTANCE: ");
  lcd.print(distance + 1);
  lcd.print(" cm       "); 

  lcd.setCursor(0,1);
  lcd.print("MOISTURE: ");
  lcd.print(soilMoisture);
  lcd.print(" %       ");

  lcd.setCursor(0,2);
  lcd.print("Pump : ");
  if(digitalRead(pumpRelay) == HIGH)
    lcd.print("ON         ");
  else
    lcd.print("OFF        ");

  lcd.setCursor(0,3);
  lcd.print("Motor: ");
  
  if(distance >= 6)
  {
    lcd.print("OFF(NoWater) "); 
  }
  else
  {
    if(digitalRead(valveRelay) == HIGH)
      lcd.print("ON           ");
    else
      lcd.print("OFF          ");
  }

  delay(1000);
}