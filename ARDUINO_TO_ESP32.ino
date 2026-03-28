#include <Servo.h>
#include <SoftwareSerial.h>
#include <Wire.h> 
#include <LiquidCrystal_I2C.h>

// Khởi tạo LCD 
LiquidCrystal_I2C lcd(0x27 , 16, 2); 

// RX=10, TX=11 (Gửi dữ liệu sang ESP32)
SoftwareSerial myserial(10, 11);

#define IR_ENTRY 2
#define IR_EXIT 3
#define SERVO_PIN 9
#define GREEN_LED 4
#define RED_LED 5

Servo barrierServo;

int totalSlots = 8; // Khớp với ESP32 
int availableSlots = 8;
int flagEntry = 0;
int flagExit = 0;
String gateStatus = "Closed";

void updateLCD() {
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("Slots Avail: ");
  lcd.print(availableSlots);
  
  lcd.setCursor(0, 1);
  if (availableSlots == 0) {
    lcd.print("Status: FULL!  ");
  } else {
    lcd.print("Status: ");
    lcd.print(gateStatus);
  }
}

void sendData() {
  int occupiedCount = totalSlots - availableSlots;
  
  // Chuỗi JSON gửi sang ESP32
  String json = "{";
  json += "\"available\":" + String(availableSlots) + ",";
  json += "\"occupied\":" + String(occupiedCount) + ",";
  json += "\"gate\":\"" + gateStatus + "\",";
  json += "\"occupied_slots\":[";
  
  bool first = true;
  for(int i = 1; i <= totalSlots; i++) {
    if(i <= occupiedCount) { 
      if(!first) json += ",";
      json += String(i);
      first = false;
    }
  }
  json += "]}";

  myserial.println(json); 
  Serial.println(json); 
  updateLCD(); // Mỗi lần gửi dữ liệu thì cập nhật LCD 
}

void setup() {
  Serial.begin(9600);
  myserial.begin(9600);

  // Khởi tạo LCD
  lcd.init();
  lcd.backlight();
  lcd.print("System Loading");
  
  delay(2000);

  pinMode(IR_ENTRY, INPUT);
  pinMode(IR_EXIT, INPUT);
  pinMode(GREEN_LED, OUTPUT);
  pinMode(RED_LED, OUTPUT);

  barrierServo.attach(SERVO_PIN);
  barrierServo.write(90); // Đóng cổng
  
  sendData(); 
}

void loop() {
  //==XE VÀO==
  if (digitalRead(IR_ENTRY) == LOW && flagEntry == 0) {
    if (availableSlots > 0) {
      gateStatus = "Open";
      sendData();

      barrierServo.write(0);  
      delay(3000);            
      barrierServo.write(90); 
      
      availableSlots--;       
      gateStatus = "Closed";
      sendData();
    } else {
      gateStatus = "Full";
      digitalWrite(RED_LED, HIGH);
      sendData();
      delay(1000);
    }
    flagEntry = 1;
  }
  if (digitalRead(IR_ENTRY) == HIGH) flagEntry = 0;

  // XE RA 
  if (digitalRead(IR_EXIT) == LOW && flagExit == 0) {
    if (availableSlots < totalSlots) {
      gateStatus = "Open";
      sendData();

      barrierServo.write(0);
      delay(2000);
      barrierServo.write(90);

      availableSlots++;       
      gateStatus = "Closed";
      sendData();
    }
    flagExit = 1;
  }
  if (digitalRead(IR_EXIT) == HIGH) flagExit = 0;

  // Điều khiển LED
  digitalWrite(GREEN_LED, (availableSlots > 0));
  digitalWrite(RED_LED, (availableSlots == 0));

  delay(100);
}