#define TEST_PIN A0  

volatile uint16_t adc_results[100];
volatile uint8_t result_index = 0;
volatile bool conversion_complete = false;

void adc_setup_single_shot_100hz(uint8_t analog_pin) {
  uint8_t ain_pin = g_APinDescription[analog_pin].ulADCChannelNumber;
  
  PM->APBCMASK.reg |= PM_APBCMASK_ADC;
  
  ADC->CTRLA.bit.SWRST = 1;
  while (ADC->STATUS.bit.SYNCBUSY);
  
  ADC->REFCTRL.reg = ADC_REFCTRL_REFSEL_INTVCC1;
  
  ADC->AVGCTRL.reg = ADC_AVGCTRL_SAMPLENUM_1;
  
  ADC->CTRLB.reg = ADC_CTRLB_PRESCALER_DIV32 | ADC_CTRLB_RESSEL_12BIT;
  while (ADC->STATUS.bit.SYNCBUSY);

  ADC->SAMPCTRL.reg = ADC_SAMPCTRL_SAMPLEN(0x3F);
  
  ADC->INPUTCTRL.reg = ADC_INPUTCTRL_MUXPOS(ain_pin) |
                       ADC_INPUTCTRL_MUXNEG_GND |
                       ADC_INPUTCTRL_GAIN_1X;
  while (ADC->STATUS.bit.SYNCBUSY);
  
  ADC->WINCTRL.reg = 0;
  ADC->EVCTRL.reg = 0;
  
  ADC->CTRLA.bit.ENABLE = 1;
  while (ADC->STATUS.bit.SYNCBUSY);
}

void adc_setup_continuous_250hz(uint8_t analog_pin) {
  uint8_t ain_pin = g_APinDescription[analog_pin].ulADCChannelNumber;
  
  PM->APBCMASK.reg |= PM_APBCMASK_ADC;
  
  ADC->CTRLA.bit.SWRST = 1;
  while (ADC->STATUS.bit.SYNCBUSY);
  
  ADC->REFCTRL.reg = ADC_REFCTRL_REFSEL_INTVCC1;
  
  ADC->AVGCTRL.reg = ADC_AVGCTRL_SAMPLENUM_1;
  
  ADC->CTRLB.reg = ADC_CTRLB_PRESCALER_DIV16 |
                   ADC_CTRLB_RESSEL_12BIT |
                   ADC_CTRLB_FREERUN;
  while (ADC->STATUS.bit.SYNCBUSY);
  
  ADC->SAMPCTRL.reg = ADC_SAMPCTRL_SAMPLEN(47);
  
  ADC->INPUTCTRL.reg = ADC_INPUTCTRL_MUXPOS(ain_pin) |
                       ADC_INPUTCTRL_MUXNEG_GND |
                       ADC_INPUTCTRL_GAIN_1X;
  while (ADC->STATUS.bit.SYNCBUSY);
  
  ADC->WINCTRL.reg = 0;
  ADC->EVCTRL.reg = 0;
  
  ADC->INTENSET.reg = ADC_INTENSET_RESRDY;
  
  NVIC_EnableIRQ(ADC_IRQn);
  
  ADC->CTRLA.bit.ENABLE = 1;
  while (ADC->STATUS.bit.SYNCBUSY);
  
  ADC->SWTRIG.bit.START = 1;
}

uint16_t adc_read_result() {
  while (!ADC->INTFLAG.bit.RESRDY);
  ADC->INTFLAG.reg = ADC_INTFLAG_RESRDY;
  return ADC->RESULT.reg;
}

void adc_start_conversion() {
  ADC->SWTRIG.bit.START = 1;
}

float adc_to_voltage(uint16_t adc_value) {
  return (adc_value * 3.3f) / 4095.0f;
}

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
  
  Serial.println("Arduino 33 IoT ADC Test");
  Serial.println("Connect a voltage source or potentiometer to A0");
  Serial.println("Range: 0V to 3.3V");
  Serial.println("");
  
  delay(1500); 
}

void loop() {
  Serial.println("Select test:");
  Serial.println("1 - Single-shot ADC at 100Hz (10 samples)");
  Serial.println("2 - Continuous ADC at 250Hz (100 samples)");
  Serial.println("");
  
  while (!Serial.available()); 
  char choice = Serial.read();
  while (Serial.available()) Serial.read(); 
  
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
  
  adc_setup_single_shot_100hz(TEST_PIN);
  
  for (int i = 0; i < 10; i++) {
    unsigned long start_time = millis();
    
    adc_start_conversion();
    uint16_t result = adc_read_result();
    float voltage = adc_to_voltage(result);
    
    Serial.print("Sample ");
    Serial.print(i + 1);
    Serial.print(": ADC = ");
    Serial.print(result);
    Serial.print(", Voltage = ");
    Serial.print(voltage, 3);
    Serial.println("V");
    
    while ((millis() - start_time) < 10);
  }
  Serial.println("Single-shot test complete.\n");
}

void test_continuous_250hz() {
  Serial.println("Testing Continuous ADC at 250Hz...");
  Serial.println("Collecting 100 samples...");
  
  result_index = 0;
  conversion_complete = false;
  
  adc_setup_continuous_250hz(TEST_PIN);
  
  unsigned long start_time = millis();
  while (!conversion_complete && (millis() - start_time) < 3000) {
    delay(10);
  }
  
  NVIC_DisableIRQ(ADC_IRQn);
  
  if (conversion_complete) {
    Serial.println("Continuous sampling complete. Results:");
    
    uint32_t sum = 0;
    uint16_t min_val = 4095, max_val = 0;
    
    for (int i = 0; i < 100; i++) {
      sum += adc_results[i];
      if (adc_results[i] < min_val) min_val = adc_results[i];
      if (adc_results[i] > max_val) max_val = adc_results[i];
      
      float voltage = adc_to_voltage(adc_results[i]);
      Serial.print("Sample ");
      Serial.print(i + 1);
      Serial.print(": ADC = ");
      Serial.print(adc_results[i]);
      Serial.print(", Voltage = ");
      Serial.print(voltage, 3);
      Serial.println("V");
    }
    
    float avg_voltage = adc_to_voltage(sum / 100);
    Serial.println("\nStatistics:");
    Serial.print("Average: ");
    Serial.print(avg_voltage, 3);
    Serial.println("V");
    Serial.print("Min: ");
    Serial.print(adc_to_voltage(min_val), 3);
    Serial.println("V");
    Serial.print("Max: ");
    Serial.print(adc_to_voltage(max_val), 3);
    Serial.println("V");
  } else {
    Serial.println("Timeout waiting for samples!");
  }
  
  Serial.println("Continuous test complete.\n");
}
