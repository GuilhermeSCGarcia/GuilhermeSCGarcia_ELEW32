/*__________________________________________________________________________________
|       Disciplina de Sistemas Embarcados - 2026-2
|       Prof. Douglas Renaux
| __________________________________________________________________________________
|
|		Lab 4b
| __________________________________________________________________________________
*/

/**
 * @file     insert filename here
 * @author   insert authors names here
 * @brief    Solution to Lab4b of ELF74/CSW41 - UTFPR. \n 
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
#include "inc/hw_types.h"
#include "inc/hw_ints.h"
#include "inc/hw_memmap.h"
#include "driverlib/gpio.h"
#include "driverlib/pin_map.h"
#include "driverlib/rom.h"
#include "driverlib/rom_map.h"
#include "driverlib/sysctl.h"
#include "driverlib/uart.h"
#include "utils/uartstdio.h"

/*------------------------------------------------------------------------------
 *
 *      Typedefs and constants
 *
 *------------------------------------------------------------------------------*/
#define USER_LED1  GPIO_PIN_1

#define DWT_CYCCNT  (*((volatile uint32_t *)0xE0001004))
	
#define GPIO_PORTN_DATA_R (*((volatile uint32_t *)0x40064008))
	
extern void mil_pulsos_assembly();

extern void DWTinit();

/*------------------------------------------------------------------------------
 *
 *      Global vars
 *
 *------------------------------------------------------------------------------*/

uint32_t g_ui32SysClock;


/*------------------------------------------------------------------------------
 *
 *      File scope vars
 *
 *------------------------------------------------------------------------------*/
	
uint32_t inicio;
	
uint32_t fim;
	
uint32_t clocks_assembly;
uint32_t clocks_c;
uint32_t clocks_tiva;

double cte_clock_pra_ms;
double tempo_ms_assembly;
double tempo_ms_c;
double tempo_ms_tiva;

/*------------------------------------------------------------------------------
 *
 *      Functions
 *
 *------------------------------------------------------------------------------*/

void mil_pulsos_C()
{	
		int i;
		for(i = 0; i < 1000; i++)
		{
			
			GPIO_PORTN_DATA_R = 2;          // liga o led	
			GPIO_PORTN_DATA_R = 0;          // apaga o led	
			
		}
}

void mil_pulsos_tiva()
{
		int i;
	  for(i = 0; i < 1000; i++)                 
		{
			
				MAP_GPIOPinWrite(GPIO_PORTN_BASE, (USER_LED1), (USER_LED1));   // acende o led
				MAP_GPIOPinWrite(GPIO_PORTN_BASE, (USER_LED1), 0);             // apaga o led
		}			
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

    // enable e espera que a porta do led esteja pronta para acesso
    MAP_SysCtlPeripheralEnable(SYSCTL_PERIPH_GPION);
    while(!SysCtlPeripheralReady(SYSCTL_PERIPH_GPION))
    {
    }
    
    // configura a porta pro LED como saída
    MAP_GPIOPinTypeGPIOOutput(GPIO_PORTN_BASE, (USER_LED1));
		
		// faz o cálculo do tempo de um clock
		cte_clock_pra_ms = 1.0/120000;
		
		DWTinit();

		inicio = DWT_CYCCNT;
		mil_pulsos_assembly();
		fim = DWT_CYCCNT;
		clocks_assembly = fim - inicio;
		tempo_ms_assembly = clocks_assembly * cte_clock_pra_ms;

		inicio = DWT_CYCCNT;		
		mil_pulsos_C();
		fim = DWT_CYCCNT;
		clocks_c = fim - inicio;
		tempo_ms_c = clocks_c * cte_clock_pra_ms;
		
		inicio = DWT_CYCCNT;	
		mil_pulsos_tiva();
		fim = DWT_CYCCNT;
		clocks_tiva = fim - inicio;
		tempo_ms_tiva = clocks_tiva * cte_clock_pra_ms;
		
		
		
    return 0;
}