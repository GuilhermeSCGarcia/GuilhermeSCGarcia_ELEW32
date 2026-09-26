/*__________________________________________________________________________________
|       Embedded Systems - 2023-2
|       Prof. Douglas Renaux
| __________________________________________________________________________________
|
|		Lab - Demo usage of LCD in the BoosterPack MKII
| __________________________________________________________________________________
*/

/*
LAB 4A BASEADO NO PROJETO BASE DO display_demo DISPONIBILIZADO PELO PROFESSOR
*/


/**
 * @file     main.c
 * @author   Douglas Renaux
 * @brief    Basic demo presenting a text on the display
 * @version  v2023-09 for Keil
 ******************************************************************************/

/*------------------------------------------------------------------------------
 *
 *      File includes
 *
 *------------------------------------------------------------------------------*/
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include "grlib.h"
#include "driverlib/adc.h"
#include "driverlib/gpio.h"
#include "driverlib/sysctl.h"
#include "driverlib/uart.h"
#include "driverlib/pin_map.h"
#include "driverlib/rom.h"
#include "driverlib/rom_map.h"
#include "driverlib/interrupt.h"
#include "utils/uartstdio.h"
#include "inc/hw_memmap.h"
#include "inc/hw_types.h"
#include "inc/hw_ints.h"
#include "Crystalfontz128x128_ST7735.h"

/*------------------------------------------------------------------------------
 *
 *      Typedefs and constants
 *
 *------------------------------------------------------------------------------*/

/*------------------------------------------------------------------------------
 *
 *      Global vars
 *
 *------------------------------------------------------------------------------*/
tContext grContext;
int16_t width;
int16_t height;
uint32_t g_ui32SysClock;
uint32_t bufferAxisValues[2];
uint32_t joyXAxis;
uint32_t joyYAxis;
uint32_t countSystick = 0;
uint8_t  flagMostrar = 0;
uint8_t  joyStickButtonFlag; // logica negativa
uint8_t redFlag;
uint8_t greenFlag;
uint8_t blueFlag;
/*------------------------------------------------------------------------------
 *
 *      Functions
 *
 *------------------------------------------------------------------------------*/
/**
 * Initialize the LCD.
 *
 * @returns void    
 * @brief - init display and graphics lib
 */
void DisplaySetup() {
    Crystalfontz128x128_Init();
    Crystalfontz128x128_SetOrientation(LCD_ORIENTATION_UP);

    GrContextInit(&grContext, &g_sCrystalfontz128x128);
		GrFlush(&grContext);
    GrContextFontSet(&grContext, &g_sFontFixed6x8);

    width = GrContextDpyWidthGet(&grContext);
    height = GrContextDpyHeightGet(&grContext);
}

void ConfigureUART(void)
{
    //
    // Enable the GPIO Peripheral used by the UART.
    //
    MAP_SysCtlPeripheralEnable(SYSCTL_PERIPH_GPIOA);

    //
    // Enable UART0
    //
    MAP_SysCtlPeripheralEnable(SYSCTL_PERIPH_UART0);

    //
    // Configure GPIO Pins for UART mode.
    //
    MAP_GPIOPinConfigure(GPIO_PA0_U0RX);
    MAP_GPIOPinConfigure(GPIO_PA1_U0TX);
    MAP_GPIOPinTypeUART(GPIO_PORTA_BASE, GPIO_PIN_0 | GPIO_PIN_1);

    //
    // Initialize the UART for console I/O.
    //
    UARTStdioConfig(0, 115200, g_ui32SysClock);
}


 // Função para contar a quantidade de clocks e de milisegundos
void SysTick_Handler(void) 
{
	
	if(flagMostrar == 0)countSystick++;
	
	if(countSystick == 200)
	{
		flagMostrar = 1;
		countSystick = 0;
	}
}


//Funçao para mostrar os valores lidos
void showUart(void)
{
	
	UARTprintf("POS HORIZONTAL: %i\n",joyXAxis);
	UARTprintf("POS VERTICAL: %i\n",joyYAxis);
	UARTprintf("BOTAO DO ANALOGICO: %i\n",joyStickButtonFlag);	
	UARTprintf("LUZES DO LED(R,G,B):(%i,%i,%i)\n\n",redFlag,greenFlag,blueFlag);
	
}


//Função para iniciar os valores dos botões, baseada em labs anteriores
void
JoyStickButtonInnit(void)
{
    //
    // Enable the GPIO port to which the pushbuttons are connected.
    //
    MAP_SysCtlPeripheralEnable(SYSCTL_PERIPH_GPIOC);
	
		while(!ROM_SysCtlPeripheralReady(SYSCTL_PERIPH_GPIOC));

    //
    // Set each of the button GPIO pins as an input with a pull-up.
    //
    MAP_GPIODirModeSet(GPIO_PORTC_BASE, GPIO_PIN_6, GPIO_DIR_MODE_IN);
    MAP_GPIOPadConfigSet(GPIO_PORTC_BASE, GPIO_PIN_6,
                         GPIO_STRENGTH_2MA, GPIO_PIN_TYPE_STD_WPU);

}


void RBG_Leds_Innit(void)
{
	    // Enable e espera que a porta esteja pronta para acesso
    MAP_SysCtlPeripheralEnable(SYSCTL_PERIPH_GPIOF);
		MAP_SysCtlPeripheralEnable(SYSCTL_PERIPH_GPIOG);
    while(!SysCtlPeripheralReady(SYSCTL_PERIPH_GPIOF));
		while(!SysCtlPeripheralReady(SYSCTL_PERIPH_GPIOG));
	
		MAP_GPIOPinTypeGPIOOutput(GPIO_PORTF_BASE, GPIO_PIN_2 | GPIO_PIN_3);
		MAP_GPIOPinTypeGPIOOutput(GPIO_PORTG_BASE, GPIO_PIN_0);
}

void setRGBLights(void)
{
	//Primeiro vê se o botão não está pressionado
   if(joyStickButtonFlag == 1)
		 {
			 //pega os valores em relação ao centro de medida para buscar a distancia
			int32_t distX = abs((int32_t)joyXAxis - 2048);
			int32_t distY = abs((int32_t)joyYAxis - 2048);
				
			//pega a maior distancia entre os dois 
			int32_t dist = (distX > distY) ? distX : distY;
	 
			 
			//Logica para ascender os leds, quanto mais distante do centro, mais luzes vão se acendendo
			if (dist >= 1792) 
			{
					// Extremo máximo: 1 1 1 (Branco)
					MAP_GPIOPinWrite(GPIO_PORTF_BASE, GPIO_PIN_2 | GPIO_PIN_3, GPIO_PIN_2 | GPIO_PIN_3);
					MAP_GPIOPinWrite(GPIO_PORTG_BASE, GPIO_PIN_0, GPIO_PIN_0);
					redFlag = true;
					greenFlag = true;
					blueFlag = true;
			}
			else if (dist >= 1536) 
			{
					// 1 1 0 (Amarelo: Vermelho + Verde)
					MAP_GPIOPinWrite(GPIO_PORTF_BASE, GPIO_PIN_2 | GPIO_PIN_3, GPIO_PIN_2 | GPIO_PIN_3);
					MAP_GPIOPinWrite(GPIO_PORTG_BASE, GPIO_PIN_0, 0);
					redFlag = true;
					greenFlag = true;
					blueFlag = false;
			}
			else if (dist >= 1280) 
			{
					// 1 0 1 (Magenta/Roxo: Vermelho + Azul)
					MAP_GPIOPinWrite(GPIO_PORTF_BASE, GPIO_PIN_2 | GPIO_PIN_3, GPIO_PIN_2);
					MAP_GPIOPinWrite(GPIO_PORTG_BASE, GPIO_PIN_0, GPIO_PIN_0);
					redFlag = true;
					greenFlag = false;
					blueFlag = true;
			}
			else if (dist >= 1024) 
			{
					// 0 1 1 (Ciano: Verde + Azul)
					MAP_GPIOPinWrite(GPIO_PORTF_BASE, GPIO_PIN_2 | GPIO_PIN_3, GPIO_PIN_3);
					MAP_GPIOPinWrite(GPIO_PORTG_BASE, GPIO_PIN_0, GPIO_PIN_0);
					redFlag = false;
					greenFlag = true;
					blueFlag = true; 
			}
			else if (dist >= 768) 
			{
					// 1 0 0 (Apenas Vermelho)
					MAP_GPIOPinWrite(GPIO_PORTF_BASE, GPIO_PIN_2 | GPIO_PIN_3, GPIO_PIN_2);
					MAP_GPIOPinWrite(GPIO_PORTG_BASE, GPIO_PIN_0, 0);
					redFlag = true;
					greenFlag = false;
					blueFlag = false;
			}
			else if (dist >= 512) 
			{
					// 0 1 0 (Apenas Verde)
					MAP_GPIOPinWrite(GPIO_PORTF_BASE, GPIO_PIN_2 | GPIO_PIN_3, GPIO_PIN_3);
					MAP_GPIOPinWrite(GPIO_PORTG_BASE, GPIO_PIN_0, 0);
					redFlag = false;
					greenFlag = true;
					blueFlag = false;
			}
			else 
			{
					// 0 0 1 (Apenas Azul)
					MAP_GPIOPinWrite(GPIO_PORTF_BASE, GPIO_PIN_2 | GPIO_PIN_3, 0);
					MAP_GPIOPinWrite(GPIO_PORTG_BASE, GPIO_PIN_0, GPIO_PIN_0);
					redFlag = false;
					greenFlag = false;
					blueFlag = true;
			}
		} 
		else 
		{
			 		// 0 0 0 (Apenas Desligado)
					MAP_GPIOPinWrite(GPIO_PORTF_BASE, GPIO_PIN_2 | GPIO_PIN_3, 0);
					MAP_GPIOPinWrite(GPIO_PORTG_BASE, GPIO_PIN_0, 0);
					redFlag = false;
					greenFlag = false;
					blueFlag = false;
		}
}

//Função para inicializar o dispositivo conversor
void ADCInnit()
{
			SysCtlPeripheralEnable(SYSCTL_PERIPH_GPIOE); //Ativa o GPIO dos joysticks
	
		SysCtlPeripheralEnable(SYSCTL_PERIPH_ADC0);
	
		while(!SysCtlPeripheralReady(SYSCTL_PERIPH_ADC0)); //Espera os hardwares ficarem prontos
		while(!SysCtlPeripheralReady(SYSCTL_PERIPH_GPIOE));
	
	GPIOPinTypeADC(GPIO_PORTE_BASE, GPIO_PIN_4 | GPIO_PIN_3); //Habilita as funções digitais
	
	ADCSequenceConfigure(ADC0_BASE,1,ADC_TRIGGER_PROCESSOR,0); //Ativa o sequenciador numero 1
	
	ADCSequenceStepConfigure(ADC0_BASE,1,0,ADC_CTL_CH9); //Le primeiro  o canal nove, onde está o eixo X
	
	ADCSequenceStepConfigure(ADC0_BASE, 1, 1, ADC_CTL_CH0 | ADC_CTL_IE | ADC_CTL_END); //Le o canal zero, onde está o eixo Y, e levando duas flags: pare de ler(end) e fique pronto após ler o Y(ie)

	ADCSequenceEnable(ADC0_BASE, 1); //ativeo para ele ler
	//ADCIntClear(ADC0_BASE, 1); // Limpa qualquer bandeirinha pendente
	
}

/**
 * Main function.
 *
 * @returns int    - never returns
 * @brief - simple demo presenting a text on LCD
 */
int main()
{
		char str[20];
	

    //
    // Run from the PLL at 120 MHz.
    // Note: SYSCTL_CFG_VCO_240 is a new setting provided in TivaWare 2.2.x and
    // later to better reflect the actual VCO speed due to SYSCTL#22.
    //
    
    // see comments in sysctl.h regarding SYSCTL_CFG_VCO_480
    g_ui32SysClock = SysCtlClockFreqSet((SYSCTL_XTAL_25MHZ |
                                       SYSCTL_OSC_MAIN |
                                       SYSCTL_USE_PLL |
                                       SYSCTL_CFG_VCO_240), 120000000);
																			 
																					
		DisplaySetup();
		ADCInnit();
		ConfigureUART();
		JoyStickButtonInnit();
		RBG_Leds_Innit();
		
		
		// Configura pro Systick fazer interrupção de 1ms em 1 ms
		MAP_SysTickPeriodSet(g_ui32SysClock/1000);
		
		// Coloca uma prioridade menor
		MAP_IntPrioritySet(FAULT_SYSTICK, 0x80);
		
		// Habilita a interrupção
		MAP_SysTickIntEnable();
		// Habilita o Systick
		MAP_SysTickEnable();
		// Habilita interrupções do processador
		IntMasterEnable();
		
		
		
		//CODIGO ANTIGO DO PROFESSOR, USADO PARA MOSTRAR NO DISPLAY.
		GrContextForegroundSet(&grContext, ClrWhite);
		GrContextBackgroundSet(&grContext, ClrBlack);


		GrStringDraw(&grContext,"Lab 4", -1, 0, (grContext.psFont->ui8Height+2)*0, true);
		GrStringDraw(&grContext,"Tiva + BoosterPack", -1, 0, (grContext.psFont->ui8Height+2)*1, true);
		sprintf(str,"Proc. clock:%d MHz",g_ui32SysClock/1000000);
		GrStringDraw(&grContext,str, -1, 0, (grContext.psFont->ui8Height+2)*2, true);
		GrStringDraw(&grContext,"---------------------", -1, 0, (grContext.psFont->ui8Height+2)*3, true);
		GrFlush(&grContext);
		while (1) 
			
		{ 
			
				while(flagMostrar)
				{
					ADCProcessorTrigger(ADC0_BASE,1);
					while(!ADCIntStatus(ADC0_BASE,1,false));
					ADCIntClear(ADC0_BASE, 1);
					
	 
					ADCSequenceDataGet(ADC0_BASE, 1, bufferAxisValues);
					joyXAxis = bufferAxisValues[0];
					joyYAxis = bufferAxisValues[1];
					
					joyStickButtonFlag = MAP_GPIOPinRead(GPIO_PORTC_BASE, GPIO_PIN_6) >> 6;
					
					setRGBLights();
					
				
					showUart();
					flagMostrar = 0;
				}
		}
}

