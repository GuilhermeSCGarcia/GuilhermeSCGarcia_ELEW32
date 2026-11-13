// Original file in Keil\TM4C_DFP\1.1.0\Device\Include\TM4C129
// Modified for purposes of integration to TivaWare
// Changes: main setsup clock/PLL
// By: Douglas Renaux - Oct 2023

// DR changes: file inclusions
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

/* This is a small demo of the high-performance ThreadX kernel.  It includes examples of eight
   threads of different priorities, using a message queue, semaphore, mutex, event flags group, 
   byte pool, and block pool.  */

#include "tx_api.h"

// DR changes: file inclusions
#include "TM4C129.h"				//also has declaration of SystemCoreClock
#include "driverlib/sysctl.h"		//SysCtlClockFreqSet
#include "grlib.h" //tela
#include "driverlib/rom_map.h" //botão
#include "driverlib/rom.h"
#include "driverlib/gpio.h" //gpio
#include "inc/hw_memmap.h" //hardware
#include "driverlib/adc.h"
#include "Crystalfontz128x128_ST7735.h" //tela

#define DEMO_STACK_SIZE         1024
#define DEMO_BYTE_POOL_SIZE     9120
#define NUM_MENSAGENS_FILA 25 // Quantas mensagens cabem na fila

/* Define the ThreadX object control blocks...  */

TX_THREAD               thread_0;
TX_THREAD               thread_1;
TX_THREAD								thread_2;
TX_BYTE_POOL            byte_pool_0;
UCHAR                   memory_area[DEMO_BYTE_POOL_SIZE];
TX_QUEUE 								fila0;
TX_QUEUE 								fila1;

/* Variáveis globais */
tContext grContext;
int16_t width;
int16_t height;
uint32_t estado_filtro;
uint32_t estado_confirmado;
uint32_t frequencia;
uint32_t bufferAxisValues[2];
uint32_t joyXAxis;
CHAR *pointer_fila;
UINT tamanho_fila_bytes = NUM_MENSAGENS_FILA * sizeof(ULONG);

/* Define thread prototypes.  */
void    thread_0_entry(ULONG thread_input);
void    thread_1_entry(ULONG thread_input);
void    thread_2_entry(ULONG thread_input);

/* pilhas estáticas sem uso por enquanto */
UCHAR thread_0_stack[DEMO_STACK_SIZE];
UCHAR thread_1_stack[DEMO_STACK_SIZE];

typedef enum 
{
	ATUALIZA_FREQ,
	ATUALIZA_FILTRO,
	ATUALIZA_CONFIRMA
}Mensagem;


/* FUNÇÕES */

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

/* Define main entry point.  */

int main()
{
    //
    // Run from the PLL at 120 MHz.
    // Note: SYSCTL_CFG_VCO_240 is a new setting provided in TivaWare 2.2.x and
    // later to better reflect the actual VCO speed due to SYSCTL#22.
    //
    
    // see comments in sysctl.h regarding SYSCTL_CFG_VCO_480
    SystemCoreClock = SysCtlClockFreqSet((SYSCTL_XTAL_25MHZ |
																					SYSCTL_OSC_MAIN |
																					SYSCTL_USE_PLL |
																					SYSCTL_CFG_VCO_240), 120000000);
																			 
		MAP_SysCtlPeripheralEnable(SYSCTL_PERIPH_GPIOL);
		while(!SysCtlPeripheralReady(SYSCTL_PERIPH_GPIOL));
		// 3. Define a direção como ENTRADA
		MAP_GPIODirModeSet(GPIO_PORTL_BASE, GPIO_PIN_1 | GPIO_PIN_2, GPIO_DIR_MODE_IN);

		//4. Configura os parâmetros elétricos e liga o Pull-Up interno
		MAP_GPIOPadConfigSet(GPIO_PORTL_BASE, GPIO_PIN_1 | GPIO_PIN_2,
                     GPIO_STRENGTH_2MA, GPIO_PIN_TYPE_STD_WPU);
		
		DisplaySetup();															 
		ADCInnit();													
	  JoyStickButtonInnit();
		estado_filtro = 0;
		estado_confirmado = 0;
		frequencia = 200;
	
	
    /* Enter the ThreadX kernel.  */
    tx_kernel_enter();
}


/* Define what the initial system looks like.  */

void    tx_application_define(void *first_unused_memory)
{

		CHAR    *pointer = TX_NULL;

    tx_byte_pool_create(&byte_pool_0, "byte pool 0", memory_area, DEMO_BYTE_POOL_SIZE);
	

    tx_byte_allocate(&byte_pool_0, (VOID **) &pointer, DEMO_STACK_SIZE, TX_NO_WAIT);

    tx_thread_create(&thread_0, "thread 0", thread_0_entry, 0,  pointer, DEMO_STACK_SIZE, 1, 1, 10, TX_AUTO_START);
	
    tx_byte_allocate(&byte_pool_0, (VOID **) &pointer, DEMO_STACK_SIZE, TX_NO_WAIT);

    tx_thread_create(&thread_1, "thread 1", thread_1_entry, 0,  pointer, DEMO_STACK_SIZE, 1, 1, 10, TX_AUTO_START);
	
    tx_byte_allocate(&byte_pool_0, (VOID **) &pointer, DEMO_STACK_SIZE, TX_NO_WAIT);

    tx_thread_create(&thread_2, "thread 2", thread_2_entry, 0,  pointer, DEMO_STACK_SIZE, 1, 1, 10, TX_AUTO_START);
						
		tx_byte_allocate(&byte_pool_0, (VOID **) &pointer_fila, tamanho_fila_bytes, TX_NO_WAIT);
		
		tx_queue_create(&fila0, "fila 0", TX_1_ULONG, pointer_fila, tamanho_fila_bytes);

		tx_byte_allocate(&byte_pool_0, (VOID **) &pointer_fila, tamanho_fila_bytes, TX_NO_WAIT);
		
		tx_queue_create(&fila1, "fila 1", TX_1_ULONG, pointer_fila, tamanho_fila_bytes);
}



/* Thread das entradas da IHM  */
void    thread_0_entry(ULONG thread_input)
{

    while(1)
		{
				uint32_t botao1, botao2;
				botao1 = MAP_GPIOPinRead(GPIO_PORTL_BASE, GPIO_PIN_1);
				botao2 = MAP_GPIOPinRead(GPIO_PORTL_BASE, GPIO_PIN_2);
				
				// vê o estado dos botões
				if (botao1 == 0)
				{
					estado_filtro = !estado_filtro;
					Mensagem msg = ATUALIZA_FILTRO;
					ULONG msg_envio = (ULONG) msg;
					tx_queue_send(&fila0, &msg_envio, TX_WAIT_FOREVER);

				}
				
				if (botao2 == 0)
				{
					estado_confirmado = !estado_confirmado;
					Mensagem msg = ATUALIZA_CONFIRMA;
					ULONG msg_envio = (ULONG) msg;
					//envio pra tela
					tx_queue_send(&fila0, &msg_envio, TX_WAIT_FOREVER);
					//envio pro filtro
					tx_queue_send(&fila1, &msg_envio, TX_WAIT_FOREVER);
				}
				
				// vê o estado do joystick
				ADCProcessorTrigger(ADC0_BASE,1);
				while(!ADCIntStatus(ADC0_BASE,1,false));
				ADCIntClear(ADC0_BASE, 1);					
	 
				ADCSequenceDataGet(ADC0_BASE, 1, bufferAxisValues);
				joyXAxis = bufferAxisValues[0];
					
				if (joyXAxis > 3000)
				{
					frequencia += 100;
					Mensagem msg = ATUALIZA_FREQ;
					ULONG msg_envio = (ULONG) msg;
					tx_queue_send(&fila0, &msg_envio, TX_WAIT_FOREVER);
				}
				else if (joyXAxis < 1000)
				{
					frequencia -= 100;
					Mensagem msg = ATUALIZA_FREQ;
					ULONG msg_envio = (ULONG) msg;
					tx_queue_send(&fila0, &msg_envio, TX_WAIT_FOREVER);
				}
					
				// delay de 200 ms
				SysCtlDelay(8000000); 
		}
}

/* Thread da tela */
void thread_1_entry(ULONG thread_input)
{
	  char str[20];

		GrContextForegroundSet(&grContext, ClrWhite);
		GrContextBackgroundSet(&grContext, ClrBlack);
		
		int32_t yPos = ((grContext.psFont->ui8Height + 2) * 6) + (grContext.psFont->ui8Height / 2);


		GrStringDraw(&grContext,"Filtro Passa Baixas", -1, 0, (grContext.psFont->ui8Height+2)*1, true);
		GrStringDraw(&grContext,"---------------------", -1, 0, (grContext.psFont->ui8Height+2)*2, true);
		GrStringDraw(&grContext,"Filtro : OFF", -1, 0, (grContext.psFont->ui8Height+2)*3, true);
		GrStringDraw(&grContext,"Freq. de Corte (fc):", -1, 0, (grContext.psFont->ui8Height+2)*5, true);
		sprintf(str,"<<%5d Hz >>",frequencia);
		GrStringDrawCentered(&grContext,str, -1, 64, yPos, true);
		GrStringDraw(&grContext,"(200Hz - 10kHz)", -1, 0, (grContext.psFont->ui8Height+2)*7, true);
		GrStringDraw(&grContext,"B1: on/off", -1, 0, (grContext.psFont->ui8Height+2)*9, true);
		GrStringDraw(&grContext,"JOY: mudar fc", -1, 0, (grContext.psFont->ui8Height+2)*10, true);
		GrStringDraw(&grContext,"B2: confirmar", -1, 0, (grContext.psFont->ui8Height+2)*11, true);

		GrFlush(&grContext);
		
		//Fica esperando mudanças para mostrar na tela
		
		while(1)
		{
			ULONG msg_recebida;
			tx_queue_receive(&fila0, &msg_recebida, TX_WAIT_FOREVER);
			
			Mensagem msg = (Mensagem) msg_recebida;
			
			switch(msg)
			{
				case ATUALIZA_FREQ:
				
					if (frequencia <= 200)
					{		
						frequencia = 200;
						sprintf(str," [%5d Hz >>",frequencia);
					}
						
					else if (frequencia >= 10000)
					{				
						frequencia = 10000;
						sprintf(str,"<<%5d Hz ] ",frequencia);
					}
					else
					{
						sprintf(str,"<<%5d Hz >>",frequencia);
					}
					
					GrStringDrawCentered(&grContext,str, -1, 64, yPos, true);
					break;
				
				case ATUALIZA_FILTRO:
				
					if (estado_filtro == 0)
					{
						GrStringDraw(&grContext,"Filtro : OFF", -1, 0, (grContext.psFont->ui8Height+2)*3, true);
					}
					else
					{
						GrStringDraw(&grContext,"Filtro : ON ", -1, 0, (grContext.psFont->ui8Height+2)*3, true);
					}
					
					break;
				
				case ATUALIZA_CONFIRMA:
				
					if (estado_confirmado == 1)
					{
						GrStringDraw(&grContext,"B2: editar   ", -1, 0, (grContext.psFont->ui8Height+2)*11, true);
					}
					else
					{
						GrStringDraw(&grContext,"B2: confirmar", -1, 0, (grContext.psFont->ui8Height+2)*11, true);
					}
					break;
			}
			GrFlush(&grContext);
		}
}

/* Thread do filtro*/
void thread_2_entry(ULONG thread_input)
{ 
	 /*while (1) 
	 {
		 UINT status = tx_queue_receive(&fila0, &msg_recebida, TX_NO_WAIT);
		 if (status == TX_SUCCESS)
		{
			// Recebeu a mensagem, atualiza o estado do filtro e a frequencia
		}
	 }*/
}
