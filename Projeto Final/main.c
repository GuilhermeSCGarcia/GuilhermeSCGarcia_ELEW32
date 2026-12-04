// Original file in Keil\TM4C_DFP\1.1.0\Device\Include\TM4C129
// Modified for purposes of integration to TivaWare
// Changes: main setsup clock/PLL
// By: Douglas Renaux - Oct 2023

// DR changes: file inclusions
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include "hw_innit.h"
#include "filtros.h"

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
#include "driverlib/pin_map.h"
#include "driverlib/udma.h" //udma
#include "driverlib/timer.h" // timer
#include "driverlib/pwm.h" //pwm
#include "driverlib/interrupt.h" //interrupções
#include "inc/hw_memmap.h" //hardware
#include "inc/hw_types.h"
#include "inc/hw_ints.h"
#include "inc/hw_adc.h"
#include "driverlib/adc.h"
#include "Crystalfontz128x128_ST7735.h" //tela
#include "tx_port.h"

/*DEFINES*/



//ThreadX
#define DEMO_STACK_SIZE         2048
#define DEMO_BYTE_POOL_SIZE     9120
#define NUM_MENSAGENS_FILA 10 // Quantas mensagens cabem na fila
#define FLAG_ACORDA (1 << 0)

/* Define the ThreadX object control blocks...  */

TX_THREAD               thread_0;
TX_THREAD               thread_1;
TX_THREAD								thread_2;
TX_BYTE_POOL            byte_pool_0;
UCHAR                   memory_area[DEMO_BYTE_POOL_SIZE];
TX_QUEUE 								fila0;
TX_QUEUE 								fila1;
TX_EVENT_FLAGS_GROUP                    acorda;



/* Variáveis globais */
tContext grContext;
int16_t width;
int16_t height;
uint32_t estado_filtro;
uint32_t estado_confirmado;
uint32_t frequencia1;
uint32_t bufferAxisValues[2];
uint32_t joyXAxis;
uint32_t joyYAxis;
uint32_t joyStickButtonFlag;
CHAR *pointer_fila;
UINT tamanho_fila_bytes = NUM_MENSAGENS_FILA * sizeof(ULONG);
uint32_t frequencia_atual;
uint32_t frequencia2;
bool habilitarFiltragem;

//Variaveis de debug do led
bool acenderLED1 = false;
uint32_t cnt_led = 0;

//Variaveis de sincronismo do PWM
volatile uint32_t  iteradorPWM = 0;
volatile uint32_t iterador_de_sincronismoPWM = 0;

// Buffers Ping-Pong do uDMA
uint16_t buffer_principal[TAMANHO_BLOCO];
uint16_t buffer_alternativo[TAMANHO_BLOCO];
volatile uint16_t *pbuffer_pronto = 0;

// Tabela de Controle dos Canais do uDMA (alinhamento obrigatório de 1024 bytes)
uint8_t TabelaControleDMA[1024] __attribute__((aligned(1024)));

/* Define thread prototypes.  */
void    thread_0_entry(ULONG thread_input);
void    thread_1_entry(ULONG thread_input);
void    thread_2_entry(ULONG thread_input);

/* pilhas estáticas sem uso por enquanto */
UCHAR thread_0_stack[DEMO_STACK_SIZE];
UCHAR thread_1_stack[DEMO_STACK_SIZE];

// enum das mudanças que podem ser feitas
typedef enum 
{
	ATUALIZA_FREQ1,
	ATUALIZA_FREQ2,
	ATUALIZA_FILTRO,
	ATUALIZA_CONFIRMA,
	MUDA_TELA1,
	MUDA_TELA2,
	MUDAR_DE_TELA
}Mensagem;

// enum das telas possíveis
typedef enum {
    TELA_SELECAO,
    TELA_FPB, // Filtro Passa-Baixas
    TELA_FPA, // Filtro Passa-Altas
    TELA_FPF  // Filtro Passa-Faixa
} TelaAtual;

volatile TelaAtual tela_atual = TELA_SELECAO; // Exemplo de tela inicial

typedef struct {
    Mensagem msg;         
    int32_t tipo_filtro;
    int32_t freq1;
    int32_t freq2;
    int32_t estado_filtro;
    int32_t confirmacao;
} DadosMudanca;

// Variável que guarda qual filtro está destacado no menu
volatile TipoFiltro filtro_selecionado = FILTRO_PASSA_ALTAS;


/* FUNÇÕES */

/**
 * Initialize the LCD.
 *
 * @returns void    
 * @brief - init display and graphics lib
 */

void blink_led(uint8_t led) 
{
   if(acenderLED1 == true)
	{
		if (led == USER_LED1 || led == USER_LED2) 
			{
				GPIOPinWrite(GPIO_PORTF_BASE, USER_LED3, 0x0);              //apaga o led 3
		GPIOPinWrite(GPIO_PORTN_BASE, USER_LED1 | USER_LED2, led);  //acende ou o led1 ou o led2 dependendo da entrada
		} 
			else if (led == USER_LED3) 
			{
		GPIOPinWrite(GPIO_PORTN_BASE, USER_LED1 | USER_LED2, 0x0);  //apaga o led 1 e o led 2
		GPIOPinWrite(GPIO_PORTF_BASE, USER_LED3, led);              //acende o led 3
		}
	}
	else
	{
    GPIOPinWrite(GPIO_PORTN_BASE, USER_LED1 | USER_LED2, 0x0);    //apaga o led 1 e o led 2
    GPIOPinWrite(GPIO_PORTF_BASE, USER_LED3, 0x0);                //apaga o led 3
	}
}



/* INTERRUPÇÕES*/

void ADC0SS3_Handler(void)
{
	// Limpa o ACK da Interrupção
    ADCIntClearEx(ADC0_BASE, ADC_INT_DMA_SS3);
//	acenderLED1 = !acenderLED1;

//	if (++cnt_led >= 100)
//	{
//    	cnt_led = 0;
//    	acenderLED1 = !acenderLED1;
//    	blink_led(USER_LED1);
//	}

	  // Se a estrutura do buffer A foi a que conclui a transferência
    if (uDMAChannelModeGet(UDMA_CHANNEL_ADC3 | UDMA_PRI_SELECT) == UDMA_MODE_STOP)
    {
		// Buffer A prontro para ser processado
        pbuffer_pronto = buffer_principal;
		// Rearma a estrutura primária para a próxima rodada
        uDMAChannelTransferSet(UDMA_CHANNEL_ADC3 | UDMA_PRI_SELECT, UDMA_MODE_PINGPONG,
                               (void *)(ADC0_BASE + ADC_O_SSFIFO3), buffer_principal, TAMANHO_BLOCO);
    }
 	// Se foi o buffer B que concluiu
    if (uDMAChannelModeGet(UDMA_CHANNEL_ADC3 | UDMA_ALT_SELECT) == UDMA_MODE_STOP)
    {
		// Buffer B prontro para ser processado
        pbuffer_pronto = buffer_alternativo;
		// Rearma a estrutura primária para a próxima rodada
        uDMAChannelTransferSet(UDMA_CHANNEL_ADC3 | UDMA_ALT_SELECT, UDMA_MODE_PINGPONG,
                               (void *)(ADC0_BASE + ADC_O_SSFIFO3), buffer_alternativo, TAMANHO_BLOCO);
    }
	//Avisa a thread do filtro que tem bloco para ser lido
    tx_event_flags_set(&acorda,FLAG_ACORDA,TX_OR);
}

void PWM0_3_Handler()
{
		// Da clear no ACK da Interrupção
    PWMGenIntClear(PWM0_BASE,  PWM_GEN_3, PWM_INT_CNT_ZERO);

	// Divisor de clock
	iterador_de_sincronismoPWM++;
	if(iterador_de_sincronismoPWM < 5)
	{
		return;
	}

	iterador_de_sincronismoPWM = 0;


	// Se houver bloco ativo, atualiza o PWM
    if (pPwmAtivo != 0)
    {
        PWMPulseWidthSet(PWM0_BASE, PWM_OUT_6, pPwmAtivo[iteradorPWM]);
    }
	iteradorPWM++;
    if (iteradorPWM >= TAMANHO_BLOCO)
    {
        iteradorPWM = 0;
        if (pPwmProximo != 0)
        {
            pPwmAtivo = pPwmProximo;
            pPwmProximo = 0;
        }
        else
        {
            pPwmAtivo = 0;
        }
    }
}

//Iniciar ele, fazer contar
void Timer0_Start() {
  TimerEnable(TIMER0_BASE, TIMER_A); // Habilita o timer para funcionar
  //TimerIntClear(TIMER0_BASE, TIMER_TIMA_TIMEOUT); //Da clear para caso esteja ativo
  //TimerIntEnable(TIMER0_BASE, TIMER_TIMA_TIMEOUT); //Habilita a interrupção
  //IntEnable(INT_TIMER0A); //habilita a interrupção
}

void limpar_tela(void)
{
    tRectangle rect = {0, 0, 127, 127}; // Ajuste se sua tela tiver outra resolução
    GrContextForegroundSet(&grContext, ClrBlack);
    GrRectFill(&grContext, &rect);
    GrContextForegroundSet(&grContext, ClrWhite);
}

void desenha_FPB()
{
		char str[20];
	
		// Cor do texto
		GrContextForegroundSet(&grContext, ClrWhite);
	  // Cor do fundo
		GrContextBackgroundSet(&grContext, ClrBlack);
		
	  // Pra centralizar os elementos na tela
		int32_t yPos1 = ((grContext.psFont->ui8Height + 2) * 5) + (grContext.psFont->ui8Height / 2);
	  int32_t yPos2 = ((grContext.psFont->ui8Height + 2) * 1.4) + (grContext.psFont->ui8Height / 2);

		GrStringDraw(&grContext,"Filtro Passa Baixas", -1, 0, (grContext.psFont->ui8Height+2)*1, true);
		GrStringDraw(&grContext,"---------------------", -1, 0, (grContext.psFont->ui8Height+2)*2, true);
		GrStringDraw(&grContext,"Filtro : OFF", -1, 0, (grContext.psFont->ui8Height+2)*3, true);
		GrStringDraw(&grContext,"Freq. de Corte (fc):", -1, 0, (grContext.psFont->ui8Height+2)*4, true);
		// Muda a cor do texto para amarelo
		GrContextForegroundSet(&grContext, ClrYellow);

		sprintf(str,"<<%5d Hz >>",frequencia1);
		GrStringDrawCentered(&grContext,str, -1, 64, yPos1, true);

		// Volta pro branco
		GrContextForegroundSet(&grContext, ClrWhite);
		GrStringDraw(&grContext,"(200Hz - 10kHz)", -1, yPos2, (grContext.psFont->ui8Height+2)*6, true);
		GrStringDraw(&grContext,"B1: on/off", -1, 0, (grContext.psFont->ui8Height+2)*8, true);
		GrStringDraw(&grContext,"JOY <>: mudar fc", -1, 0, (grContext.psFont->ui8Height+2)*9, true);
		GrStringDraw(&grContext,"BJOY: trocar filtro", -1, 0, (grContext.psFont->ui8Height+2)*10, true);
		GrStringDraw(&grContext,"B2: confirmar", -1, 0, (grContext.psFont->ui8Height+2)*11, true);

		GrFlush(&grContext);
}

void desenha_FPA()
{
		char str[20];
	
		GrContextForegroundSet(&grContext, ClrWhite);
		GrContextBackgroundSet(&grContext, ClrBlack);
		
	  // Pra centralizar os elementos na tela
		int32_t yPos1 = ((grContext.psFont->ui8Height + 2) * 5) + (grContext.psFont->ui8Height / 2);
	  int32_t yPos2 = ((grContext.psFont->ui8Height + 2) * 1.4) + (grContext.psFont->ui8Height / 2);


		GrStringDraw(&grContext,"Filtro Passa Altas", -1, 0, (grContext.psFont->ui8Height+2)*1, true);
		GrStringDraw(&grContext,"---------------------", -1, 0, (grContext.psFont->ui8Height+2)*2, true);
		GrStringDraw(&grContext,"Filtro : OFF", -1, 0, (grContext.psFont->ui8Height+2)*3, true);
		GrStringDraw(&grContext,"Freq. de Corte (fc):", -1, 0, (grContext.psFont->ui8Height+2)*4, true);
		// Muda a cor do texto para amarelo
		GrContextForegroundSet(&grContext, ClrYellow);

		sprintf(str,"<<%5d Hz >>",frequencia1);
		GrStringDrawCentered(&grContext,str, -1, 64, yPos1, true);

		// Volta pro branco
		GrContextForegroundSet(&grContext, ClrWhite);
		GrStringDraw(&grContext,"(200Hz - 10kHz)", -1, yPos2, (grContext.psFont->ui8Height+2)*6, true);
		GrStringDraw(&grContext,"B1: on/off", -1, 0, (grContext.psFont->ui8Height+2)*8, true);
		GrStringDraw(&grContext,"JOY <>: mudar fc", -1, 0, (grContext.psFont->ui8Height+2)*9, true);
		GrStringDraw(&grContext,"BJOY: trocar filtro", -1, 0, (grContext.psFont->ui8Height+2)*10, true);
		GrStringDraw(&grContext,"B2: confirmar", -1, 0, (grContext.psFont->ui8Height+2)*11, true);

		GrFlush(&grContext);
}

void desenha_FPF()
{
		char str[20];
	
		GrContextForegroundSet(&grContext, ClrWhite);
		GrContextBackgroundSet(&grContext, ClrBlack);
		
		// Para centralizar os elementos na tela
		int32_t yPos1 = ((grContext.psFont->ui8Height + 2) * 5) + (grContext.psFont->ui8Height / 2);
		int32_t yPos2 = ((grContext.psFont->ui8Height + 2) * 7) + (grContext.psFont->ui8Height / 2);


		GrStringDraw(&grContext,"Filtro Passa Faixa", -1, 0, (grContext.psFont->ui8Height+2)*1, true);
		GrStringDraw(&grContext,"---------------------", -1, 0, (grContext.psFont->ui8Height+2)*2, true);
		GrStringDraw(&grContext,"Filtro : OFF", -1, 0, (grContext.psFont->ui8Height+2)*3, true);
		GrStringDraw(&grContext,"FC superior:", -1, 0, (grContext.psFont->ui8Height+2)*4, true);
		// Muda a cor do texto para amarelo
		GrContextForegroundSet(&grContext, ClrYellow);

		sprintf(str,"<<%5d Hz >>",frequencia1);
		GrStringDrawCentered(&grContext,str, -1, 64, yPos1, true);

		// Volta pro branco
	 GrContextForegroundSet(&grContext, ClrWhite);
		GrStringDraw(&grContext,"FC inferior:", -1, 0, (grContext.psFont->ui8Height+2)*6, true);
		sprintf(str,"<<%5d Hz >>",frequencia2);
		GrStringDrawCentered(&grContext,str, -1, 64, yPos2, true);
		GrStringDraw(&grContext,"B1: on/off", -1, 0, (grContext.psFont->ui8Height+2)*8, true);
		GrStringDraw(&grContext,"JOY <>: mudar fc", -1, 0, (grContext.psFont->ui8Height+2)*9, true);
		GrStringDraw(&grContext,"BJOY: trocar filtro", -1, 0, (grContext.psFont->ui8Height+2)*10, true);
		GrStringDraw(&grContext,"B2: confirmar", -1, 0, (grContext.psFont->ui8Height+2)*11, true);

		GrFlush(&grContext);
}

void desenha_seleciona()
{
	
		GrContextForegroundSet(&grContext, ClrWhite);
		GrContextBackgroundSet(&grContext, ClrBlack);

	  int32_t yPos1 = ((grContext.psFont->ui8Height + 2) * 4) + (grContext.psFont->ui8Height / 2);
		int32_t yPos2 = ((grContext.psFont->ui8Height + 2) * 5) + (grContext.psFont->ui8Height / 2);
		int32_t yPos3 = ((grContext.psFont->ui8Height + 2) * 6) + (grContext.psFont->ui8Height / 2);
	
		GrStringDraw(&grContext,"Selecione o filtro:", -1, 0, (grContext.psFont->ui8Height+2)*2, true);
		GrStringDraw(&grContext,"---------------------", -1, 0, (grContext.psFont->ui8Height+2)*3, true);
		GrContextForegroundSet(&grContext, ClrYellow);
		GrStringDraw(&grContext,"Passa Altas", -1, 32, yPos1, true);
		GrContextForegroundSet(&grContext, ClrWhite);
		GrStringDraw(&grContext,"Passa Faixa", -1, 32, yPos2, true);
		GrStringDraw(&grContext,"Passa Baixas", -1, 32, yPos3, true);
		GrStringDraw(&grContext,"JOY ^v: mudar filtro", -1, 0, (grContext.psFont->ui8Height+2)*9, true);
		GrStringDraw(&grContext,"BJOY: confirmar", -1, 0, (grContext.psFont->ui8Height+2)*10, true);

		GrFlush(&grContext);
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
		// Define a direção como ENTRADA
		MAP_GPIODirModeSet(GPIO_PORTL_BASE, GPIO_PIN_1 | GPIO_PIN_2, GPIO_DIR_MODE_IN);

		// Configura os parâmetros elétricos e liga o Pull-Up interno
		MAP_GPIOPadConfigSet(GPIO_PORTL_BASE, GPIO_PIN_1 | GPIO_PIN_2,
                     GPIO_STRENGTH_2MA, GPIO_PIN_TYPE_STD_WPU);
		
		// Inicializações
		DisplaySetup(&grContext, &width, &height);														 
		ADCInnit();
    uDMAInnit(TabelaControleDMA, buffer_principal, buffer_alternativo, TAMANHO_BLOCO);
    timerInit();
    PWMInnit();													
	  JoyStickButtonInnit();
		LEDS_innit();
		IntPrioritySet(INT_PWM0_3, 3 << 5);  //ajustando a priordade para 3
		IntPrioritySet(INT_ADC0SS3, 4 << 5); // ajustando a prioridade para 4
		estado_filtro = 0;
		estado_confirmado = 0;
		habilitarFiltragem = 0;
		frequencia1 = 200;
		frequencia2 = 200;
    Inicializar_FiltroFIR_DSP();
		frequencia_atual = 0;
	
    /* Enter the ThreadX kernel.  */
    tx_kernel_enter();
}


/* Define what the initial system looks like.  */

void    tx_application_define(void *first_unused_memory)
{

		CHAR    *pointer = TX_NULL;

    tx_byte_pool_create(&byte_pool_0, "byte pool 0", memory_area, DEMO_BYTE_POOL_SIZE);
	

    tx_byte_allocate(&byte_pool_0, (VOID **) &pointer, DEMO_STACK_SIZE, TX_NO_WAIT);

    tx_thread_create(&thread_0, "thread 0", thread_0_entry, 0,  pointer, DEMO_STACK_SIZE, 2, 2, 10, TX_AUTO_START);
	
    tx_byte_allocate(&byte_pool_0, (VOID **) &pointer, DEMO_STACK_SIZE, TX_NO_WAIT);

    tx_thread_create(&thread_1, "thread 1", thread_1_entry, 0,  pointer, DEMO_STACK_SIZE, 3, 3, 10, TX_AUTO_START);
	
    tx_byte_allocate(&byte_pool_0, (VOID **) &pointer, DEMO_STACK_SIZE, TX_NO_WAIT);

    tx_thread_create(&thread_2, "thread 2", thread_2_entry, 0,  pointer, DEMO_STACK_SIZE, 1, 1, 10, TX_AUTO_START);
	
		UINT tamanho_msg_ulong = sizeof(DadosMudanca) / sizeof(ULONG);
		ULONG tamanho_fila_bytes = NUM_MENSAGENS_FILA * sizeof(DadosMudanca);
						
		tx_byte_allocate(&byte_pool_0, (VOID **) &pointer_fila, tamanho_fila_bytes, TX_NO_WAIT);
		
		tx_queue_create(&fila0, "fila 0", tamanho_msg_ulong, pointer_fila, tamanho_fila_bytes);

		tx_byte_allocate(&byte_pool_0, (VOID **) &pointer_fila, tamanho_fila_bytes, TX_NO_WAIT);
		
		tx_queue_create(&fila1, "fila 1", tamanho_msg_ulong, pointer_fila, tamanho_fila_bytes);

    tx_event_flags_create(&acorda, "acorda");
}

/* Thread das entradas da IHM  */
void    thread_0_entry(ULONG thread_input)
{

    while(1)
		{
				uint32_t botao1, botao2;
				botao1 = MAP_GPIOPinRead(GPIO_PORTL_BASE, GPIO_PIN_1);
				botao2 = MAP_GPIOPinRead(GPIO_PORTL_BASE, GPIO_PIN_2);
			
			uint32_t botao1_ant = 1;
			uint32_t botao2_ant = 1;
			uint32_t joyBtn_ant = 1;
				
				// vê o estado dos botões
				if (botao1 == 0 && botao1_ant == 1)
				{
					//quero mudar o estado do filtro
					if(tela_atual != TELA_SELECAO)
					{
						estado_filtro = !estado_filtro;
						Mensagem msg = ATUALIZA_FILTRO;
						ULONG msg_envio = (ULONG) msg;
						tx_queue_send(&fila0, &msg_envio, TX_WAIT_FOREVER);
					}

				}
				botao1_ant = botao1;
				
				if (botao2 == 0 && botao2_ant == 1)
				{
					//quero confirmar os parâmetros
					if(tela_atual != TELA_SELECAO)
					{
							habilitarFiltragem = !habilitarFiltragem;
							estado_confirmado = !estado_confirmado;
						
							DadosMudanca pacote;
							Mensagem msg = ATUALIZA_CONFIRMA;
							ULONG msg_envio = (ULONG) msg;
						
							DadosMudanca pacote;
							pacote.msg = ATUALIZA_CONFIRMA;
							pacote.estado_filtro = estado_filtro;
							pacote.tipo_filtro = filtro_selecionado;
						  pacote.freq1 = frequencia1;
							pacote.freq2 = frequencia2;
						
							//envio pra tela
							tx_queue_send(&fila0, &msg_envio, TX_WAIT_FOREVER);
							//envio pro filtro
							tx_queue_send(&fila1, &msg_envio, TX_WAIT_FOREVER);
					}
				}
				botao2_ant = botao2;
				
				// vê o estado do joystick e do botão
				ADCProcessorTrigger(ADC1_BASE,1);
				while(!ADCIntStatus(ADC1_BASE,1,false));
				ADCIntClear(ADC1_BASE, 1);					
	 
				ADCSequenceDataGet(ADC1_BASE, 1, bufferAxisValues);
				joyXAxis = bufferAxisValues[0]; 
				joyYAxis = bufferAxisValues[1];
					
				joyStickButtonFlag = MAP_GPIOPinRead(GPIO_PORTC_BASE, GPIO_PIN_6) >> 6;
				
				//mexi pra direita
				if (joyXAxis > 3000)
				{
					if (tela_atual != TELA_SELECAO) // Só altera frequência se estiver dentro de algum filtro
					{
							Mensagem msg;
							if (tela_atual == TELA_FPF && frequencia_atual == 1)
							{
									frequencia2 += 100;
									msg = ATUALIZA_FREQ2;
							}
							else
							{
									frequencia1 += 100;
									msg = ATUALIZA_FREQ1;
							}
							ULONG msg_envio = (ULONG) msg;
							tx_queue_send(&fila0, &msg_envio, TX_WAIT_FOREVER);
					}
				}	
				
				//mexi pra esquerda
				else if (joyXAxis < 1000)
				{
					if (tela_atual != TELA_SELECAO)
					{
							Mensagem msg;
							if (tela_atual == TELA_FPF && frequencia_atual == 1)
							{
									frequencia2 -= 100;
									msg = ATUALIZA_FREQ2;
							}
							else
							{
									frequencia1 -= 100;
									msg = ATUALIZA_FREQ1;
							}
							ULONG msg_envio = (ULONG) msg;
							tx_queue_send(&fila0, &msg_envio, TX_WAIT_FOREVER);
					}
				}
				//mexi pra cima
				if (joyYAxis > 3000)
				{
					//quero ir pro próximo filtro pra cima
					if(tela_atual == TELA_SELECAO)
					{
						if (filtro_selecionado > FILTRO_PASSA_ALTAS) // Só sobe se ainda não estiver no topo (0)
						{
							filtro_selecionado = (TipoFiltro)(filtro_selecionado - 1);
							Mensagem msg = MUDA_TELA1;
							ULONG msg_envio = (ULONG) msg;
							tx_queue_send(&fila0, &msg_envio, TX_NO_WAIT);
						}
					}
					else if(tela_atual == TELA_FPF)
					{
						if(frequencia_atual == 1)
						{
							//mandar pra ele mudar pra frequencia superior
							frequencia_atual = 0;
							Mensagem msg = MUDA_TELA2;
							ULONG msg_envio = (ULONG) msg;
							tx_queue_send(&fila0, &msg_envio, TX_NO_WAIT);
						}
					}
				}
				//mexi pra baixo
				else if (joyYAxis < 1000)
				{
					if(tela_atual == TELA_SELECAO)
					{
						if (filtro_selecionado < (TOTAL_FILTROS - 1)) // Só desce se não estiver no último (2)
						{
								filtro_selecionado = (TipoFiltro)(filtro_selecionado + 1);
								Mensagem msg = MUDA_TELA1;
								ULONG msg_envio = (ULONG) msg;
								tx_queue_send(&fila0, &msg_envio, TX_NO_WAIT); // Avisa a tela para redesenhar
						}
					}
					else if(tela_atual == TELA_FPF)
					{
						if(frequencia_atual == 0)
						{
							//mandar pra ele mudar pra frequencia inferior
							frequencia_atual = 1;
							Mensagem msg = MUDA_TELA2;
							ULONG msg_envio = (ULONG) msg;
							tx_queue_send(&fila0, &msg_envio, TX_NO_WAIT);
						}
					}
				}
				
				if(joyStickButtonFlag == 0 && joyBtn_ant == 1)
				{
					if(tela_atual == TELA_SELECAO)
					{
						switch (filtro_selecionado)
						{
								case FILTRO_PASSA_ALTAS:
										tela_atual = TELA_FPA;
										break;
								case FILTRO_PASSA_FAIXA:
										tela_atual = TELA_FPF;
										break;
								case FILTRO_PASSA_BAIXAS:
										tela_atual = TELA_FPB;
										break;
								case TOTAL_FILTROS:
									break;
						}
							
						// Envia mensagem para a thread do display limpar a tela e desenhar o novo layout
						ULONG msg = MUDAR_DE_TELA;
						tx_queue_send(&fila0, &msg, TX_NO_WAIT);
					}
					
					else
					{
						tela_atual = TELA_SELECAO;
						filtro_selecionado = FILTRO_PASSA_ALTAS;
					 	ULONG msg = MUDAR_DE_TELA;
						tx_queue_send(&fila0, &msg, TX_NO_WAIT);
					}
				}
				joyBtn_ant = joyStickButtonFlag;
				
					
				// delay de 200 ms
				tx_thread_sleep(20); 
		}
}


/* Thread da tela */
void thread_1_entry(ULONG thread_input)
{
		char str[20];
		limpar_tela();
	  desenha_seleciona();
		int32_t yPos1 = ((grContext.psFont->ui8Height + 2) * 5) + (grContext.psFont->ui8Height / 2);
    int32_t yPos2 = ((grContext.psFont->ui8Height + 2) * 7) + (grContext.psFont->ui8Height / 2);
	
		//Fica esperando mudanças para mostrar na tela
		
		while(1)
		{
			ULONG msg_recebida;
			tx_queue_receive(&fila0, &msg_recebida, TX_WAIT_FOREVER);
			
			Mensagem msg = (Mensagem) msg_recebida;
			
			switch(msg)
			{
				case MUDAR_DE_TELA:
				{
						limpar_tela();
						switch(tela_atual)
						{
							case TELA_SELECAO:
								desenha_seleciona();
							  break;
							case TELA_FPB:
								desenha_FPB();
							  break;
							case TELA_FPA:
								desenha_FPA();
							  break;
							case TELA_FPF:
								desenha_FPF();
							  break;
						}
						
						break;
				}
				
				case MUDA_TELA1:
						uint32_t altura = grContext.psFont->ui8Height + 2;
						int32_t offset_centro = grContext.psFont->ui8Height / 2;
						const char* nomes[TOTAL_FILTROS] = {
								"Passa Altas ",
								"Passa Faixa ",
								"Passa Baixas"
						};

						for (int i = 0; i < TOTAL_FILTROS; i++)
						{
								if (i == filtro_selecionado)
								{
										GrContextForegroundSet(&grContext, ClrYellow); // Item selecionado em amarelo
								}
								else
								{
										GrContextForegroundSet(&grContext, ClrWhite);  // Outros itens em branco
								}

								// Desenha cada item uma linha abaixo do outro (a partir da linha 3, por exemplo)
								int32_t yItem = (altura * (4 + i)) + offset_centro;
                GrStringDraw(&grContext, nomes[i], -1, 32, yItem, true);
						}

						// Restaura a cor padrão
						GrContextForegroundSet(&grContext, ClrWhite);
						break;
					
				case MUDA_TELA2:
					if(frequencia_atual == 0)
					{
						GrContextForegroundSet(&grContext, ClrYellow); // Item selecionado em amarelo
						sprintf(str,"<<%5d Hz >>",frequencia1);
						GrStringDrawCentered(&grContext,str, -1, 64, yPos1, true);
						GrContextForegroundSet(&grContext, ClrWhite); // Item selecionado em branco
						sprintf(str,"<<%5d Hz >>",frequencia2);
						GrStringDrawCentered(&grContext,str, -1, 64, yPos2, true);
					}
					else 
					{
						GrContextForegroundSet(&grContext, ClrWhite); // Item selecionado em amarelo
						sprintf(str,"<<%5d Hz >>",frequencia1);
						GrStringDrawCentered(&grContext,str, -1, 64, yPos1, true);
						GrContextForegroundSet(&grContext, ClrYellow); // Item selecionado em branco
						sprintf(str,"<<%5d Hz >>",frequencia2);
						GrStringDrawCentered(&grContext,str, -1, 64, yPos2, true);
						GrContextForegroundSet(&grContext, ClrWhite); // Item selecionado em amarelo
					}
					break;
				
				case ATUALIZA_FREQ1:

					if (frequencia1 <= 200)
					{		
						frequencia1 = 200;
						sprintf(str," [%5d Hz >>",frequencia1);
					}
						
					else if (frequencia1 >= 10000)
					{				
						frequencia1 = 10000;
						sprintf(str,"<<%5d Hz ] ",frequencia1);
					}
					else
					{
						sprintf(str,"<<%5d Hz >>",frequencia1);
					}
					
					GrContextForegroundSet(&grContext, ClrYellow);
					GrStringDrawCentered(&grContext,str, -1, 64, yPos1, true);
					GrContextForegroundSet(&grContext, ClrWhite);
					break;
					
				case ATUALIZA_FREQ2:
					if (frequencia2 <= 200)
					{		
						frequencia2 = 200;
						sprintf(str," [%5d Hz >>",frequencia2);
					}
						
					else if (frequencia2 >= 10000)
					{				
						frequencia2 = 10000;
						sprintf(str,"<<%5d Hz ] ",frequencia2);
					}
					else
					{
						sprintf(str,"<<%5d Hz >>",frequencia2);
					}
					
					GrContextForegroundSet(&grContext, ClrYellow);
					GrStringDrawCentered(&grContext,str, -1, 64, yPos2, true);
					GrContextForegroundSet(&grContext, ClrWhite);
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
						GrStringDraw(&grContext,"Atualizando... ", -1, 0, (grContext.psFont->ui8Height+2)*11, true);
						GrFlush(&grContext); 
						tx_thread_sleep(200);
						GrStringDraw(&grContext,"B2: editar    ", -1, 0, (grContext.psFont->ui8Height+2)*11, true);
					}
					else
					{
						GrStringDraw(&grContext,"B2: confirmar ", -1, 0, (grContext.psFont->ui8Height+2)*11, true);
					}
					break;
				
			}
			GrFlush(&grContext);
		}
}

/* Thread do filtro*/
void thread_2_entry(ULONG thread_input)
{ 
	ULONG msg_recebida;

	//limpa acks remanecentes
	ADCIntClearEx(ADC0_BASE,ADC_INT_DMA_SS3);
	PWMGenIntClear(PWM0_BASE, PWM_GEN_3, PWM_INT_CNT_ZERO);
	//Habilita a interrução do DAC do sinal
	ADCIntEnableEx(ADC0_BASE,ADC_INT_DMA_SS3);

	//Habilita as interrupções para começar a amostrar
	IntEnable(INT_ADC0SS3);
	IntEnable(INT_PWM0_3);

	Timer0_Start();

	ULONG FLAG_STATUS;
	ULONG status;

	while(1)
	{
		status = tx_event_flags_get(&acorda,FLAG_ACORDA,TX_AND_CLEAR,&FLAG_STATUS,TX_WAIT_FOREVER);

		if(status != TX_SUCCESS)
		{
			continue;
		}

		while(tx_queue_receive(&fila1,&msg_recebida,TX_NO_WAIT) == TX_SUCCESS)
		{
			if((Mensagem)msg_recebida == ATUALIZA_CONFIRMA)
			{
				atualizarCoeficientesFIR(filtro_selecionado, frequencia1, frequencia2);
			}
		}
    volatile uint16_t *pBloco = pbuffer_pronto;
    pbuffer_pronto = 0;
	if(habilitarFiltragem) filtrarSinal(pBloco, estado_filtro);
	}

}
