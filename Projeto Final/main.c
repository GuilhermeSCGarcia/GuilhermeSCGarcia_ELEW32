// Original file in Keil\TM4C_DFP\1.1.0\Device\Include\TM4C129
// Modified for purposes of integration to TivaWare
// Changes: main setsup clock/PLL
// By: Douglas Renaux - Oct 2023

// DR changes: file inclusions
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <math.h> //bibloteca necessário para fazer o CMSIS-DSP funcionar
#include "coeficientes_fir.h" // arquivo com os coeficientes do filtro calculado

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
#include "arm_math.h" //CMSIS
#include "driverlib/adc.h"
#include "Crystalfontz128x128_ST7735.h" //tela

/*DEFINES*/

//Filtro
#define TAXA_AMOSTRAGEM_HZ  32000
#define TAMANHO_BLOCO       100
#define NUM_TAPS            51



//ThreadX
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
TX_SEMAPHORE 			sem_adc_pronto;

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


// Filtro FIR
arm_fir_instance_f32 filtroFIR;
float32_t CoeficientesFiltro[NUM_TAPS];
float32_t EstadoFiltro[TAMANHO_BLOCO + NUM_TAPS - 1];
float32_t entrada_do_filtro[TAMANHO_BLOCO];
float32_t saida_do_filtro[TAMANHO_BLOCO];

// Buffers Ping-Pong do PWM
uint16_t saidaPWM_A[TAMANHO_BLOCO];
uint16_t saidaPWM_B[TAMANHO_BLOCO];
volatile uint16_t *pPwmAtivo   = 0;
volatile uint16_t *pPwmProximo = 0;
volatile uint32_t  iteradorPWM = 0;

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

typedef enum {
    TELA_SELECAO,
    TELA_FPB, // Filtro Passa-Baixas
    TELA_FPA, // Filtro Passa-Altas
    TELA_FPF  // Filtro Passa-Faixa
} TelaAtual;

volatile TelaAtual tela_atual = TELA_SELECAO; // Exemplo de tela inicial

typedef enum {
    FILTRO_PASSA_ALTAS = 0,  // Topo da lista (índice 0)
    FILTRO_PASSA_FAIXA = 1,  // Meio da lista (índice 1)
    FILTRO_PASSA_BAIXAS = 2, // Base da lista (índice 2)
    TOTAL_FILTROS            // Truque útil: vale 3 automaticamente
} TipoFiltro;

// Variável que guarda qual filtro está destacado no menu
volatile TipoFiltro filtro_selecionado = FILTRO_PASSA_ALTAS;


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

//Função para inicializar o dispositivo conversor do sinal e do Joystick
void ADCInnit()
{
			SysCtlPeripheralEnable(SYSCTL_PERIPH_GPIOE); //Ativa o GPIO dos joysticks
	
		SysCtlPeripheralEnable(SYSCTL_PERIPH_ADC1);
	
		while(!SysCtlPeripheralReady(SYSCTL_PERIPH_ADC1)); //Espera os hardwares ficarem prontos
		while(!SysCtlPeripheralReady(SYSCTL_PERIPH_GPIOE));
	
	GPIOPinTypeADC(GPIO_PORTE_BASE, GPIO_PIN_4 | GPIO_PIN_3); //Habilita as funções digitais
	
	ADCSequenceConfigure(ADC1_BASE,1,ADC_TRIGGER_PROCESSOR,0); //Ativa o sequenciador numero 1
	
	ADCSequenceStepConfigure(ADC1_BASE,1,0,ADC_CTL_CH9); //Le primeiro  o canal nove, onde está o eixo X
	
	ADCSequenceStepConfigure(ADC1_BASE, 1, 1, ADC_CTL_CH0 | ADC_CTL_IE | ADC_CTL_END); //Le o canal zero, onde está o eixo Y, e levando duas flags: pare de ler(end) e fique pronto após ler o Y(ie)

	ADCSequenceEnable(ADC1_BASE, 1); //ativeo para ele ler
	//ADCIntClear(ADC0_BASE, 1); // Limpa qualquer bandeirinha pendente

	SysCtlPeripheralEnable(SYSCTL_PERIPH_GPIOK); // Ativa o GPIO do gerador
    SysCtlPeripheralEnable(SYSCTL_PERIPH_ADC0); //Ativa o ADC0 para o amostrador do sinal

    while (!SysCtlPeripheralReady(SYSCTL_PERIPH_ADC0)); //Espera os periféricos estabilizarem
    while (!SysCtlPeripheralReady(SYSCTL_PERIPH_GPIOK));

    GPIOPinTypeADC(GPIO_PORTK_BASE, GPIO_PIN_0); //Função digital

    ADCSequenceConfigure(ADC0_BASE, 3, ADC_TRIGGER_TIMER, 0); //Ativa o sequênciador 3, aquele que tem um passo apenas

    ADCSequenceStepConfigure(ADC0_BASE, 3, 0, ADC_CTL_CH16 | ADC_CTL_IE | ADC_CTL_END);
	// Configura o ADC para ler o dado do canal 16(PCK0)
  	// FLAG IE: indica para o DMA quando o dado entrou na fila
  	// FLAG END: indica que acabou a leitura

    ADCSequenceDMAEnable(ADC0_BASE, 3); // habilita as interrupções do sequenciador 3

    ADCSequenceEnable(ADC0_BASE, 3);

}

/*DMA*/
void uDMAInnit() {
  // Habilita o periférico para uso
  SysCtlPeripheralEnable(SYSCTL_PERIPH_UDMA);
  while (!SysCtlPeripheralReady(SYSCTL_PERIPH_UDMA))
    ;

  // Habilita o uDMA para funionar
  uDMAEnable();
  uDMAControlBaseSet(TabelaControleDMA);

  // Limpa atributos antigos do ADC3 e força o modo de burst único
  uDMAChannelAttributeDisable(UDMA_CHANNEL_ADC3, UDMA_ATTR_ALL);
  uDMAChannelAttributeEnable(UDMA_CHANNEL_ADC3, UDMA_ATTR_USEBURST);

  // Configuração dos paramtros de barramento para o buffer A e o buffer B
  // Dados de 16 bits(UDMA_SIZE_16)
  // Origem Fixa no registaador da FIFO (UDMA_SRC_INC_NONE)
  // Destino de incrementa de 2 em 2 bytes na RAM (UDMA_DST_INC_16)
  // Arbitragem de 1 em 1 transferência para nao prender o barramento
  // (UDMA_ARB_1)
  uDMAChannelControlSet(UDMA_CHANNEL_ADC3 | UDMA_PRI_SELECT,
                        UDMA_SIZE_16 | UDMA_SRC_INC_NONE | UDMA_DST_INC_16 |
                            UDMA_ARB_1);
  uDMAChannelControlSet(UDMA_CHANNEL_ADC3 | UDMA_ALT_SELECT,
                        UDMA_SIZE_16 | UDMA_SRC_INC_NONE | UDMA_DST_INC_16 |
                            UDMA_ARB_1);

  // Configuração da transferência para funcionar em modo Ping Pong
  uDMAChannelTransferSet(
      UDMA_CHANNEL_ADC3 | UDMA_PRI_SELECT, UDMA_MODE_PINGPONG,
      (void *)(ADC0_BASE + ADC_O_SSFIFO3), buffer_principal, TAMANHO_BLOCO);
  uDMAChannelTransferSet(
      UDMA_CHANNEL_ADC3 | UDMA_ALT_SELECT, UDMA_MODE_PINGPONG,
      (void *)(ADC0_BASE + ADC_O_SSFIFO3), buffer_alternativo, TAMANHO_BLOCO);

  // Ativa o canal do DMA
  uDMAChannelEnable(UDMA_CHANNEL_ADC3);
}

// Função para habilitar o timer para fazer a sincronização do DMA com o ADC
void timerInit() {

  //
  // Enable the Timer0 peripheral
  //
  SysCtlPeripheralEnable(SYSCTL_PERIPH_TIMER0);
  //
  // Wait for the Timer0 module to be ready.
  //
  while (!SysCtlPeripheralReady(SYSCTL_PERIPH_TIMER0)) {
  }

  // Desabilita o timer para configura-lo corretamente
  TimerDisable(TIMER0_BASE, TIMER_A);

  //
  // Configura o timer A como timer periódico de 32 bits
  //
  //
  TimerConfigure(TIMER0_BASE, TIMER_CFG_PERIODIC);
  //
  // Configura para exatos 32kHz (120MHz/32000)-1
  //
  TimerLoadSet(TIMER0_BASE, TIMER_A, 3749);
  //
  // Configure the counter (TimerB) to count both edges.
  //
  TimerControlTrigger(TIMER0_BASE, TIMER_A, true);
  //
  // Enable the timers.

  //Ativa as interrupções
  TimerIntClear(TIMER0_BASE, TIMER_TIMA_TIMEOUT);
  TimerIntEnable(TIMER0_BASE, TIMER_TIMA_TIMEOUT);
}

//PWM

void PWMInnit() {

  // Habilitando os módulo e a porta K
  SysCtlPeripheralEnable(SYSCTL_PERIPH_PWM0);
  SysCtlPeripheralEnable(SYSCTL_PERIPH_GPIOK);

  while (!SysCtlPeripheralReady(SYSCTL_PERIPH_PWM0))
    ;
  while (!SysCtlPeripheralReady(SYSCTL_PERIPH_GPIOK))
    ;

  // Define um clock de PWM igual ao clock do sistema (120 Mhz)
  PWMClockSet(PWM0_BASE, PWM_SYSCLK_DIV_1);

  // Multiplexa opino PK4 para M0PWM6 (tabela do manual)
  GPIOPinConfigure(GPIO_PK4_M0PWM6);
  GPIOPinTypePWM(GPIO_PORTK_BASE, GPIO_PIN_4);

  // Configura o gerador 3 em contagem regressiva
  //  A regua do PWM é Diferente do ADC, aqui 3,3V é 1000
  // PWM_SYSCLK_DIV_1 configura o divisor do clock para 1 sem divisão, assim ele
  // roda na velocidade máxima do registrador PWM_GEN_MODE_DOWN, inicia a
  // contagem em 1000 e vai regredindo PWM_GEN_MODE_NO_SYNC faz o gerador
  // funcionar de forma independente, sem aguardar o sincronismo global de
  // outros geradores PWM da placa
  PWMGenConfigure(PWM0_BASE, PWM_GEN_3,
                  PWM_GEN_MODE_DOWN | PWM_GEN_MODE_NO_SYNC);
  PWMGenPeriodSet(PWM0_BASE, PWM_GEN_3,
                  1000); // Para SysClock = 120 MHz -> 120 MHz / 1000 = 120 kHz

  // Inicia o duty cycle em 50%
  PWMPulseWidthSet(PWM0_BASE, PWM_OUT_6, 1000 / 2);

  // Habilita a saída física no pin e ligar a função
  PWMOutputState(PWM0_BASE, PWM_OUT_6_BIT, true);
  PWMGenEnable(PWM0_BASE, PWM_GEN_3);
}



/*FUNÇÕES DO FILTRO*/

void Inicializar_FiltroFIR_DSP(void) {
  arm_fir_init_f32(&filtroFIR, NUM_TAPS, (float32_t *)TabelaCoeficientesFIR[1],EstadoFiltro, TAMANHO_BLOCO);
}

void filtrarSinal(volatile uint16_t *bloco_de_entrada)
{
    uint32_t i;
    if (bloco_de_entrada == 0)
    {
        return;
    }

	//Aqui é feito o ping pong do PWM, vemos qual está ocupando (sendo lido)  e escrevemos no buffer livre
    volatile uint16_t *pOcupado = (pPwmAtivo != 0) ? pPwmAtivo : pPwmProximo;
    uint16_t *pDestino = (pOcupado == saidaPWM_A) ? saidaPWM_B : saidaPWM_A;
    for (i = 0; i < TAMANHO_BLOCO; i++)
    {
        entrada_do_filtro[i] = (float32_t)bloco_de_entrada[i] - 2048.0f;
    }
    // Se o filtro estiver ligado (estado_filtro == 1), aplica o FIR; senão, bypass
    if (estado_filtro == 1)
    {
        arm_fir_f32(&filtroFIR, entrada_do_filtro, saida_do_filtro, TAMANHO_BLOCO);
    }
    else
    {
        for (i = 0; i < TAMANHO_BLOCO; i++)
        {
            saida_do_filtro[i] = entrada_do_filtro[i];
        }
    }
    for (i = 0; i < TAMANHO_BLOCO; i++)
    {
        int32_t duty = (int32_t)(((saida_do_filtro[i] + 2048.0f) * 1000.0f) / 4095.0f);
        if (duty < 1)   duty = 1;
        if (duty > 999) duty = 999;
        pDestino[i] = (uint16_t)duty;
    }
    pPwmProximo = pDestino;
}


void atualizarCoeficientesFIR(uint32_t fc_hz)
{
	int32_t idx;
	uint32_t i;
	float32_t val;
	if(fc_hz < 100) fc_hz = 100;
	if(fc_hz > 10000) fc_hz = 10000;
	idx = ((fc_hz / 100) - 1);
	for (i = 0; i < NUM_MEIO_TAPS_FIR; i++)
	{
		val = (float32_t)TabelaCoeficientesFIR[idx][i] / 32767.0f;
		CoeficientesFiltro[i] = val;
		CoeficientesFiltro[NUM_TAPS - 1 - i] = val;
	}
	filtroFIR.pCoeffs = CoeficientesFiltro;
}


/* INTERRUPÇÕES*/

void ADC0SS3_Handler(void)
{
	// Limpa o ACK da Interrupção
    ADCIntClearEx(ADC0_BASE, ADC_INT_DMA_SS3);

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
    tx_semaphore_put(&sem_adc_pronto);
}


//TIMER
void TIMER0A_Handler(void)
{
	// Da clear no ACK da Interrupção
    TimerIntClear(TIMER0_BASE, TIMER_TIMA_TIMEOUT);

 	// Se tiver algo pra chegar atualiza o PWM
    if (pPwmAtivo != 0)
    {
        PWMPulseWidthSet(PWM0_BASE, PWM_OUT_6, pPwmAtivo[iteradorPWM]);
    }

	//Aumento o iterador até o tamanho do bloco, se processou tudo ele vai pro próximo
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
  TimerIntClear(TIMER0_BASE, TIMER_TIMA_TIMEOUT); //Da clear para caso esteja ativo
  TimerIntEnable(TIMER0_BASE, TIMER_TIMA_TIMEOUT); //Habilita a interrupção
  IntEnable(INT_TIMER0A); //habilita a interrupção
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
	
		GrContextForegroundSet(&grContext, ClrWhite);
		GrContextBackgroundSet(&grContext, ClrBlack);
		
		int32_t yPos = ((grContext.psFont->ui8Height + 2) * 5) + (grContext.psFont->ui8Height / 2);


		GrStringDraw(&grContext,"Filtro Passa Baixas", -1, 0, (grContext.psFont->ui8Height+2)*1, true);
		GrStringDraw(&grContext,"---------------------", -1, 0, (grContext.psFont->ui8Height+2)*2, true);
		GrStringDraw(&grContext,"Filtro : OFF", -1, 0, (grContext.psFont->ui8Height+2)*3, true);
		GrStringDraw(&grContext,"Freq. de Corte (fc):", -1, 0, (grContext.psFont->ui8Height+2)*4, true);
		// 1. Muda a cor do texto para amarelo
		GrContextForegroundSet(&grContext, ClrYellow);

		sprintf(str,"<<%5d Hz >>",frequencia1);
		GrStringDrawCentered(&grContext,str, -1, 64, yPos, true);

		// 2. Restaura a cor padrão (ex: branco) para o restante da tela
		GrContextForegroundSet(&grContext, ClrWhite);
		GrStringDraw(&grContext,"(200Hz - 10kHz)", -1, 0, (grContext.psFont->ui8Height+2)*6, true);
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
		
		int32_t yPos = ((grContext.psFont->ui8Height + 2) * 5) + (grContext.psFont->ui8Height / 2);


		GrStringDraw(&grContext,"Filtro Passa Altas", -1, 0, (grContext.psFont->ui8Height+2)*1, true);
		GrStringDraw(&grContext,"---------------------", -1, 0, (grContext.psFont->ui8Height+2)*2, true);
		GrStringDraw(&grContext,"Filtro : OFF", -1, 0, (grContext.psFont->ui8Height+2)*3, true);
		GrStringDraw(&grContext,"Freq. de Corte (fc):", -1, 0, (grContext.psFont->ui8Height+2)*4, true);
		// 1. Muda a cor do texto para amarelo
		GrContextForegroundSet(&grContext, ClrYellow);

		sprintf(str,"<<%5d Hz >>",frequencia1);
		GrStringDrawCentered(&grContext,str, -1, 64, yPos, true);

		// 2. Restaura a cor padrão (ex: branco) para o restante da tela
		GrContextForegroundSet(&grContext, ClrWhite);
		GrStringDraw(&grContext,"(200Hz - 10kHz)", -1, 0, (grContext.psFont->ui8Height+2)*6, true);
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
		
		int32_t yPos1 = ((grContext.psFont->ui8Height + 2) * 5) + (grContext.psFont->ui8Height / 2);
		int32_t yPos2 = ((grContext.psFont->ui8Height + 2) * 7) + (grContext.psFont->ui8Height / 2);


		GrStringDraw(&grContext,"Filtro Passa Faixa", -1, 0, (grContext.psFont->ui8Height+2)*1, true);
		GrStringDraw(&grContext,"---------------------", -1, 0, (grContext.psFont->ui8Height+2)*2, true);
		GrStringDraw(&grContext,"Filtro : OFF", -1, 0, (grContext.psFont->ui8Height+2)*3, true);
		GrStringDraw(&grContext,"FC superior:", -1, 0, (grContext.psFont->ui8Height+2)*4, true);
		// 1. Muda a cor do texto para amarelo
		GrContextForegroundSet(&grContext, ClrYellow);

		sprintf(str,"<<%5d Hz >>",frequencia1);
		GrStringDrawCentered(&grContext,str, -1, 64, yPos1, true);

		// 2. Restaura a cor padrão (ex: branco) para o restante da tela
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
		GrStringDraw(&grContext,"JOY <>: mudar filtro", -1, 0, (grContext.psFont->ui8Height+2)*9, true);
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
		// 3. Define a direção como ENTRADA
		MAP_GPIODirModeSet(GPIO_PORTL_BASE, GPIO_PIN_1 | GPIO_PIN_2, GPIO_DIR_MODE_IN);

		//4. Configura os parâmetros elétricos e liga o Pull-Up interno
		MAP_GPIOPadConfigSet(GPIO_PORTL_BASE, GPIO_PIN_1 | GPIO_PIN_2,
                     GPIO_STRENGTH_2MA, GPIO_PIN_TYPE_STD_WPU);
		
		DisplaySetup();															 
		ADCInnit();
    uDMAInnit();
    timerInit();
    PWMInnit();													
	  JoyStickButtonInnit();
		estado_filtro = 0;
		estado_confirmado = 0;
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

    tx_thread_create(&thread_0, "thread 0", thread_0_entry, 0,  pointer, DEMO_STACK_SIZE, 2, 1, 10, TX_AUTO_START);
	
    tx_byte_allocate(&byte_pool_0, (VOID **) &pointer, DEMO_STACK_SIZE, TX_NO_WAIT);

    tx_thread_create(&thread_1, "thread 1", thread_1_entry, 0,  pointer, DEMO_STACK_SIZE, 2, 1, 10, TX_AUTO_START);
	
    tx_byte_allocate(&byte_pool_0, (VOID **) &pointer, DEMO_STACK_SIZE, TX_NO_WAIT);

    tx_thread_create(&thread_2, "thread 2", thread_2_entry, 0,  pointer, DEMO_STACK_SIZE, 1, 1, 10, TX_AUTO_START);
						
		tx_byte_allocate(&byte_pool_0, (VOID **) &pointer_fila, tamanho_fila_bytes, TX_NO_WAIT);
		
		tx_queue_create(&fila0, "fila 0", TX_1_ULONG, pointer_fila, tamanho_fila_bytes);

		tx_byte_allocate(&byte_pool_0, (VOID **) &pointer_fila, tamanho_fila_bytes, TX_NO_WAIT);
		
		tx_queue_create(&fila1, "fila 1", TX_1_ULONG, pointer_fila, tamanho_fila_bytes);

    tx_semaphore_create(&sem_adc_pronto, "sem adc pronto", 0);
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
					//quero mudar o estado do filtro
					if(tela_atual != TELA_SELECAO)
					{
						estado_filtro = !estado_filtro;
						Mensagem msg = ATUALIZA_FILTRO;
						ULONG msg_envio = (ULONG) msg;
						tx_queue_send(&fila0, &msg_envio, TX_WAIT_FOREVER);
					}

				}
				
				if (botao2 == 0)
				{
					//quero confirmar os parâmetros
					if(tela_atual != TELA_SELECAO)
					{
							estado_confirmado = !estado_confirmado;
							Mensagem msg = ATUALIZA_CONFIRMA;
							ULONG msg_envio = (ULONG) msg;
							//envio pra tela
							tx_queue_send(&fila0, &msg_envio, TX_WAIT_FOREVER);
							//envio pro filtro
							tx_queue_send(&fila1, &msg_envio, TX_WAIT_FOREVER);
					}
				}
				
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
				
				if(joyStickButtonFlag == 0)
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
					 	ULONG msg = MUDAR_DE_TELA;
						tx_queue_send(&fila0, &msg, TX_NO_WAIT);
					}
				}
				
					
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
		int32_t yPos = ((grContext.psFont->ui8Height + 2) * 5) + (grContext.psFont->ui8Height / 2);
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
	ULONG msg_recebida;

	//limpa acks remanecentes
	ADCIntClearEx(ADC0_BASE,ADC_INT_DMA_SS3);
	//Habilita a interrução do DAC do sinal
	ADCIntEnableEx(ADC0_BASE,ADC_INT_DMA_SS3);

	//Habilita as interrupções para começar a amostrar
	IntEnable(INT_ADC0SS3);
	IntEnable(INT_TIMER0A);

	Timer0_Start();


	while(1)
	{
		tx_semaphore_get(&sem_adc_pronto,TX_WAIT_FOREVER);

		while(tx_queue_receive(&fila1,&msg_recebida,TX_NO_WAIT) == TX_SUCCESS)
		{
			if((Mensagem)msg_recebida == ATUALIZA_CONFIRMA)
			{
				atualizarCoeficientesFIR(frequencia1);
			}
		}
    volatile uint16_t *pBloco = pbuffer_pronto;
    pbuffer_pronto = 0;
    filtrarSinal(pBloco);
	}

}
