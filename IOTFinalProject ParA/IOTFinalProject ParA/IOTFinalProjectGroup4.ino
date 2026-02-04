//code working with sensors :
// ============================================
// POULTRY HEATER CONTROLLER - TinyML
// Final Version with Sensors and LED
// ============================================

#include "heater_model.h"
#include <Chirale_TensorFlowLite.h>
#include "tensorflow/lite/micro/all_ops_resolver.h"
#include "tensorflow/lite/micro/micro_interpreter.h"
#include "tensorflow/lite/schema/schema_generated.h"

#include <DHT.h>

// ============================================
// PIN DEFINITIONS
// ============================================
#define DHT_PIN 4          // DHT11/DHT22 data pin
#define DHT_TYPE DHT11     // Change to DHT22 if using DHT22
#define LDR_PIN 34         // LDR analog pin
#define HEATER_LED_PIN 2   // LED to indicate heater status

// ============================================
// TensorFlow Lite Setup
// ============================================
const tflite::Model* model = nullptr;
tflite::MicroInterpreter* interpreter = nullptr;
TfLiteTensor* input = nullptr;
TfLiteTensor* output = nullptr;

constexpr int kTensorArenaSize = 16 * 1024;
alignas(16) uint8_t tensor_arena[kTensorArenaSize];

// ============================================
// Scaler Parameters (from Python training)
// ============================================
const float mean_vals[3] = {26.822483f, 80.507850f, 49.553633f};
const float std_vals[3] = {4.919038f, 5.024942f, 25.482025f};

// ============================================
// Initialize DHT Sensor
// ============================================
DHT dht(DHT_PIN, DHT_TYPE);

// ============================================
// Variables for LED blinking
// ============================================
unsigned long previousMillis = 0;
bool ledState = false;

void setup() {
    Serial.begin(115200);
    while(!Serial);
    delay(2000);
    
    // Initialize LED pin
    pinMode(HEATER_LED_PIN, OUTPUT);
    digitalWrite(HEATER_LED_PIN, LOW);
    
    // Initialize DHT sensor
    dht.begin();
    
    Serial.println("==========================================");
    Serial.println("  POULTRY HEATER CONTROLLER - TinyML");
    Serial.println("  Final Version with Real Sensors");
    Serial.println("==========================================\n");
    
    // Initialize TensorFlow Lite
    Serial.println("Initializing TensorFlow Lite Micro...");
    
    model = tflite::GetModel(heater_model);
    
    if (model->version() != TFLITE_SCHEMA_VERSION) {
        Serial.println("Model schema version mismatch!");
        while(true);
    }
    
    static tflite::AllOpsResolver resolver;
    
    static tflite::MicroInterpreter static_interpreter(
        model, resolver, tensor_arena, kTensorArenaSize);
    interpreter = &static_interpreter;
    
    TfLiteStatus allocate_status = interpreter->AllocateTensors();
    if (allocate_status != kTfLiteOk) {
        Serial.println("AllocateTensors() failed!");
        while(true);
    }
    
    input = interpreter->input(0);
    output = interpreter->output(0);
    
    Serial.println("Model loaded successfully!");
    Serial.printf("Model size: %d bytes\n", heater_model_len);
    Serial.println("\n--- Running Synthetic Tests First ---\n");
    
    // Run synthetic tests to verify model works
    testSyntheticData();
    
    Serial.println("\n--- Starting Real Sensor Mode ---\n");
    Serial.println("Reading from DHT11 and LDR sensors...\n");
}

void testSyntheticData() {
    Serial.println("=== SYNTHETIC DATA TESTS ===\n");
    
    float test_cases[5][3] = {
        {30.0, 85.0, 80.0},   // Hot, humid, bright → expect OFF
        {20.0, 75.0, 20.0},   // Cold, humid, dark → expect ON
        {25.0, 80.0, 50.0},   // Moderate → might be uncertain
        {18.0, 90.0, 10.0},   // Cold, very humid, dark → expect ON
        {35.0, 70.0, 90.0}    // Very hot, less humid, bright → expect OFF
    };
    
    for (int i = 0; i < 5; i++) {
        float confidence = runInference(test_cases[i][0], test_cases[i][1], test_cases[i][2]);
        String decision = getDecision(confidence);
        
        Serial.printf("Test %d: Temp=%.1f°C, Hum=%.1f%%, Light=%.1f%%\n", 
                      i+1, test_cases[i][0], test_cases[i][1], test_cases[i][2]);
        Serial.printf("         Confidence=%.3f → %s\n\n", confidence, decision.c_str());
    }
    
    Serial.println("=== SYNTHETIC TESTS COMPLETE ===");
}

float runInference(float temp, float humidity, float light) {
    // Normalize inputs using scaler parameters
    float norm_temp = (temp - mean_vals[0]) / std_vals[0];
    float norm_humidity = (humidity - mean_vals[1]) / std_vals[1];
    float norm_light = (light - mean_vals[2]) / std_vals[2];
    
    // Set input values based on tensor type
    if (input->type == kTfLiteInt8) {
        float input_scale = input->params.scale;
        int32_t input_zero_point = input->params.zero_point;
        
        input->data.int8[0] = (int8_t)((norm_temp / input_scale) + input_zero_point);
        input->data.int8[1] = (int8_t)((norm_humidity / input_scale) + input_zero_point);
        input->data.int8[2] = (int8_t)((norm_light / input_scale) + input_zero_point);
    } else {
        input->data.f[0] = norm_temp;
        input->data.f[1] = norm_humidity;
        input->data.f[2] = norm_light;
    }
    
    // Run inference
    TfLiteStatus invoke_status = interpreter->Invoke();
    if (invoke_status != kTfLiteOk) {
        Serial.println("Invoke failed!");
        return -1;
    }
    
    // Get output
    float result;
    if (output->type == kTfLiteInt8) {
        float output_scale = output->params.scale;
        int32_t output_zero_point = output->params.zero_point;
        result = (output->data.int8[0] - output_zero_point) * output_scale;
    } else {
        result = output->data.f[0];
    }
    
    return result;
}

String getDecision(float confidence) {
    if (confidence < 0.3) {
        return "HEATER OFF";
    } else if (confidence > 0.7) {
        return "HEATER ON";
    } else {
        return "HUMAN OVERRIDE";
    }
}

void controlLED(float confidence) {
    if (confidence < 0.3) {
        // Confident: Heater OFF
        digitalWrite(HEATER_LED_PIN, LOW);
    } else if (confidence > 0.7) {
        // Confident: Heater ON
        digitalWrite(HEATER_LED_PIN, HIGH);
    } else {
        // Uncertain: Blink LED for human override
        unsigned long currentMillis = millis();
        if (currentMillis - previousMillis >= 500) {  // Blink every 500ms
            previousMillis = currentMillis;
            ledState = !ledState;
            digitalWrite(HEATER_LED_PIN, ledState ? HIGH : LOW);
        }
    }
}

void loop() {
    // Read sensors
    float temperature = dht.readTemperature();
    float humidity = dht.readHumidity();
    
    // Read LDR and map to 0-100 percentage
    int ldr_raw = analogRead(LDR_PIN);
    float light = map(ldr_raw, 0, 4095, 0, 100);  // ESP32 has 12-bit ADC
    
    // Check if DHT reading failed
    if (isnan(temperature) || isnan(humidity)) {
        Serial.println("Failed to read from DHT sensor!");
        delay(2000);
        return;
    }
    
    // Run inference
    float confidence = runInference(temperature, humidity, light);
    
    // Get decision
    String decision = getDecision(confidence);
    
    // Control LED
    controlLED(confidence);
    
    // Print results
    Serial.println("------------------------------------------");
    Serial.printf("Temperature: %.1f °C\n", temperature);
    Serial.printf("Humidity:    %.1f %%\n", humidity);
    Serial.printf("Light:       %.1f %% (raw: %d)\n", light, ldr_raw);
    Serial.printf("Confidence:  %.3f\n", confidence);
    Serial.printf("Decision:    %s\n", decision.c_str());
    
    if (decision == "HUMAN OVERRIDE") {
        Serial.println("  Model is uncertain - farmer should check conditions!");
    }
    Serial.println("------------------------------------------\n");
    
    // Wait before next reading (DHT11 needs at least 2 seconds between reads)
    delay(3000);
}