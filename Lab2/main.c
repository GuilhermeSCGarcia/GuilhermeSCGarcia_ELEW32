/*__________________________________________________________________________________
|       Disciplina de Sistemas Embarcados - 2026-2
|       Prof. Douglas Renaux
| __________________________________________________________________________________
|
|		Lab 2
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
#include <stdint.h>
#include <stdbool.h>
#include "template.h"
#include "inc/hw_types.h"
#include "inc/hw_ints.h"
#include "inc/hw_memmap.h"
#include "driverlib/sysctl.h"
#include "driverlib/gpio.h"
#include "driverlib/debug.h"
#include "driverlib/fpu.h"
#include "driverlib/gpio.h"
#include "driverlib/interrupt.h"
#include "driverlib/pin_map.h"
#include "driverlib/rom.h"
#include "driverlib/rom_map.h"
#include "driverlib/sysctl.h"
#include "driverlib/uart.h"
#include "drivers/buttons.h"
#include "utils/uartstdio.h"
#include "driverlib/systick.h"

/*------------------------------------------------------------------------------
 *
 *      Typedefs and constants
 *
 *------------------------------------------------------------------------------*/
#define USER_LED1  GPIO_PIN_1
/*------------------------------------------------------------------------------
 *
 *      Global vars
 *
 *------------------------------------------------------------------------------*/
uint32_t g_ui32SysClock;
volatile uint32_t contador;
volatile uint32_t clocks; 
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
 
 // Função para contar a quantidade de clocks e de milisegundos
void SysTick_Handler(void) // nome antigo Systyck_Handler(void)
{
	contador++;
	clocks = contador * (120000); 
}

// Função para lidar com a interrupção do botão SW1
void GPIOJ_Handler(void) // nome antigo void ButtonHandler(void)
{
	    // Limpa o ACK da interrupção
			uint32_t status = MAP_GPIOIntStatus(GPIO_PORTJ_BASE, true);
      MAP_GPIOIntClear(GPIO_PORTJ_BASE, status);
	
			// Desliga o LED
			MAP_GPIOPinWrite(GPIO_PORTN_BASE, (USER_LED1), 0);
			UARTprintf("Apertou o botao! \n\n");
	    UARTprintf("Levou %d ms -- %d clocks. \n\n", contador, clocks);
	
	    // Desabilita pra parar de contar
	    MAP_SysTickIntDisable();
	    MAP_SysTickDisable();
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

/**
 * Main function.
 *
 * @param[in] argc - not used, declared for compatibility
 * @param[in] argv - not used, declared for compatibility
 * @returns int    - not used, declared for compatibility
 */
 
int main(void)
{
    // Run from the PLL at 120 MHz.
    g_ui32SysClock = SysCtlClockFreqSet((SYSCTL_XTAL_25MHZ | SYSCTL_OSC_MAIN | SYSCTL_USE_PLL | SYSCTL_CFG_VCO_240), 120000000);

    ButtonsInit();
	  ConfigureUART();
	
    // Enable e espera que a porta esteja pronta para acesso
    MAP_SysCtlPeripheralEnable(SYSCTL_PERIPH_GPION);
    while(!SysCtlPeripheralReady(SYSCTL_PERIPH_GPION))
    {
    }
    
    // Configura a porta pro LED
    MAP_GPIOPinTypeGPIOOutput(GPIO_PORTN_BASE, (USER_LED1));
		// Acende o LED
		MAP_GPIOPinWrite(GPIO_PORTN_BASE, (USER_LED1), USER_LED1);
		
		// Configura pro Systick fazer interrupção de 1ms em 1 ms
		MAP_SysTickPeriodSet(g_ui32SysClock/1000);
		// Registra qual a função da interrupção dele
		//SysTickIntRegister(Systyck_Handler); <-- comentei essa linha para usar o nome padrão do CMSIS
		// Coloca uma prioridade menor
		MAP_IntPrioritySet(FAULT_SYSTICK, 0x80);
		// Habilita a interrupção
		MAP_SysTickIntEnable();
		// Habilita o Systick
		MAP_SysTickEnable();
		
		// Registra a função pra interrupção na porta J
		//IntRegister(INT_GPIOJ, ButtonHandler); <-- comentei essa linha e substiui o nome da função pelo nome padrão CMSIS
		//Desse modo, o compilador do C não precisa mudar o endereço da tabela de vetores para a RAM, porque essas funções 
		//Escrevem direto na tabela.
		// Registra que é só o pino 0 da porta J e com borda de descida
		MAP_GPIOIntTypeSet(GPIO_PORTJ_BASE, GPIO_PIN_0, GPIO_FALLING_EDGE);
		MAP_GPIOIntEnable(GPIO_PORTJ_BASE, GPIO_INT_PIN_0);
		// Coloca uma prioridade maior que a do Systick
		MAP_IntPrioritySet(INT_GPIOJ, 0x40);
		// Habilita a interrupção na porta J
		MAP_IntEnable(INT_GPIOJ);
		
		// Habilita interrupções do processador
		IntMasterEnable();
		
    // Loop Forever
    while(1)
    {
				if (contador > 3000)
				{
					UARTprintf("Tempo de 3 segundos excedido! Fim do jogo.");
					// Desabilita pra parar de contar
					SysTickIntDisable();
					SysTickDisable();
					return 0;
				}
		}
		
    return 0;
}