/*__________________________________________________________________________________
|       Disciplina de Sistemas Embarcados - 2023-1
|       Prof. Douglas Renaux
| __________________________________________________________________________________
|
|       Lab 1
| __________________________________________________________________________________
*/

/**
 * @file     insert filename here
 * @author   insert authors names here
 * @brief    Solution to Lab1 of ELF74/CSW41 - UTFPR. \n 
 *           Tools instalation and validation procedure.\n 
 *           Show messages on terminal using std::cout. \n 
 *           Show current value of some predefined macros (preprocessor symbols).\n 
 *           Read float value from terminal using std::cin.
 * @version  
 * @date     
 ******************************************************************************/

/*------------------------------------------------------------------------------
 *
 *      If used Doxygen to report lab results
 *
 *------------------------------------------------------------------------------*/
/** @mainpage Results from Lab1
 *
 * @section Ouput Values
 *
 * The values of ...
 *
 * @section Terminal
 *
 * @subsection Output
 *
 * etc...
 */

/*------------------------------------------------------------------------------
 *
 *      File includes
 *
 *------------------------------------------------------------------------------*/
#include <stdbool.h>            // necessário para o "true" no Timer e no PWM
#include <stdint.h>             // tipos uint8_t, uint16_t, uint32_t
#include "driverlib/rom.h"      // necessário para ROM_... no JoyStickButtonInnit
#include "driverlib/rom_map.h"  // necessário para MAP_... no JoyStickButtonInnit

#include "driverlib/sysctl.h"
#include "driverlib/gpio.h"
#include "driverlib/pin_map.h"
#include "driverlib/udma.h"
#include "driverlib/timer.h"
#include "driverlib/pwm.h"
#include "driverlib/adc.h"
#include "inc/hw_memmap.h"
#include "inc/hw_adc.h"
#include "hw_innit.h"
#include "grlib.h"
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

/*------------------------------------------------------------------------------
 *
 *      File scope vars
 *
 *------------------------------------------------------------------------------*/

/*------------------------------------------------------------------------------
 *
 *      Functions
 *
 *------------------------------------------------------------------------------*/

void ADCInnit()
{
    SysCtlPeripheralEnable(SYSCTL_PERIPH_GPIOE); // Ativa o GPIO dos joysticks
    SysCtlPeripheralEnable(SYSCTL_PERIPH_ADC1);
    SysCtlPeripheralEnable(SYSCTL_PERIPH_ADC0);  // Ativa o ADC0 para o amostrador do sinal
    while (!SysCtlPeripheralReady(SYSCTL_PERIPH_ADC0)); // Espera os periféricos estabilizarem

    while (!SysCtlPeripheralReady(SYSCTL_PERIPH_ADC1)); // Espera os hardwares ficarem prontos
    while (!SysCtlPeripheralReady(SYSCTL_PERIPH_GPIOE));

    ADCClockConfigSet(ADC0_BASE, ADC_CLOCK_SRC_PLL | ADC_CLOCK_RATE_FULL, 15); //Configura o clock interno para 16MHz(superápido)
    //Flag que seleciona o ADC0 como base
    //Flag para ele usar o clock interno e oscilar rapidamnete
    //Flag para funcionar na velocidade máxima de taxa de conversão de 240MHz divido por quinze para dar 16Mhz

    GPIOPinTypeADC(GPIO_PORTE_BASE, GPIO_PIN_4 | GPIO_PIN_3); // Habilita as funções analógicas

    ADCSequenceConfigure(ADC1_BASE, 1, ADC_TRIGGER_PROCESSOR, 0); // Ativa o sequenciador número 1

    ADCSequenceStepConfigure(ADC1_BASE, 1, 0, ADC_CTL_CH9); // Lê primeiro o canal nove, onde está o eixo X

    ADCSequenceStepConfigure(ADC1_BASE, 1, 1, ADC_CTL_CH0 | ADC_CTL_IE | ADC_CTL_END); // Lê o canal zero, onde está o eixo Y, levando duas flags: pare de ler (end) e fique pronto após ler o Y (ie)

    ADCSequenceEnable(ADC1_BASE, 1); // Ativa-o para ler
    // ADCIntClear(ADC0_BASE, 1); // Limpa qualquer bandeirinha pendente

    SysCtlPeripheralEnable(SYSCTL_PERIPH_GPIOK); // Ativa o GPIO do gerador
    while (!SysCtlPeripheralReady(SYSCTL_PERIPH_GPIOK));

    GPIOPinTypeADC(GPIO_PORTK_BASE, GPIO_PIN_0); // Função analógica

    ADCSequenceConfigure(ADC0_BASE, 3, ADC_TRIGGER_TIMER, 0); // Ativa o sequenciador 3, aquele que tem um passo apenas

    ADCSequenceStepConfigure(ADC0_BASE, 3, 0, ADC_CTL_CH16 | ADC_CTL_IE | ADC_CTL_END);
    // Configura o ADC para ler o dado do canal 16 (PK0)
    // FLAG IE: indica para o DMA quando o dado entrou na fila
    // FLAG END: indica que acabou a leitura

    ADCSequenceDMAEnable(ADC0_BASE, 3); // Habilita os pedidos de interrupção para o uDMA.

    ADCSequenceEnable(ADC0_BASE, 3); // Ativa o sequênciador
}

/*DMA*/
void uDMAInnit(uint8_t *tabelaDMA, uint16_t *bufPrincipal, uint16_t *bufAlternativo, uint32_t tamanhoBloco)
{
    // Habilita o periférico para uso
    SysCtlPeripheralEnable(SYSCTL_PERIPH_UDMA);
    while (!SysCtlPeripheralReady(SYSCTL_PERIPH_UDMA))
        ;

    // Habilita o uDMA para funcionar
    uDMAEnable();
    uDMAControlBaseSet(tabelaDMA);

    // Limpa atributos antigos do ADC3 e força o modo de burst único (1 amostra para cada amostragem do ADC)
    uDMAChannelAttributeDisable(UDMA_CHANNEL_ADC3, UDMA_ATTR_ALL);
    uDMAChannelAttributeEnable(UDMA_CHANNEL_ADC3, UDMA_ATTR_USEBURST);

    // Configuração dos parâmetros de barramento para o buffer A e o buffer B
    // Dados de 16 bits (UDMA_SIZE_16)
    // Origem fixa no registrador da FIFO do ADC (UDMA_SRC_INC_NONE) toda amostra sai do mesmo endereço (sequenciador do adc)
    // Destino incrementa de 2 em 2 bytes na RAM (UDMA_DST_INC_16) cada amostra é armazenado de 16 em 16 bits no buffer
    // Arbitragem de 1 em 1 transferência para não prender o barramento (sequenciador gera só um valor que é transferido de uma em uma vez)
    // (UDMA_ARB_1)
    uDMAChannelControlSet(UDMA_CHANNEL_ADC3 | UDMA_PRI_SELECT,
                          UDMA_SIZE_16 | UDMA_SRC_INC_NONE | UDMA_DST_INC_16 |
                              UDMA_ARB_1);
    uDMAChannelControlSet(UDMA_CHANNEL_ADC3 | UDMA_ALT_SELECT,
                          UDMA_SIZE_16 | UDMA_SRC_INC_NONE | UDMA_DST_INC_16 |
                              UDMA_ARB_1);

    // Configuração da transferência para funcionar em modo Ping Pong
    //UDMA_CHANNEL_ACD3 é a origem
    //UDMA PRI_SELECT é a estrutura principal
    //
    uDMAChannelTransferSet(
        UDMA_CHANNEL_ADC3 | UDMA_PRI_SELECT, UDMA_MODE_PINGPONG,
        (void *)(ADC0_BASE + ADC_O_SSFIFO3), bufPrincipal, tamanhoBloco);
    uDMAChannelTransferSet(
        UDMA_CHANNEL_ADC3 | UDMA_ALT_SELECT, UDMA_MODE_PINGPONG,
        (void *)(ADC0_BASE + ADC_O_SSFIFO3), bufAlternativo, tamanhoBloco);

    // Ativa o canal do DMA
    uDMAChannelEnable(UDMA_CHANNEL_ADC3);
}

// Função para habilitar o timer para fazer a sincronização do DMA com o ADC
void timerInit()
{
    //
    // Enable the Timer0 peripheral
    //
    SysCtlPeripheralEnable(SYSCTL_PERIPH_TIMER0);
    //
    // Wait for the Timer0 module to be ready.
    //
    while (!SysCtlPeripheralReady(SYSCTL_PERIPH_TIMER0))
    {
    }

    // Desabilita o timer para configurá-lo corretamente
    TimerDisable(TIMER0_BASE, TIMER_A);

    //
    // Configura o timer A como timer periódico de 32 bits
    //
    TimerConfigure(TIMER0_BASE, TIMER_CFG_PERIODIC);
    //
    // Configura para exatos 32kHz (120MHz/32000)-1
    //
    TimerLoadSet(TIMER0_BASE, TIMER_A, 3749);
    //
    //  Linha importante que ativa o bit TAOTE, que liga o estouro do timer com a linha de trigger do ADC0
    TimerControlTrigger(TIMER0_BASE, TIMER_A, true);
    //
}

void PWMInnit()
{
    // Habilitando o módulo e a porta K
    SysCtlPeripheralEnable(SYSCTL_PERIPH_PWM0);
    SysCtlPeripheralEnable(SYSCTL_PERIPH_GPIOK);

    while (!SysCtlPeripheralReady(SYSCTL_PERIPH_PWM0));
    while (!SysCtlPeripheralReady(SYSCTL_PERIPH_GPIOK));

    // Define um clock de PWM igual ao clock do sistema (120 MHz)
    PWMClockSet(PWM0_BASE, PWM_SYSCLK_DIV_1);

    // Multiplexa o pino PK4 para M0PWM6 (tabela do manual)
    GPIOPinConfigure(GPIO_PK4_M0PWM6);
    GPIOPinTypePWM(GPIO_PORTK_BASE, GPIO_PIN_4);
    GPIOPadConfigSet(GPIO_PORTK_BASE, GPIO_PIN_4, GPIO_STRENGTH_8MA, GPIO_PIN_TYPE_STD);

    // Configura o gerador 3 em contagem regressiva
    // A régua do PWM é diferente do ADC, aqui 3,3V é 1000
    // PWM_SYSCLK_DIV_1 configura o divisor do clock para 1 sem divisão, assim ele
    // roda na velocidade máxima do registrador. PWM_GEN_MODE_DOWN inicia a
    // contagem em 1000 e vai regredindo. PWM_GEN_MODE_SYNC faz o gerador
    // funcionar de forma dependente, para aguardar o sincronismo global de
    // outros geradores PWM da placa
    PWMGenConfigure(PWM0_BASE, PWM_GEN_3,
                    PWM_GEN_MODE_DOWN | PWM_GEN_MODE_SYNC);
    PWMGenPeriodSet(PWM0_BASE, PWM_GEN_3,
                    750); // Para SysClock = 120 MHz -> 120 MHz / 160kHz = 1875

    // Inicia o duty cycle em 50%
    PWMPulseWidthSet(PWM0_BASE, PWM_OUT_6, 750 / 2);
    PWMSyncUpdate(PWM0_BASE, PWM_GEN_3_BIT);

    // Habilita a saída física no pino e liga a função
    PWMOutputState(PWM0_BASE, PWM_OUT_6_BIT, true);
    //Tirado a inilização daqui para ligar dentro da thread2
    // Habilita as interrupções
    PWMGenIntTrigEnable(PWM0_BASE, PWM_GEN_3, PWM_INT_CNT_ZERO);
    PWMIntEnable(PWM0_BASE, PWM_INT_GEN_3);
}

// Função para iniciar os valores dos botões, baseada em labs anteriores
void JoyStickButtonInnit(void)
{
    //
    // Enable the GPIO port to which the pushbuttons are connected.
    //
    MAP_SysCtlPeripheralEnable(SYSCTL_PERIPH_GPIOC);

    while (!ROM_SysCtlPeripheralReady(SYSCTL_PERIPH_GPIOC));

    //
    // Set each of the button GPIO pins as an input with a pull-up.
    //
    MAP_GPIODirModeSet(GPIO_PORTC_BASE, GPIO_PIN_6, GPIO_DIR_MODE_IN);
    MAP_GPIOPadConfigSet(GPIO_PORTC_BASE, GPIO_PIN_6,
                         GPIO_STRENGTH_2MA, GPIO_PIN_TYPE_STD_WPU);
}

void DisplaySetup(tContext *pContext, int16_t *pWidth, int16_t *pHeight)
{
    Crystalfontz128x128_Init();
    Crystalfontz128x128_SetOrientation(LCD_ORIENTATION_UP);

    GrContextInit(pContext, &g_sCrystalfontz128x128);
    GrFlush(pContext);
    GrContextFontSet(pContext, &g_sFontFixed6x8);

    *pWidth  = GrContextDpyWidthGet(pContext);
    *pHeight = GrContextDpyHeightGet(pContext);
}

void LEDS_innit()
{
    // Enable e espera que a porta esteja pronta para acesso
    MAP_SysCtlPeripheralEnable(SYSCTL_PERIPH_GPION);
    while (!SysCtlPeripheralReady(SYSCTL_PERIPH_GPION))
    {
    }

    // Configura a porta pro LED
    MAP_GPIOPinTypeGPIOOutput(GPIO_PORTN_BASE, (USER_LED1 | USER_LED2));

    // Enable e espera que a porta esteja pronta para acesso
    MAP_SysCtlPeripheralEnable(SYSCTL_PERIPH_GPIOF);
    while (!SysCtlPeripheralReady(SYSCTL_PERIPH_GPIOF))
    {
    }

    // Configura a porta pro LED
    MAP_GPIOPinTypeGPIOOutput(GPIO_PORTF_BASE, (USER_LED3));
}
