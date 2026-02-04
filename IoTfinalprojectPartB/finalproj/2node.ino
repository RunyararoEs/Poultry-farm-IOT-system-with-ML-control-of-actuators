#include <SPI.h>
#include <nRF24L01.h>
#include <RF24.h>
#include <DHT.h>

//pin configuration
#define CE_PIN 4
#define CSN_PIN 5
#define DHTPIN 27
#define DHTTYPE DHT22

RF24 radio(CE_PIN, CSN_PIN); 
DHT dht(DHTPIN, DHTTYPE);    


const uint64_t basePipe = 0xA1A1A1A102LL; //node2 address 

int ledPin = 22;      
bool ledState = false; 

//setup
void setup() {
  Serial.begin(115200); 
  pinMode(ledPin, OUTPUT);
  digitalWrite(ledPin, LOW); 
  dht.begin();

  analogReadResolution(12);       
  analogSetAttenuation(ADC_11db); 

  radio.begin();
  radio.setPALevel(RF24_PA_LOW);   
  radio.setDataRate(RF24_1MBPS);   
  radio.setChannel(108);           
  radio.openWritingPipe(basePipe); 
  radio.openReadingPipe(1, basePipe); 
  radio.startListening();          

  Serial.println("Field Node Started");
  Serial.print("Address: 0x");
  Serial.println((unsigned long)basePipe, HEX);
}

//loop
void loop() {
  radio.startListening(); 

  if (radio.available()) {
    char incoming[32] = {0};
    radio.read(incoming, sizeof(incoming));

    Serial.print("CMD received: ");
    Serial.println(incoming);

    if (strcmp(incoming, "LED_ON") == 0) {
      digitalWrite(ledPin, HIGH);
      ledState = true;
      Serial.println("LED turned ON");
    }
    else if (strcmp(incoming, "LED_OFF") == 0) {
      digitalWrite(ledPin, LOW);
      ledState = false;
      Serial.println("LED turned OFF");
    }
  }

  int ldrValue = analogRead(34);
  float t = dht.readTemperature();
  float h = dht.readHumidity();

  int retry = 0;
  while ((isnan(t) || isnan(h)) && retry < 5) {
    delay(200);
    t = dht.readTemperature();
    h = dht.readHumidity();
    retry++;
  }

  float tempC = isnan(t) ? -1 : t;
  float hum = isnan(h) ? -1 : h;

//printing sensor readings to serial monitor
  Serial.println("--- Sensor Readings ---");
  Serial.print("Temperature: ");
  Serial.print(tempC);
  Serial.println(" C");
  Serial.print("Humidity: ");
  Serial.print(hum);
  Serial.println(" %");
  Serial.print("Light: ");
  Serial.println(ldrValue);
  Serial.println("--");

//sending sensor data
  radio.stopListening(); 

  sendTemp(tempC);//sending temperature
  delay(150);
  sendHum(hum);//sending humidity
  delay(150);
  sendLDR(ldrValue);//sending ldr data
  delay(150);

  radio.startListening(); 

  delay(2000); 
}



//sending temperature data
void sendTemp(float tempC) {
  char msg[32];
  snprintf(msg, sizeof(msg), "T:%.2f", tempC); 

  radio.stopListening();
  bool success = radio.write(msg, strlen(msg) + 1); 
  Serial.print("Sent Temperature: ");
  Serial.print(msg);
  Serial.println(success ? " SUCCESS" : " FAILED");
  radio.startListening();
}

//sending humidity data
void sendHum(float hum) {
  char msg[32];
  snprintf(msg, sizeof(msg), "H:%.2f", hum);

  radio.stopListening();
  bool success = radio.write(msg, strlen(msg) + 1);
  Serial.print("Sent Humidity: ");
  Serial.print(msg);
  Serial.println(success ? " SUCCESS" : " FAILED");
  radio.startListening();
}

//sending LDR data
void sendLDR(int ldrValue) {
  char msg[32];
  snprintf(msg, sizeof(msg), "L:%d", ldrValue);

  radio.stopListening();
  bool success = radio.write(msg, strlen(msg) + 1);
  Serial.print("Sent Light: ");
  Serial.print(msg);
  Serial.println(success ? " SUCCESS" : " FAILED");
  radio.startListening();
}
