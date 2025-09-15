#include "ADC_DEAKIN.h"

#define TEST_PIN A0  

ADC_DEAKIN adc_sensor;

volatile uint16_t adc_results[100];
volatile uint8_t result_index = 0;
volatile bool conversion_complete = false;

// ADC interrupt handler for continuous mode
extern "C" {
  void ADC_Handler() {
    if (ADC->INTFLAG.bit.RESRDY) {
      adc_results[result_index] = ADC->RESULT.reg;
      result_index++;
      if (result_index >= 100) {
        result_index = 0;
        conversion_complete = true;
      }
      ADC->INTFLAG.reg = ADC_INTFLAG_RESRDY;
    }
  }
}

void setup() {
  Serial.begin(115200);
  while (!Serial);

  Serial.println("ADC_DEAKIN Class Test");
  Serial.println("Connect a potentiometer or voltage source to A0");
  Serial.println("Range: 0V to 3.3V");
  Serial.println();
}

void loop() {
  Serial.println("Select test:");
  Serial.println("1 - Single-shot ADC at 100Hz (10 samples)");
  Serial.println("2 - Continuous ADC at 250Hz (100 samples)");
  Serial.println();

  while (!Serial.available());
  char choice = Serial.read();
  while (Serial.available()) Serial.read(); // flush

  switch (choice) {
    case '1':
      test_single_shot_100hz();
      break;
    case '2':
      test_continuous_250hz();
      break;
    default:
      Serial.println("Invalid choice. Try again.");
      break;
  }
  delay(1000);
}

void test_single_shot_100hz() {
  Serial.println("Testing Single-shot ADC at 100Hz...");
  Serial.println("Taking 10 samples every 10ms:");

  if (!adc_sensor.setup(TEST_PIN, SINGLE_SHOT, 100)) {
    Serial.println("ADC setup failed!");
    return;
  }

  adc_sensor.start();

  for (int i = 0; i < 10; i++) {
    unsigned long start_time = millis();

    uint16_t result = adc_sensor.read_result();
    float voltage = adc_sensor.read_voltage();

    Serial.print("Sample ");
    Serial.print(i + 1);
    Serial.print(": ADC = ");
    Serial.print(result);
    Serial.print(", Voltage = ");
    Serial.print(voltage, 3);
    Serial.println("V");

    while ((millis() - start_time) < 10);
  }

  adc_sensor.stop();
  Serial.println("Single-shot test complete.\n");
}

void test_continuous_250hz() {
  Serial.println("Testing Continuous ADC at 250Hz...");
  Serial.println("Collecting 100 samples...");

  result_index = 0;
  conversion_complete = false;

  if (!adc_sensor.setup(TEST_PIN, CONTINUOUS, 250)) {
    Serial.println("ADC setup failed!");
    return;
  }

  adc_sensor.start();

  unsigned long start_time = millis();
  while (!conversion_complete && (millis() - start_time) < 3000) {
    delay(10);
  }

  adc_sensor.stop();

  if (conversion_complete) {
    Serial.println("Continuous sampling complete. Results:");

    uint32_t sum = 0;
    uint16_t min_val = 4095, max_val = 0;

    // Print all 100 samples
    for (int i = 0; i < 100; i++) {
      sum += adc_results[i];
      if (adc_results[i] < min_val) min_val = adc_results[i];
      if (adc_results[i] > max_val) max_val = adc_results[i];

      float voltage = adc_results[i] * 3.3f / 4095.0f;
      Serial.print("Sample ");
      Serial.print(i + 1);
      Serial.print(": ADC = ");
      Serial.print(adc_results[i]);
      Serial.print(", Voltage = ");
      Serial.print(voltage, 3);
      Serial.println("V");
    }

    float avg_voltage = sum * 3.3f / (4095.0f * 100);
    Serial.println("\nStatistics:");
    Serial.print("Average: ");
    Serial.print(avg_voltage, 3);
    Serial.println("V");
    Serial.print("Min: ");
    Serial.print(min_val * 3.3f / 4095.0f, 3);
    Serial.println("V");
    Serial.print("Max: ");
    Serial.print(max_val * 3.3f / 4095.0f, 3);
    Serial.println("V");

  } else {
    Serial.println("Timeout waiting for samples!");
  }

  Serial.println("Continuous test complete.\n");
}