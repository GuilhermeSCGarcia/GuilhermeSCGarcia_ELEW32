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

#define SYST_CSR  (*((volatile uint32_t *)0xE000E010))
	
#define SYST_RVR  (*((volatile uint32_t *)0xE000E014))
	
#define SYST_CVR  (*((volatile uint32_t *)0xE000E018))
	
#define GPIO_PORTN_DATA_R (*((volatile uint32_t *)0x40064008))
	
#define DWT_CYCCNT  (*((volatile uint32_t *)0xE0001004))
	
extern void mil_pulsos_assembly();

extern void DWTinit();

/*------------------------------------------------------------------------------
 *
 *      Global vars
 *
 *------------------------------------------------------------------------------*/

uint32_t g_ui32SysClock;

volatile bool estado_led;

volatile uint32_t qtd_vezes;

/*------------------------------------------------------------------------------
 *
 *      File scope vars
 *
 *------------------------------------------------------------------------------*/
	
uint32_t t_inicio;
	
uint32_t t_fim;
	
uint32_t t_total_assembly;
uint32_t t_total_c;
uint32_t t_total_tiva;

/*------------------------------------------------------------------------------
 *
 *      Functions
 *
 *------------------------------------------------------------------------------*/

void SysTick_Handler(void) 
{
		estado_led = !(estado_led);
	  qtd_vezes++;
}


void mil_pulsos_C()
{
		SYST_RVR = 3999999;             // define o tempo da contagem
		SYST_CSR = 5;                   // clock do processador e enable no systick - 101
	
		int i;
		for(i = 0; i < 1000; i++)
		{
			
			GPIO_PORTN_DATA_R = 2;          // liga o led
			SYST_CVR = 0;                   // limpa o valor atual para começar a contagem

			while (SYST_CSR != 0x00010005)  // espera terminar a contagem
			{
			}
			
			GPIO_PORTN_DATA_R = 0;          // apagar o led
			SYST_CVR = 0;                   // limpa o valor atual para começar a contagem de novo
			
			while (SYST_CSR != 0x00010005)  // espera terminar a contagem de novo
			{
			}
			
		}
}

void mil_pulsos_tiva()
{
		estado_led = true;
		qtd_vezes = 0;
	
		MAP_SysTickPeriodSet(4000000);   // define o tempo da contagem
			
		MAP_SysTickIntEnable();          // habilita a interrupção
		MAP_SysTickEnable();             // habilita a contagem
	
	  // conta 2000 porque ele gera uma interrupção para acender e uma pra apagar, 
	  // então 2000 interrupções pra 1000 pulsos
	  while(qtd_vezes < 2000)                  
		{
			
			if(estado_led)
			{
				MAP_GPIOPinWrite(GPIO_PORTN_BASE, (USER_LED1), (USER_LED1));   // acende o led
			}
			else
			{
				MAP_GPIOPinWrite(GPIO_PORTN_BASE, (USER_LED1), 0);             // apaga o led
			}
			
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
		
		DWTinit();

		t_inicio = DWT_CYCCNT;
		mil_pulsos_assembly();
		t_fim = DWT_CYCCNT;
		t_total_assembly = t_fim - t_inicio;

		t_inicio = DWT_CYCCNT;		
		mil_pulsos_C();
		t_fim = DWT_CYCCNT;
		t_total_c = t_fim - t_inicio;
		
		t_inicio = DWT_CYCCNT;	
		mil_pulsos_tiva();
		t_fim = DWT_CYCCNT;
		t_total_tiva = t_fim - t_inicio;
		
		
		
    return 0;
}