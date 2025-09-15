#ifndef ADC_DEAKIN_H
#define ADC_DEAKIN_H

#include <Arduino.h>

enum ADC_Mode {
    SINGLE_SHOT,
    CONTINUOUS
};

class ADC_DEAKIN {
private:
    uint8_t analog_pin;
    uint8_t ain_pin;           
    ADC_Mode current_mode;        
    uint16_t sampling_frequency;  
    bool is_initialized;         
    bool is_running;            
    
    void reset_adc();
    void configure_pin();
    void configure_clock_and_prescaler();
    void configure_reference();
    void configure_input_control();
    void configure_sampling_time();
    void enable_adc();
    void disable_adc();
    
public:
    ADC_DEAKIN();
    ~ADC_DEAKIN();

    bool setup(uint8_t pin, ADC_Mode mode, uint16_t frequency);
    bool start();
    bool stop();

    uint16_t read_result();
    float read_voltage();
    bool is_adc_running();

    ADC_Mode get_mode();
    uint16_t get_frequency();
    bool is_result_ready();
};

#endif 