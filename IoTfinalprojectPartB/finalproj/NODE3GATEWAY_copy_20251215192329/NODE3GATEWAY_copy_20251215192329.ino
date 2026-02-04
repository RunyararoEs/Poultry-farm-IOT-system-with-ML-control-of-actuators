#include <WiFi.h>
#include <WebServer.h>
#include <PubSubClient.h>
#include <SPI.h>
#include <nRF24L01.h>
#include <RF24.h>

//network stuff : 
const char* ssid = "Amanda";
const char* password = "cflk9233";
const char* mqtt_server = "10.35.122.191";  
const int mqtt_port = 1883;
const char* mqtt_client_id = "PoultryGateway";

//nRF24L01 pins
#define CE_PIN 4
#define CSN_PIN 5


RF24 radio(CE_PIN, CSN_PIN);
WiFiClient espClient;
PubSubClient mqttClient(espClient);
WebServer server(80);


const uint64_t pipeAddresses[] = {
  0xA1A1A1A101LL,  //node1
  0xA1A1A1A102LL,  //node2
  0xA1A1A1A103LL,  //gate controller
  0xA1A1A1A104LL,  //node4
  0xA1A1A1A105LL   //node5
};


#define MAX_DEVICES 5

struct DeviceInfo {
  byte deviceID;
  float lastTemperature;
  float lastHumidity;
  float lastLight;
  int waterLevel;
  int chickenCount;
  int gateStatus;
  int ledStatus;
  unsigned long lastSeen;
  bool active;
};
//number of maximum devices on the newtrok
DeviceInfo devices[MAX_DEVICES];

void setup() {
  Serial.begin(115200);
  
  
  Serial.println("*_*POULTRY GATEWAY SYSTEM*_*");
 
  
 //initialising the struct
  for (int i = 0; i < MAX_DEVICES; i++) {
    devices[i].active = false;
    devices[i].deviceID = i + 1;
    devices[i].lastTemperature = 0;
    devices[i].lastHumidity = 0;
    devices[i].lastLight = 0;
    devices[i].waterLevel = 0;
    devices[i].chickenCount = 0;
    devices[i].gateStatus = 0;
    devices[i].ledStatus = 0;
    devices[i].lastSeen = 0;
  }
  
  setupWiFi();
  setupMQTT();
  setupRadio();
  setupWebServer();
  
  Serial.println("\nSystem Ready!\n");
}

void loop() {
  if (!mqttClient.connected()) {
    reconnectMQTT();
  }
  mqttClient.loop();
  
  server.handleClient();
  receiveRadioData();
  
  delay(10);
}
//setting wifi 
void setupWiFi() {
  Serial.print("Connecting to WiFi");
  WiFi.begin(ssid, password);
  
  int attempts = 0;
  while (WiFi.status() != WL_CONNECTED && attempts < 20) {
    delay(500);
    Serial.print(".");
    attempts++;
  }
  
  if (WiFi.status() == WL_CONNECTED) {
    Serial.println("\nWiFi connected");
    Serial.print("  IP Address: ");
    Serial.println(WiFi.localIP());
  } else {
    Serial.println("\nWiFi connection failed!");
  }
}
//setting mqtt
void setupMQTT() {
  mqttClient.setServer(mqtt_server, mqtt_port);
  reconnectMQTT();
}

void reconnectMQTT() {
  int attempts = 0;
  while (!mqttClient.connected() && attempts < 3) {
    Serial.print("Connecting to MQTT...");
    
    if (mqttClient.connect(mqtt_client_id)) {
      Serial.println(" SUCCESS");
      return;
    }
    
    Serial.print(" FAILED (rc=");
    Serial.print(mqttClient.state());
    Serial.println(")");
    
    delay(2000);
    attempts++;
  }
}
//setting up the nrf24
void setupRadio() {
  if (!radio.begin()) {
    Serial.println("nRF24L01 initialization failed!");
    while(1) delay(1000);
  }
  
  radio.setPALevel(RF24_PA_LOW);
  radio.setDataRate(RF24_1MBPS);
  radio.setChannel(108);
  
  //auto acknowledgements and retries 
  radio.setAutoAck(true);
  radio.setRetries(5, 15);  
  
  for (int i = 0; i < MAX_DEVICES; i++) {
    radio.openReadingPipe(i + 1, pipeAddresses[i]);
  }
  
  radio.startListening();
  Serial.println("Radio initialized (5 pipes)");
}

void setupWebServer() {
  server.on("/", handleRoot);
  server.on("/control", HTTP_POST, handleControl);
  server.on("/devices", HTTP_GET, handleGetDevices);
  
  server.begin();
  Serial.print("Web server started at http://");
  Serial.println(WiFi.localIP());
}

void receiveRadioData() {
  uint8_t pipeNo;
  
  if (radio.available(&pipeNo)) {
    char message[32] = {0};
    radio.read(message, sizeof(message));
    
    int deviceID = pipeNo;
    
    Serial.print("RECEIVED from Device ");
    Serial.print(deviceID);
    Serial.print(" [Pipe ");
    Serial.print(pipeNo);
    Serial.print("]: ");
    Serial.println(message);
    
    parseAndStoreMessage(deviceID, message);
  }
}

void parseAndStoreMessage(int deviceID, char* message) {
  int idx = deviceID - 1;
  if (idx < 0 || idx >= MAX_DEVICES) return;
  
  if (!devices[idx].active) {
    Serial.print("Device ");
    Serial.print(deviceID);
    Serial.println(" registered");
  }
  devices[idx].active = true;
  devices[idx].lastSeen = millis();
  
  //distinguishing between sensor types T temp  H humidity L light W water C count
  if (strncmp(message, "T:", 2) == 0) { 
    float temp = atof(message + 2);
    devices[idx].lastTemperature = temp;
    publishToMQTT(deviceID, "temperature", String(temp, 2));
  }
  else if (strncmp(message, "H:", 2) == 0) {
    float humidity = atof(message + 2);
    devices[idx].lastHumidity = humidity;
    publishToMQTT(deviceID, "humidity", String(humidity, 2));
  }
  else if (strncmp(message, "L:", 2) == 0) {
    int light = atoi(message + 2);
    devices[idx].lastLight = light;
    publishToMQTT(deviceID, "light", String(light));
  }
  else if (strncmp(message, "W:", 2) == 0) {
    int water = atoi(message + 2);
    devices[idx].waterLevel = water;
    publishToMQTT(deviceID, "water", String(water));
  }
  else if (strncmp(message, "C:", 2) == 0) {
    int count = atoi(message + 2);
    devices[idx].chickenCount = count;
    publishToMQTT(deviceID, "chickens", String(count));
  }
  else if (strncmp(message, "G:", 2) == 0) {
    int gate = atoi(message + 2);
    devices[idx].gateStatus = gate;
    publishToMQTT(deviceID, "gate", String(gate));
  }
}

void publishToMQTT(int deviceID, const char* sensorType, String value) {
  if (!mqttClient.connected()) return;
  
  char topic[50];
  snprintf(topic, sizeof(topic), "poultry/device%d/%s", deviceID, sensorType);
  
  bool success = mqttClient.publish(topic, value.c_str(), true);
  
  if (success) {
    Serial.print("  MQTT Published: ");
    Serial.print(topic);
    Serial.print(" = ");
    Serial.println(value);
  }
}

void sendCommand(int deviceID, const char* command) {
  if (deviceID < 1 || deviceID > MAX_DEVICES) return;
  
  radio.stopListening();
  
  //opening writing pipe for target device
  radio.openWritingPipe(pipeAddresses[deviceID - 1]);
  
  //flushing data
  radio.flush_tx();
  
  //small delay to let radio settle
  delayMicroseconds(100);
  
  //send command with retries
  bool success = false;
  for (int attempt = 0; attempt < 3; attempt++) {
    success = radio.write(command, strlen(command) + 1);
    if (success) break;
    delay(10);  
  }
  
  Serial.print("COMMAND sent to Device ");
  Serial.print(deviceID);
  Serial.print(": ");
  Serial.print(command);
  Serial.println(success ? " SUCCESS" : " FAILED");
  
  
  delay(50);
  
  //flushing TX buffer
  radio.flush_tx();
  
  //listening mode
  radio.startListening();
  
 
  delay(50);
}

void handleRoot() {
  String html = "<!DOCTYPE html><html><head><title>Gateway</title></head><body>";
  html += "<h1>Poultry Farm Gateway</h1>";
  html += "<p>Gateway is running. Use the control panel to manage devices.</p>";
  html += "<p><a href='/devices'>View Devices JSON</a></p>";
  html += "</body></html>";
  
  server.send(200, "text/html", html);
}

void handleControl() {
  if (!server.hasArg("device") || !server.hasArg("command")) {
    server.send(400, "text/plain", "Missing parameters");
    return;
  }
  
  int deviceID = server.arg("device").toInt();
  String commandStr = server.arg("command");
  
  if (deviceID < 1 || deviceID > MAX_DEVICES) {
    server.send(400, "text/plain", "Invalid device ID");
    return;
  }
  
  //handling different command types
  const char* cmd = NULL;
  
  if (commandStr == "1") {
    cmd = "LED_ON";
    devices[deviceID - 1].ledStatus = 1;
  }
  else if (commandStr == "0") {
    cmd = "LED_OFF";
    devices[deviceID - 1].ledStatus = 0;
  }
  else if (commandStr == "GATE_OPEN") {
    cmd = "GATE_OPEN";
  }
  else if (commandStr == "GATE_CLOSE") {
    cmd = "GATE_CLOSE";
  }
  else if (commandStr == "RESET_COUNT") {
    cmd = "RESET_COUNT";
  }
  
  if (cmd) {
    sendCommand(deviceID, cmd);
    server.send(200, "text/plain", "OK");
  } else {
    server.send(400, "text/plain", "Invalid command");
  }
}

void handleGetDevices() {
  String json = "[";
  
  for (int i = 0; i < MAX_DEVICES; i++) {
    if (devices[i].active) {
      if (json.length() > 1) json += ",";
      
      unsigned long age = (millis() - devices[i].lastSeen) / 1000;
      
      json += "{";
      json += "\"id\":" + String(devices[i].deviceID);
      json += ",\"temp\":" + String(devices[i].lastTemperature, 2);
      json += ",\"humidity\":" + String(devices[i].lastHumidity, 2);
      json += ",\"light\":" + String(devices[i].lastLight, 2);
      json += ",\"water\":" + String(devices[i].waterLevel);
      json += ",\"chickens\":" + String(devices[i].chickenCount);
      json += ",\"gate\":" + String(devices[i].gateStatus);
      json += ",\"led\":" + String(devices[i].ledStatus);
      json += ",\"age\":" + String(age);
      json += "}";
    }
  }
  
  json += "]";
  
  server.sendHeader("Access-Control-Allow-Origin", "*");
  server.send(200, "application/json", json);
}