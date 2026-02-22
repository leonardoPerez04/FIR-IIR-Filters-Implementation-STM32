#include "bpf_FIR_fs8000_fc300_cof.h"

float yn, x;
unsigned int adc_value, y;

void Proceso();

void main() {
   ADC_Set_Input_Channel(_ADC_CHANNEL_0);    // Set ADC channel 0 as an analog input
   ADC1_Init();
   DAC1_Init(_DAC_CH1_ENABLE);                   // Initialize DAC1 module for STM32 device, channel 1

   //Configuración del adc1
   ADC1_CR2=0x00000001;              //Habilita ADC
   RCC_APB2ENR|=1<<ADC1EN;  //HABILITA EL RELOJ DEL ADC1
   ADC1_SMPR2=0x00000000;        //Tiempo de conversión de 480+12 ciclos= 492/42E6 = 1.171428571E-5
   ADC_CCR=0x00030000;               //ADC prescaler PCLK2 dividido por 8        = 2MHz
   ADC1_CR2=0x56000001;              //Iniciar la conversión de canales regulares.
                                                            //Habilitar trigger externo para canales regulares
   //Configuración del dac1
   GPIO_Analog_Input(&GPIOA_BASE,_GPIO_PINMASK_4);//HABILITA EL PA4 EN MODO ANALÓGICO
   RCC_APB1ENR.B29=1;             //HABILITA EL RELOJ DEL BUS APB1 AL MODULO DAC
   //DAC_CRbits.TSEL1=4;            //SELECCIONA DISPARO POR HARDWARE TIMER 2
   DAC_CR+=0X38;                       //SELECCIÓN DE DISPARO POR SOFTWARE Y ENABLE
   DAC_CRbits.TSEL1=7;             //SELECCIÓN DE DISPARO POR SOFTWARE
   DAC_CRbits.TEN1=1;               //Habilita conversión por disparo
   DAC_CRbits.BOFF1=1;             //ENCIENDE EL BUFFER DE SALIDA DEL DAC1
   DAC_CRbits.EN1=1;                  //ENCIENDE EL MODULO DAC1
   DAC_DHR12R1=2048;
   //DAC_SWTRIGRbits.SWTRIG1=1;   //INICIA LA CONVERSIÓN. ES BORRADA POR HW EN CUANTO
                                                                  // TERMINA
   while(1) //Bucle principal
        Proceso();
}
//total_datos=sizeof(vec)/sizeof(unsigned int);

void Proceso()
{
       short i, k, m;
       float u[N];

       adc_value = ADC1_Get_Sample(0);         //PA0 es la entrada al canal 0 del ADC1
       x= (float) (adc_value<<1);
       //Rutina de filtrado FIR por muestra
       u[0]=x;
       yn = 0;
       for (i = 0; i< N; i++)
          yn += (h[i] * u[i]);
       for (i = N-1; i > 0; i--)
          u[i] = u[i-1];
       //y= (unsigned) yn;
       y= (unsigned int) yn;
       DAC1_Ch1_Output(y<<1);
}

