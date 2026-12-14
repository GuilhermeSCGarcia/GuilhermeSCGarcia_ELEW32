/*__________________________________________________________________________________
|       Disciplina de Sistemas Embarcados
|       Prof. Douglas Renaux
| __________________________________________________________________________________
|
|       Projeto Final - Modulo de Filtragem FIR (CMSIS-DSP)
| __________________________________________________________________________________
*/

/**
 * @file     main.c
 * @author   Guilherme e Laura 
 * @brief    Implementacao dos filtros FIR parametrizaveis (FPB, FPA e FPF)
 *           com janela de Hamming (101 taps) e ping-pong de saida para PWM.
 * @version  V1
 * @date     2026
 ******************************************************************************/

// DR changes: file inclusions
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include "hw_innit.h"
#include "filtros.h"
#include "tx_api.h"
#include "TM4C129.h"				     //also has declaration of SystemCoreClock
#include "driverlib/sysctl.h"		 //SysCtlClockFreqSet
#include "grlib.h"               //tela
#include "driverlib/rom_map.h"   //botão
#include "driverlib/rom.h"
#include "driverlib/gpio.h"      //gpio
#include "driverlib/pin_map.h"
#include "driverlib/udma.h"      //udma
#include "driverlib/timer.h"     //timer
#include "driverlib/pwm.h"       //pwm
#include "driverlib/interrupt.h" //interrupções
#include "inc/hw_memmap.h"       //hardware
#include "inc/hw_types.h"
#include "inc/hw_ints.h"
#include "inc/hw_adc.h"
#include "driverlib/adc.h"
#include "Crystalfontz128x128_ST7735.h" //tela
#include "tx_port.h"

/*DEFINES*/
#define DEMO_STACK_SIZE         2048 //Para as threads suportarem com folga vetor de coenficientes, do DSP, das chamadas das funções da tela 
#define DEMO_BYTE_POOL_SIZE     9120 //3x2048 = 6144 + 2*360 = 720 (filas)
#define NUM_MENSAGENS_FILA        10 // Quantas mensagens cabem na fila
#define FLAG_ACORDA          (1 << 0)

/* Define the ThreadX object control blocks...  */
TX_THREAD               Thread_In_IHM;
TX_THREAD               Thread_Tela;
TX_THREAD								Thread_Filtro;
TX_BYTE_POOL            byte_pool_0;
UCHAR                   memory_area[DEMO_BYTE_POOL_SIZE];
TX_QUEUE 								fila0;
TX_QUEUE 								fila1;
TX_EVENT_FLAGS_GROUP    acorda;

/* Variáveis globais */

//Variaveis da tela
tContext grContext;
int16_t width;
int16_t height;

//Variaveis do joystick
uint32_t buffer_valor_eixos[2];
uint32_t joy_eixoX;
uint32_t joy_eixoY;
uint32_t joy_botao;

CHAR *pointer_fila;
UINT tamanho_fila_bytes = NUM_MENSAGENS_FILA * sizeof(ULONG);

//Variaveis de sincronismo do PWM
volatile uint32_t  iteradorPWM = 0;
volatile uint32_t  iterador_de_sincronismoPWM = 0;

// Buffers Ping-Pong do uDMA
uint16_t buffer_principal[TAMANHO_BLOCO];
uint16_t buffer_alternativo[TAMANHO_BLOCO];
volatile uint16_t *pbuffer_pronto = 0;

// Tabela de Controle dos Canais do uDMA (alinhamento obrigatório de 1024 bytes)
uint8_t TabelaControleDMA[1024] __attribute__((aligned(1024)));

/* Define thread prototypes.  */
void    Thread_In_IHM_entry(ULONG thread_input);
void    Thread_Tela_entry(ULONG thread_input);
void    Thread_Filtro_entry(ULONG thread_input);

// ENUMS

// enum das mudanças que podem ser feitas pelo usuário
typedef enum 
{
	ATUALIZA_FREQ1,
	ATUALIZA_FREQ2,
	ATUALIZA_ESTADO_FILTRO,
	ATUALIZA_CONFIRMA,
	ATUALIZA_TELA_SELECIONADO_FILTROS,
	ATUALIZA_TELA_SELECIONADO_FPF,
	ATUALIZA_TELA_COMPLETA
} Mensagem;

// enum das telas possíveis
typedef enum {
    TELA_SELECAO,
    TELA_FPB,     
    TELA_FPA,     
    TELA_FPF      
} TelaAtual;

// Struct do que é enviado na fila
typedef struct {
    int32_t msg;  
		int32_t tela_atual;
    int32_t tipo_filtro;
    int32_t freq1;
    int32_t freq2;
    int32_t estado_filtro;          //ligado ou desligado
    int32_t confirmacao;            //se confirmou ou não
	  int32_t filtragem_habilitada;   //pra filtrar só quando pedir
    int32_t freq_atual;             //se é a superior ou inferior pro FPF
} DadosMudanca;


/* FUNÇÕES */

/**
 * Initialize the LCD.
 *
 * @returns void    
 * @brief - init display and graphics lib
 */

/* INTERRUPÇÕES*/
void ADC0SS3_Handler(void)
{
	// Limpa o ACK da Interrupção
  ADCIntClearEx(ADC0_BASE, ADC_INT_DMA_SS3);

	// Se a estrutura do buffer principal foi a que concluiu a transferência
  if (uDMAChannelModeGet(UDMA_CHANNEL_ADC3 | UDMA_PRI_SELECT) == UDMA_MODE_STOP)
  {
		// Buffer principal pronto para ser processado
    pbuffer_pronto = buffer_principal;
		// Rearma a estrutura primária para a próxima rodada
    uDMAChannelTransferSet(UDMA_CHANNEL_ADC3 | UDMA_PRI_SELECT, UDMA_MODE_PINGPONG,
                               (void *)(ADC0_BASE + ADC_O_SSFIFO3), buffer_principal, TAMANHO_BLOCO);
  }
	
 	// Se foi o buffer alternativo que concluiu
  if (uDMAChannelModeGet(UDMA_CHANNEL_ADC3 | UDMA_ALT_SELECT) == UDMA_MODE_STOP)
  {
		// Buffer alternativo pronto para ser processado
    pbuffer_pronto = buffer_alternativo;
		// Rearma a estrutura alternativa para a próxima rodada
    uDMAChannelTransferSet(UDMA_CHANNEL_ADC3 | UDMA_ALT_SELECT, UDMA_MODE_PINGPONG,
                               (void *)(ADC0_BASE + ADC_O_SSFIFO3), buffer_alternativo, TAMANHO_BLOCO);
  }
	
	// Avisa a thread do filtro que tem um bloco novo para ser lido
  tx_event_flags_set(&acorda,FLAG_ACORDA,TX_OR);
}

void PWM0_3_Handler()
{
	// Da clear no ACK da Interrupção
   PWMGenIntClear(PWM0_BASE,  PWM_GEN_3, PWM_INT_CNT_ZERO);

	// Divisor de clock. Interrupção 5 vezes mais rápido que a taxa de amostragem
	iterador_de_sincronismoPWM++;
	if(iterador_de_sincronismoPWM < 5)
	{
		return;
	}
	iterador_de_sincronismoPWM = 0;


	// Se houver bloco ativo já filtrado, atualiza o PWM
  if (pPwmAtivo != 0)
  {
      PWMPulseWidthSet(PWM0_BASE, PWM_OUT_6, pPwmAtivo[iteradorPWM]);
      PWMSyncUpdate(PWM0_BASE, PWM_GEN_3_BIT);
  }
	iteradorPWM++;
	
	// Quando já usou todas as amostras do bloco
  if (iteradorPWM >= TAMANHO_BLOCO)
  {
		  // Se já tem um novo bloco pronto, passa pra ele
      if (pPwmProximo != 0)
      {
          iteradorPWM = 0;
          pPwmAtivo = pPwmProximo;
          pPwmProximo = 0;
      }
      else
      {
          iteradorPWM = TAMANHO_BLOCO - 1;
      }
  }
}

void Timer0_Start() 
{
  iterador_de_sincronismoPWM = 0;
  iteradorPWM = 0;
  TimerEnable(TIMER0_BASE, TIMER_A); // Habilita o timer 0A para disparar as conversões do ADC
}

/* Funções da tela */

void limpar_tela(void)
{
    tRectangle rect = {0, 0, 127, 127}; 
    GrContextForegroundSet(&grContext, ClrBlack);
    GrRectFill(&grContext, &rect);
    GrContextForegroundSet(&grContext, ClrWhite);
}

void desenha_FPB(int32_t freq1)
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
		
		sprintf(str,"<<%5d Hz >>",freq1);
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

void desenha_FPA(int32_t freq1)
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

		sprintf(str,"<<%5d Hz >>",freq1);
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

void desenha_FPF(int32_t freq1, int32_t freq2)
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

		sprintf(str,"<<%5d Hz >>",freq1);
		GrStringDrawCentered(&grContext,str, -1, 64, yPos1, true);

		// Volta pro branco
	 GrContextForegroundSet(&grContext, ClrWhite);
		GrStringDraw(&grContext,"FC inferior:", -1, 0, (grContext.psFont->ui8Height+2)*6, true);
		sprintf(str,"<<%5d Hz >>",freq2);
		GrStringDrawCentered(&grContext,str, -1, 64, yPos2, true);
		GrStringDraw(&grContext,"B1: on/off", -1, 0, (grContext.psFont->ui8Height+2)*8, true);
		GrStringDraw(&grContext,"JOY <>: mudar fc", -1, 0, (grContext.psFont->ui8Height+2)*9, true);
		GrStringDraw(&grContext,"JOY ^v: sup <-> inf", -1, 0, (grContext.psFont->ui8Height+2)*10, true);
		GrStringDraw(&grContext,"BJOY: trocar filtro", -1, 0, (grContext.psFont->ui8Height+2)*11, true);
		GrStringDraw(&grContext,"B2: confirmar", -1, 0, (grContext.psFont->ui8Height+2)*12, true);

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
					
		// Configura os botões
		MAP_SysCtlPeripheralEnable(SYSCTL_PERIPH_GPIOL);
		while(!SysCtlPeripheralReady(SYSCTL_PERIPH_GPIOL));
		// Define a direção como ENTRADA
		MAP_GPIODirModeSet(GPIO_PORTL_BASE, GPIO_PIN_1 | GPIO_PIN_2, GPIO_DIR_MODE_IN);
		// Configura os parâmetros elétricos e liga o Pull-Up interno
		MAP_GPIOPadConfigSet(GPIO_PORTL_BASE, GPIO_PIN_1 | GPIO_PIN_2, GPIO_STRENGTH_2MA, GPIO_PIN_TYPE_STD_WPU);
		
		// Inicializações
		DisplaySetup(&grContext, &width, &height);														 
		ADCInnit();
    	uDMAInnit(TabelaControleDMA, buffer_principal, buffer_alternativo, TAMANHO_BLOCO);
    	timerInit();
    	PWMInnit();													
	  	JoyStickButtonInnit();
		Inicializar_FiltroFIR_DSP();
				
		// Prioridades da interrupções
		IntPrioritySet(INT_PWM0_3, 3 << 5);  //ajustando para 3
		IntPrioritySet(INT_ADC0SS3, 4 << 5); // ajustando para 4
	
    /* Enter the ThreadX kernel.  */
    tx_kernel_enter();
}


/* Define what the initial system looks like.  */
void    tx_application_define(void *first_unused_memory)
{
		CHAR *pointer = TX_NULL;

    tx_byte_pool_create(&byte_pool_0, "byte pool 0", memory_area, DEMO_BYTE_POOL_SIZE);

    tx_byte_allocate(&byte_pool_0, (VOID **) &pointer, DEMO_STACK_SIZE, TX_NO_WAIT);

    tx_thread_create(&Thread_In_IHM, "thread 0", Thread_In_IHM_entry, 0,  pointer, DEMO_STACK_SIZE, 2, 2, 10, TX_AUTO_START);
	
    tx_byte_allocate(&byte_pool_0, (VOID **) &pointer, DEMO_STACK_SIZE, TX_NO_WAIT);

    tx_thread_create(&Thread_Tela, "thread 1", Thread_Tela_entry, 0,  pointer, DEMO_STACK_SIZE, 3, 3, 10, TX_AUTO_START);
	
    tx_byte_allocate(&byte_pool_0, (VOID **) &pointer, DEMO_STACK_SIZE, TX_NO_WAIT);

    tx_thread_create(&Thread_Filtro, "thread 2", Thread_Filtro_entry, 0,  pointer, DEMO_STACK_SIZE, 1, 1, 10, TX_AUTO_START);
	
		UINT tamanho_msg_ulong = sizeof(DadosMudanca) / sizeof(ULONG);
		ULONG tamanho_fila_bytes = NUM_MENSAGENS_FILA * sizeof(DadosMudanca);
						
		tx_byte_allocate(&byte_pool_0, (VOID **) &pointer_fila, tamanho_fila_bytes, TX_NO_WAIT);
		
		tx_queue_create(&fila0, "fila 0", tamanho_msg_ulong, pointer_fila, tamanho_fila_bytes);

		tx_byte_allocate(&byte_pool_0, (VOID **) &pointer_fila, tamanho_fila_bytes, TX_NO_WAIT);
		
		tx_queue_create(&fila1, "fila 1", tamanho_msg_ulong, pointer_fila, tamanho_fila_bytes);

    tx_event_flags_create(&acorda, "acorda");
}

/* Thread das entradas da IHM  */
void    Thread_In_IHM_entry(ULONG thread_input)
{
			uint32_t frequencia1, frequencia2, estado_filtro, estado_confirmado, botao1, botao2, filtragem_habilitada, botao1_ant, botao2_ant, joy_bot_ant;
			uint32_t frequencia_atual_FPF;       // 0 é frequencia superior e 1 é frequencia inferior
	
			TipoFiltro filtro_selecionado = FILTRO_PASSA_ALTAS;
			TelaAtual tela_atual = TELA_SELECAO; // tela inicial
			
			frequencia1 = 200;
			frequencia2 = 200;
			estado_filtro = 0;
			estado_confirmado = 0;
			filtragem_habilitada = 0;
			frequencia_atual_FPF = 0;
			botao1_ant = 1;
			botao2_ant = 1;
			joy_bot_ant = 1;

    while(1)
		{
			
				botao1 = (MAP_GPIOPinRead(GPIO_PORTL_BASE, GPIO_PIN_1)== 0) ? 0 : 1;;
				botao2 = (MAP_GPIOPinRead(GPIO_PORTL_BASE, GPIO_PIN_2)== 0) ? 0 : 1;;
				DadosMudanca pacote;
			
				// checa se pressionou o botão 1
				if (botao1 == 0 && botao1_ant == 1)
				{
					// quero ligar ou desligar o filtro
					if(tela_atual != TELA_SELECAO)
					{
						estado_filtro = !estado_filtro;
						
						pacote.msg = ATUALIZA_ESTADO_FILTRO;
						pacote.estado_filtro = estado_filtro;
						tx_queue_send(&fila0, &pacote, TX_WAIT_FOREVER);
					}
				}
				botao1_ant = botao1;
				
				// checa se pressionou o botão 2
				if (botao2 == 0 && botao2_ant == 1)
				{
					// quero confirmar os parâmetros
					if(tela_atual != TELA_SELECAO)
					{
							filtragem_habilitada = !filtragem_habilitada;
							estado_confirmado = !estado_confirmado;
						
							pacote.msg = ATUALIZA_CONFIRMA;
							pacote.estado_filtro = estado_filtro; 
							pacote.tipo_filtro = filtro_selecionado;			
							pacote.filtragem_habilitada = filtragem_habilitada;
						  	pacote.confirmacao = estado_confirmado;
						  	pacote.freq1 = frequencia1;
							pacote.freq2 = frequencia2;
						
							// envio pra tela
							tx_queue_send(&fila0, &pacote, TX_WAIT_FOREVER);
							// envio pro filtro
							tx_queue_send(&fila1, &pacote, TX_WAIT_FOREVER);
					}
				}
				botao2_ant = botao2;
				
				// checa o estado do joystick e do botão
				ADCProcessorTrigger(ADC1_BASE,1);
				while(!ADCIntStatus(ADC1_BASE,1,false));
				ADCIntClear(ADC1_BASE, 1);					 
				ADCSequenceDataGet(ADC1_BASE, 1, buffer_valor_eixos);
				joy_eixoX = buffer_valor_eixos[0]; 
				joy_eixoY = buffer_valor_eixos[1];				
				joy_botao = MAP_GPIOPinRead(GPIO_PORTC_BASE, GPIO_PIN_6) >> 6;
				
				// mexeu para a direita
				if (joy_eixoX > 3000)
				{
					if (tela_atual != TELA_SELECAO) // só altera frequência se estiver dentro de algum filtro
					{
							if (tela_atual == TELA_FPF && frequencia_atual_FPF == 1) // frequencia inferior selecionada pro FPF
							{
									frequencia2 += 100;
									if (frequencia2 > 10000) frequencia2 = 10000;
									pacote.msg = ATUALIZA_FREQ2;
							}
							else // frequencia superior selecionada pra qualquer filtro
							{
									frequencia1 += 100;
									if (frequencia1 > 10000) frequencia1 = 10000;
									pacote.msg = ATUALIZA_FREQ1;
							}

							pacote.freq1 = frequencia1;
							pacote.freq2 = frequencia2;
							tx_queue_send(&fila0, &pacote, TX_WAIT_FOREVER);
					}
				}	
				
				// mexeu pra a esquerda
				else if (joy_eixoX < 1000)
				{
					if (tela_atual != TELA_SELECAO)
					{
							if (tela_atual == TELA_FPF && frequencia_atual_FPF == 1) // frequencia inferior selecionada pro FPF
							{
									frequencia2 -= 100;
									if (frequencia2 < 200) frequencia2 = 200;
									pacote.msg = ATUALIZA_FREQ2;
							}
							else // frequencia superior selecionada pra qualquer filtro
							{
									frequencia1 -= 100;
								  if (frequencia1 < 200) frequencia1 = 200;
									pacote.msg = ATUALIZA_FREQ1;
							}
							pacote.freq1 = frequencia1;
							pacote.freq2 = frequencia2;
							tx_queue_send(&fila0, &pacote, TX_WAIT_FOREVER);
					}
				}
				
				// mexeu pra cima
				if (joy_eixoY > 3000)
				{
					// quero ir pro filtro de cima na tela de seleção
					if(tela_atual == TELA_SELECAO)
					{
						if (filtro_selecionado > FILTRO_PASSA_ALTAS) // só sobe se ainda não estiver no topo (0)
						{
							filtro_selecionado = (TipoFiltro)(filtro_selecionado - 1);
							
							pacote.msg = ATUALIZA_TELA_SELECIONADO_FILTROS;
							pacote.tipo_filtro = filtro_selecionado;
							tx_queue_send(&fila0, &pacote, TX_NO_WAIT);
						}
					}
					// quero ir pra frequencia de cima no FPF
					else if(tela_atual == TELA_FPF)
					{
						// estava na frequencia inferior
						if(frequencia_atual_FPF == 1)
						{
							// mandar pra ele mudar pra frequencia superior
							frequencia_atual_FPF = 0;
							
							pacote.msg = ATUALIZA_TELA_SELECIONADO_FPF;
							pacote.freq_atual = frequencia_atual_FPF;
							pacote.freq1 = frequencia1;  
              				pacote.freq2 = frequencia2; 
							tx_queue_send(&fila0, &pacote, TX_NO_WAIT);
						}
					}
				}
				
				// mexeu pra baixo
				else if (joy_eixoY < 1000)
				{
					// quero ir pro filtro de baixo na tela de seleção
					if(tela_atual == TELA_SELECAO)
					{
						if (filtro_selecionado < (TOTAL_FILTROS - 1)) // só desce se não estiver no último (2)
						{
								filtro_selecionado = (TipoFiltro)(filtro_selecionado + 1);
							
								pacote.msg = ATUALIZA_TELA_SELECIONADO_FILTROS;
							  	pacote.tipo_filtro = filtro_selecionado;
								tx_queue_send(&fila0, &pacote, TX_NO_WAIT); 
						}
					}
					// quero ir pra frequencia de baixo no FPF
					else if(tela_atual == TELA_FPF)
					{
						// estava na frequência superior
						if(frequencia_atual_FPF == 0)
						{
							// mandar pra ele mudar pra frequencia inferior
							frequencia_atual_FPF = 1;
							
							pacote.msg = ATUALIZA_TELA_SELECIONADO_FPF;
							pacote.freq_atual = frequencia_atual_FPF;
							pacote.freq1 = frequencia1;  
              				pacote.freq2 = frequencia2; 
							tx_queue_send(&fila0, &pacote, TX_NO_WAIT);
						}
					}
				}
				
				// pressionou o botão do joystick
				if(joy_botao == 0 && joy_bot_ant == 1)
				{
					//zero os valores porque estou mudando de filtro
					estado_filtro = 0;
					estado_confirmado = 0;
					filtragem_habilitada = 0;
					frequencia_atual_FPF = 0;
					
					// escolhi um dos filtros
					if(tela_atual == TELA_SELECAO)
					{
						switch (filtro_selecionado)
						{
								case FILTRO_PASSA_ALTAS: tela_atual = TELA_FPA; break;
								case FILTRO_PASSA_FAIXA: tela_atual = TELA_FPF; break;
								case FILTRO_PASSA_BAIXAS: tela_atual = TELA_FPB; break;
								default: break;
						}
							
						// Envia mensagem para a thread do display limpar a tela e desenhar o novo filtro
						pacote.msg = ATUALIZA_TELA_COMPLETA;
						pacote.freq1 = frequencia1;
						pacote.freq2 = frequencia2;
						pacote.estado_filtro = estado_filtro;
						pacote.confirmacao = estado_confirmado;
						pacote.tela_atual = tela_atual;
						pacote.filtragem_habilitada = filtragem_habilitada;
						tx_queue_send(&fila0, &pacote, TX_NO_WAIT);
					}
					// quero ir pra tela de selecao
					else
					{
						tela_atual = TELA_SELECAO;
						filtro_selecionado = FILTRO_PASSA_ALTAS;
				
						pacote.msg = ATUALIZA_TELA_COMPLETA;
						pacote.tela_atual = tela_atual;
						pacote.freq1 = frequencia1;
						pacote.freq2 = frequencia2;
						pacote.estado_filtro = estado_filtro;
						pacote.confirmacao = estado_confirmado;
						pacote.filtragem_habilitada = filtragem_habilitada;
						tx_queue_send(&fila0, &pacote, TX_NO_WAIT);
						tx_queue_send(&fila1, &pacote, TX_NO_WAIT);
					}
				}
				joy_bot_ant = joy_botao;
								
				// delay de 200 ms
				tx_thread_sleep(20); 
		}
}


/* Thread da Tela */
void Thread_Tela_entry(ULONG thread_input)
{
		char str[20];
	
		limpar_tela();
	  	desenha_seleciona(); 
	
	  	// posições pra desenhar centralizado
		int32_t yPos1 = ((grContext.psFont->ui8Height + 2) * 5) + (grContext.psFont->ui8Height / 2);
    	int32_t yPos2 = ((grContext.psFont->ui8Height + 2) * 7) + (grContext.psFont->ui8Height / 2);
	
		//Fica esperando mudanças para mostrar na tela
		
		while(1)
		{
			DadosMudanca msg_recebida;
			tx_queue_receive(&fila0, &msg_recebida, TX_WAIT_FOREVER);
			
			uint32_t frequencia1, frequencia2, estado_filtro, estado_confirmado, filtro_selecionado, frequencia_atual_FPF;
			TelaAtual tela_atual = msg_recebida.tela_atual;
			frequencia1 = msg_recebida.freq1;
			frequencia2 = msg_recebida.freq2;
			frequencia_atual_FPF = msg_recebida.freq_atual;
			estado_filtro = msg_recebida.estado_filtro;
			estado_confirmado = msg_recebida.confirmacao;
			filtro_selecionado = msg_recebida.tipo_filtro;
			
			switch(msg_recebida.msg)
			{
				case ATUALIZA_TELA_COMPLETA:
						limpar_tela();
						switch(tela_atual)
						{
							case TELA_SELECAO: desenha_seleciona(); break;
							case TELA_FPB: desenha_FPB(frequencia1); break;
							case TELA_FPA: desenha_FPA(frequencia1); break;
							case TELA_FPF: desenha_FPF(frequencia1, frequencia2); break;
						}	
						break;
				
				case ATUALIZA_TELA_SELECIONADO_FILTROS:
				{
						int32_t altura = grContext.psFont->ui8Height + 2;
						int32_t offset_centro = grContext.psFont->ui8Height / 2;
					
						const char* nomes[TOTAL_FILTROS] = 
						{
								"Passa Altas ",
								"Passa Faixa ",
								"Passa Baixas"
						};

						for (uint32_t i = 0; i < TOTAL_FILTROS; i++)
						{
								if (i == filtro_selecionado)
								{
										GrContextForegroundSet(&grContext, ClrYellow); // printo de amarelo só o selecionado
								}
								else
								{
										GrContextForegroundSet(&grContext, ClrWhite);  // os outros de branco
								}

								// printo cada um a partir da linha 4
								int32_t yItem = (altura * (4 + i)) + offset_centro;
               			GrStringDraw(&grContext, nomes[i], -1, 32, yItem, true);
						}

						// volta pro branco
						GrContextForegroundSet(&grContext, ClrWhite);
						break;
				}
				
				case ATUALIZA_TELA_SELECIONADO_FPF:
				
					if(frequencia_atual_FPF == 0) // frequencia superior
					{
						GrContextForegroundSet(&grContext, ClrYellow); // Frequencia 1 em amarelo
						sprintf(str,"<<%5d Hz >>",frequencia1);
						GrStringDrawCentered(&grContext,str, -1, 64, yPos1, true);
						GrContextForegroundSet(&grContext, ClrWhite);  //  Frequencia 2 em branco
						sprintf(str,"<<%5d Hz >>",frequencia2);
						GrStringDrawCentered(&grContext,str, -1, 64, yPos2, true);
					}
					else                          // frequencia inferior
					{
						GrContextForegroundSet(&grContext, ClrWhite);  // Frequencia 1 em branco
						sprintf(str,"<<%5d Hz >>",frequencia1);
						GrStringDrawCentered(&grContext,str, -1, 64, yPos1, true);
						GrContextForegroundSet(&grContext, ClrYellow); // Frequencia 2 em amarelo
						sprintf(str,"<<%5d Hz >>",frequencia2);
						GrStringDrawCentered(&grContext,str, -1, 64, yPos2, true);
						GrContextForegroundSet(&grContext, ClrWhite);  //  Volta pro branco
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
				
				case ATUALIZA_ESTADO_FILTRO:
					
					if (estado_filtro == 0) // filtro desligado
					{
						GrStringDraw(&grContext,"Filtro : OFF", -1, 0, (grContext.psFont->ui8Height+2)*3, true);
					}
					else                    // filtro ligado
					{
						GrStringDraw(&grContext,"Filtro : ON ", -1, 0, (grContext.psFont->ui8Height+2)*3, true);

					}

				break;
				
				case ATUALIZA_CONFIRMA:
				{
					int32_t posicao = (tela_atual == TELA_FPF) ? 12 : 11;
					if (estado_confirmado == 1) // confirmados os parâmetros
					{
						GrStringDraw(&grContext,"Atualizando... ", -1, 0, (grContext.psFont->ui8Height+2)*posicao, true);
						GrFlush(&grContext); 
						tx_thread_sleep(200);
						GrStringDraw(&grContext,"B2: editar    ", -1, 0, (grContext.psFont->ui8Height+2)*posicao, true);
					}
					else                        // quer editar
					{
						GrStringDraw(&grContext,"B2: confirmar ", -1, 0, (grContext.psFont->ui8Height+2)*posicao, true);
					}
					break;
				}
					
			}
			// refresh da tela
			GrFlush(&grContext);
		}
}

/* Thread do filtro*/
void Thread_Filtro_entry(ULONG thread_input)
{ 
		DadosMudanca msg_recebida;

		//limpa acks remanecentes
		ADCIntClearEx(ADC0_BASE,ADC_INT_DMA_SS3);
		PWMGenIntClear(PWM0_BASE, PWM_GEN_3, PWM_INT_CNT_ZERO);
		//Habilita a interrução do ADC do sinal
		ADCIntEnableEx(ADC0_BASE,ADC_INT_DMA_SS3);

		//Habilita as interrupções para começar a amostrar
		IntEnable(INT_ADC0SS3);
		IntEnable(INT_PWM0_3);

		PWMGenEnable(PWM0_BASE, PWM_GEN_3);
		PWMSyncUpdate(PWM0_BASE, PWM_GEN_3_BIT);
		Timer0_Start();

		ULONG FLAG_STATUS;
		ULONG status;
		
		uint32_t frequencia1 = 200, frequencia2 = 200, filtro_selecionado = 0, estado_filtro = 0, filtragem_habilitada = 0;

		while(1)
		{
			status = tx_event_flags_get(&acorda, FLAG_ACORDA, TX_AND_CLEAR,& FLAG_STATUS, TX_WAIT_FOREVER);

			if(status != TX_SUCCESS)
			{
				continue;
			}

			while(tx_queue_receive(&fila1, &msg_recebida, TX_NO_WAIT) == TX_SUCCESS)
			{
				frequencia1 = msg_recebida.freq1;
				frequencia2 = msg_recebida.freq2;
				filtro_selecionado = msg_recebida.tipo_filtro;
				estado_filtro = msg_recebida.estado_filtro;
				filtragem_habilitada = msg_recebida.filtragem_habilitada;
				atualizarCoeficientesFIR(filtro_selecionado, frequencia1, frequencia2);
			}
			
			//copio o endereço do bloco a ser processado pelo filtro definido pela ISR do ADC(uDMA)
			volatile uint16_t *pBloco = pbuffer_pronto;

			//Indicação que  bloco foi consumido
			pbuffer_pronto = 0;
			
			if(filtragem_habilitada == 1) 
			{
				filtrarSinal(pBloco, estado_filtro);
			}
		}

}
