#include "ADC_DEAKIN.h"
#include <Arduino.h>

ADC_DEAKIN::ADC_DEAKIN() {
    analog_pin = A0;           
    ain_pin = 0;
    current_mode = SINGLE_SHOT;
    sampling_frequency = 100;
    is_initialized = false;
    is_running = false;
}

ADC_DEAKIN::~ADC_DEAKIN() {
    if (is_running) stop();
    disable_adc();
}

void ADC_DEAKIN::reset_adc() {
    ADC->CTRLA.bit.SWRST = 1;
    while (ADC->STATUS.bit.SYNCBUSY);
}

void ADC_DEAKIN::configure_pin() {
    ain_pin = g_APinDescription[analog_pin].ulADCChannelNumber;
}

void ADC_DEAKIN::configure_clock_and_prescaler() {
    PM->APBCMASK.reg |= PM_APBCMASK_ADC;

    uint32_t prescaler;

    if (current_mode == CONTINUOUS) {
        prescaler = (sampling_frequency >= 200) ? ADC_CTRLB_PRESCALER_DIV16
                                                : ADC_CTRLB_PRESCALER_DIV32;
    } else {
        prescaler = ADC_CTRLB_PRESCALER_DIV32;
    }

    ADC->CTRLB.reg = prescaler | ADC_CTRLB_RESSEL_12BIT;
    if (current_mode == CONTINUOUS) ADC->CTRLB.reg |= ADC_CTRLB_FREERUN;
    while (ADC->STATUS.bit.SYNCBUSY);
}

void ADC_DEAKIN::configure_reference() {
    ADC->REFCTRL.reg = ADC_REFCTRL_REFSEL_INTVCC1;
}

void ADC_DEAKIN::configure_input_control() {
    ADC->INPUTCTRL.reg = ADC_INPUTCTRL_MUXPOS(ain_pin) |
                         ADC_INPUTCTRL_MUXNEG_GND |
                         ADC_INPUTCTRL_GAIN_1X;
    while (ADC->STATUS.bit.SYNCBUSY);
}

void ADC_DEAKIN::configure_sampling_time() {
    uint8_t sample_length = 0x3F; 
    if (current_mode == CONTINUOUS) {
        if (sampling_frequency >= 500) sample_length = 0x1F;
        else if (sampling_frequency >= 200) sample_length = 0x2F;
    }
    ADC->SAMPCTRL.reg = ADC_SAMPCTRL_SAMPLEN(sample_length);
}

void ADC_DEAKIN::enable_adc() {
    ADC->CTRLA.bit.ENABLE = 1;
    while (ADC->STATUS.bit.SYNCBUSY);
}

void ADC_DEAKIN::disable_adc() {
    ADC->CTRLA.bit.ENABLE = 0;
    while (ADC->STATUS.bit.SYNCBUSY);
}

bool ADC_DEAKIN::setup(uint8_t pin, ADC_Mode mode, uint16_t frequency) {
    if (pin < A0 || pin > A5) return false;
    analog_pin = pin;

    if (frequency == 0 || frequency > 1000) return false;
    sampling_frequency = frequency;

    current_mode = mode;

    if (is_running) stop();

    configure_pin();
    reset_adc();
    configure_reference();
    ADC->AVGCTRL.reg = ADC_AVGCTRL_SAMPLENUM_1;
    configure_clock_and_prescaler();
    configure_sampling_time();
    configure_input_control();

    ADC->WINCTRL.reg = 0;
    ADC->EVCTRL.reg = 0;

    if (current_mode == CONTINUOUS) {
        ADC->INTENSET.reg = ADC_INTENSET_RESRDY;
        NVIC_EnableIRQ(ADC_IRQn);
    } else {
        ADC->INTENCLR.reg = ADC_INTENCLR_RESRDY;
        NVIC_DisableIRQ(ADC_IRQn);
    }

    enable_adc();
    is_initialized = true;

    return true;
}

bool ADC_DEAKIN::start() {
    if (!is_initialized) return false;

    if (current_mode == CONTINUOUS) ADC->SWTRIG.bit.START = 1;

    is_running = true;
    return true;
}

bool ADC_DEAKIN::stop() {
    if (!is_initialized) return false;

    if (current_mode == CONTINUOUS) {
        ADC->CTRLB.bit.FREERUN = 0;
        while (ADC->STATUS.bit.SYNCBUSY);
        NVIC_DisableIRQ(ADC_IRQn);
    }

    is_running = false;
    return true;
}

uint16_t ADC_DEAKIN::read_result() {
    if (!is_initialized) return 0xFFFF;

    if (current_mode == SINGLE_SHOT) ADC->SWTRIG.bit.START = 1;
    while (!ADC->INTFLAG.bit.RESRDY);

    ADC->INTFLAG.reg = ADC_INTFLAG_RESRDY;
    return ADC->RESULT.reg;
}

float ADC_DEAKIN::read_voltage() {
    uint16_t adc_value = read_result();
    if (adc_value == 0xFFFF) return -1.0f;

    return (adc_value * 3.3f) / 4095.0f;
}

bool ADC_DEAKIN::is_adc_running() { return is_running; }
ADC_Mode ADC_DEAKIN::get_mode() { return current_mode; }
uint16_t ADC_DEAKIN::get_frequency() { return sampling_frequency; }
bool ADC_DEAKIN::is_result_ready() {
    if (!is_initialized) return false;
    return ADC->INTFLAG.bit.RESRDY;
}
