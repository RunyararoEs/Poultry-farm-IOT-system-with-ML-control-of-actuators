#include <SPI.h>
#include <nRF24L01.h>
#include <RF24.h>
#include <Servo.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <DHT.h>

//pin configurations 
#define CE_PIN 9
#define CSN_PIN 10
#define LED_PIN 6               
#define SERVO_PIN 5             
#define MOTION_SENSOR_PIN 2     
#define DHTPIN 4                
#define DHTTYPE DHT22
#define LDR_PIN A0              


RF24 radio(CE_PIN, CSN_PIN);          
Servo gateServo;                      
LiquidCrystal_I2C lcd(0x27, 16, 2);   
DHT dht(DHTPIN, DHTTYPE);            


const uint64_t basePipe = 0xA1A1A1A103LL; // node 3 address 

bool ledState = false;       
bool gateOpen = false;       
int chickenCount = 0;        
float tempC = -1;            
float hum = -1;              
int ldrValue = 0;            

int motionStateCurrent = LOW;    
int motionStatePrevious = LOW;   
unsigned long gateCloseTime = 0; 
bool autoCloseScheduled = false; 


unsigned long lastSensorSend = 0;     
unsigned long lastLCDUpdate = 0;     
const unsigned long SENSOR_INTERVAL = 2000;    
const unsigned long LCD_UPDATE_INTERVAL = 500; 

//setup
void setup() {
  Serial.begin(9600);                 
  pinMode(LED_PIN, OUTPUT);
  pinMode(MOTION_SENSOR_PIN, INPUT);
  digitalWrite(LED_PIN, LOW);         
  gateServo.attach(SERVO_PIN);
  gateServo.write(0);
  lcd.init();
  lcd.backlight();
  lcd.clear();
  lcd.print("Poultry Gate");
  delay(1500);
  dht.begin();
  radio.begin();
  radio.setPALevel(RF24_PA_LOW);
  radio.setDataRate(RF24_1MBPS);
  radio.setChannel(108);
  radio.openWritingPipe(basePipe);
  radio.openReadingPipe(1, basePipe);
  radio.startListening();

  Serial.println("Node 3 online");
}

//loop
void loop() {
  unsigned long now = millis();  
  checkCommands();//chechking for commands from gateway
  checkMotionSensor();//pir motion sensor 

  if (autoCloseScheduled && now >= gateCloseTime) {
    closeGate();
    autoCloseScheduled = false;
  }

  ldrValue = analogRead(LDR_PIN); 
  readDHT();                       

  if (now - lastSensorSend >= SENSOR_INTERVAL) {
    sendChicken();  
    delay(150);
    sendGate();//sends gate status
    delay(150);
    sendTemp();//sends temperature status
    delay(150);
    sendHum();//sends humidity status     
    delay(150);
    sendLDR();//sends light level status    
    lastSensorSend = now;
  }

  if (now - lastLCDUpdate >= LCD_UPDATE_INTERVAL) {
    updateLCD();
    lastLCDUpdate = now;
  }
}

//command handling 
void checkCommands() {
  if (radio.available()) {
    char cmd[32] = {0};
    radio.read(cmd, sizeof(cmd));

    if (!strcmp(cmd, "LED_ON")) digitalWrite(LED_PIN, HIGH);
    if (!strcmp(cmd, "LED_OFF")) digitalWrite(LED_PIN, LOW);
    if (!strcmp(cmd, "GATE_OPEN")) openGate();
    if (!strcmp(cmd, "GATE_CLOSE")) closeGate();
    if (!strcmp(cmd, "RESET_COUNT")) chickenCount = 0;
  }
}

void checkMotionSensor() {
  motionStatePrevious = motionStateCurrent;
  motionStateCurrent = digitalRead(MOTION_SENSOR_PIN);
  if (motionStatePrevious == LOW && motionStateCurrent == HIGH) {
    if (!gateOpen) {
      chickenCount++; 
      if (chickenCount >= 10) {
        openGate();//gate opens after 10 chickens are detected
        gateCloseTime = millis() + 10000; //scheduling gate autoclose after 10 seconds
        autoCloseScheduled = true;
      }
    }
  }
}

//gate control 
void openGate() {
  if (!gateOpen) {
    for (int pos = 0; pos <= 180; pos += 2) {
      gateServo.write(pos);
      delay(15);
    }
    gateOpen = true;
  }
}

void closeGate() {
  if (gateOpen) {
    for (int pos = 180; pos >= 0; pos -= 2) {
      gateServo.write(pos);
      delay(15);
    }
    gateOpen = false;
    chickenCount = 0;//resets chicken count when gate closes
  }
}

void readDHT() {
  float t = dht.readTemperature();
  float h = dht.readHumidity();

//retry up to 5 times if reading fails
  int retry = 0;
  while ((isnan(t) || isnan(h)) && retry < 5) {
    delay(200);
    t = dht.readTemperature();
    h = dht.readHumidity();
    retry++;
  }

  if (!isnan(t)) tempC = t;
  if (!isnan(h)) hum = h;
}

//sending sensor data
void sendChicken() {
  char msg[32];
  snprintf(msg, sizeof(msg), "C:%d", chickenCount);

  radio.stopListening();
  bool success = radio.write(msg, strlen(msg) + 1);
  radio.startListening();

  Serial.print("Sent Chickens: ");
  Serial.println(success ? "SUCCESS" : "FAILED");
}

void sendGate() {
  char msg[32];
  snprintf(msg, sizeof(msg), "G:%d", gateOpen);

  radio.stopListening();
  bool success = radio.write(msg, strlen(msg) + 1);
  radio.startListening();

  Serial.print("Sent Gate: ");
  Serial.println(success ? "SUCCESS" : "FAILED");
}

void sendTemp() {
  char msg[32];
  snprintf(msg, sizeof(msg), "T:%.2f", tempC);

  radio.stopListening();
  bool success = radio.write(msg, strlen(msg) + 1);
  radio.startListening();

  Serial.print("Sent Temp: ");
  Serial.println(success ? "SUCCESS" : "FAILED");
}

void sendHum() {
  char msg[32];
  snprintf(msg, sizeof(msg), "H:%.2f", hum);

  radio.stopListening();
  bool success = radio.write(msg, strlen(msg) + 1);
  radio.startListening();

  Serial.print("Sent Hum: ");
  Serial.println(success ? "SUCCESS" : "FAILED");
}

void sendLDR() {
  char msg[32];
  snprintf(msg, sizeof(msg), "L:%d", ldrValue);

  radio.stopListening();
  bool success = radio.write(msg, strlen(msg) + 1);
  radio.startListening();

  Serial.print("Sent Light: ");
  Serial.println(success ? "SUCCESS" : "FAILED");
}


void updateLCD() {
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("C:");
  lcd.print(chickenCount);
  lcd.print(gateOpen ? " OPEN" : " CLOSE");

  lcd.setCursor(0, 1);
  lcd.print("T:");
  lcd.print(tempC, 0);
  lcd.print(" H:");
  lcd.print(hum, 0);
}
