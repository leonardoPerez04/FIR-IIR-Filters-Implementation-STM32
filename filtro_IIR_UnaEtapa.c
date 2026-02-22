#include "rbf_IIR_fs8000_cof.h"
float temp1, temp2, yn, x, volt_adc_in, volt_dac_out;
unsigned int adc_value, y;
float iir_u[N] = {0f, 0f, 0f, 0f, 0f}; // mid-scale
float yy, volt, DACoutput;
short i, k, m1;

// Timer 2 ISR (Interrupt Service Routine)
void Proc() iv IVT_INT_TIM2 ics ICS_AUTO {

    short k;
    TIM2_SR.UIF = 0;  // clear interrupt flag

    // --- Read and normalize ADC ---
    adc_value = ADC1_Get_Sample(0);       // 0..4095
    x = (float)adc_value / 4095.0f;       // 0..1

    // --- IIR single-stage filter ---
    temp1 = 0.0f;
    temp2 = 0.0f;
    for (k = 1; k < N; k++) {
        temp1 -= a[k] * iir_u[k];  // feedback
        temp2 += b[k] * iir_u[k];  // feedforward
    }

    iir_u[0] = x + temp1;
    yy = iir_u[0] * b[0] + temp2;

    // --- Shift buffer ---
    for (k = N-1; k > 0; k--) {
        iir_u[k] = iir_u[k-1];
    }

    // --- Output to DAC (scaled for 0..3V) ---
    y = (unsigned int)((yy + 1.0f) * 2047.5f); // maps -1..1 -> 0..4095
    //y = (unsigned int)(yy * 4095.0f * 5);  // adjust SCALE if needed
    if (y > 4095) y = 4095;
    if (y < 0)    y = 0;
    DAC1_Ch1_Output((y - 1730) * 5.5);
}


void main() {

    // ADC configuration
    ADC_Set_Input_Channel(_ADC_CHANNEL_0); // Set ADC channel 0 as analog input
    ADC1_Init();

    // DAC configuration
    DAC1_Init(_DAC_CH1_ENABLE); // Initialize DAC1 module, channel 1
    GPIO_Analog_Input(&GPIOA_BASE, _GPIO_PINMASK_0); // Enable PA0 analog mode
    RCC_APB1ENR.B29 = 1; // Enable APB1 clock for DAC

    // DAC trigger setup
    // DAC_CRbits.TSEL1 = 4; // Hardware trigger (Timer 2)
    // DAC_CR += 0x38;        // Software trigger enable
    DAC_CRbits.TSEL1 = 7;    // Software trigger
    DAC_CRbits.TEN1 = 1;     // Enable trigger
    DAC_CRbits.BOFF1 = 1;    // Enable DAC buffer
    DAC_CRbits.EN1 = 1;      // Enable DAC1 module
    DAC_DHR12R1 = 2048;
    // DAC_SWTRIGRbits.SWTRIG1 = 1; // Start conversion (HW cleared)

    // ADC setup
    ADC1_CR2 = 0x00000001;              // Enable ADC
    RCC_APB2ENR |= (1 << ADC1EN);       // Enable ADC1 clock
    ADC1_SMPR2 = 0x00000000;            // Conversion time: 480+12 cycles
    ADC_CCR = 0x00030000;               // ADC prescaler PCLK2 / 8 = 2 MHz
    ADC1_CR2 = 0x56000001;              // Start conversion, enable external trigger

    // Timer 2 setup
    RCC_APB1ENR.TIM2EN = 1;             // Enable Timer 2 clock
    TIM2_CR2bits.MMS = 1;               // Master Mode selected enabled
    TIM2_CR1.CEN = 0;                    // Disable counter
    TIM2_PSC = 999;                     // Set prescaler APB1 / (PSC+1)
    TIM2_ARR = 1;                        // Set auto-reload value
    NVIC_IntEnable(IVT_INT_TIM2);       // Enable Timer 2 interrupt
    TIM2_DIER.UIE = 1;                   // Enable update interrupt
    TIM2_CR1.CEN = 1;                    // Enable Timer 2 counter

    // Enable global interrupts
    EnableInterrupts();                  // Enable interrupts
}