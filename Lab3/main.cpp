/*__________________________________________________________________________________
|       Disciplina de Sistemas Embarcados - 2026-2
|       Prof. Douglas Renaux
|
__________________________________________________________________________________
|
|		Lab 3
|
__________________________________________________________________________________
*/

/**
 * @file     insert filename here
 * @author   insert authors names here
 * @brief    Solution to Lab1 of ELF74/CSW41 - UTFPR. \n
 *           Tools instalation and validation procedure.\n
 *           Show messages on terminal using std::cout. \n
 *           Show current value of some predefined macros (preprocessor
 * symbols).\n Read float value from terminal using std::cin.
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
#include "utils/uartstdio.h"
#include "driverlib/systick.h"


/*------------------------------------------------------------------------------
 *
 *      Typedefs and constants
 *
 *------------------------------------------------------------------------------*/
 
 #define DWT_CYCCNT  (*((volatile uint32_t *)0xE0001004))

/*------------------------------------------------------------------------------
 *
 *      Global vars
 *
 *------------------------------------------------------------------------------*/

//Trazendo as variáveis direto do arquivo images.c
extern "C" 
{
uint16_t EightBitHistogram(uint16_t width, uint16_t height, const uint8_t *p_image, uint16_t *p_histogram);
	
extern const uint16_t width0;
extern const uint16_t height0;
extern const uint8_t * const p_start_image0;
extern const uint8_t * const p_start_image1;
extern const uint16_t width1;
extern const uint16_t height1;
extern const uint8_t image0[3][4];
extern const uint8_t image1[120][160];
extern const uint32_t SystemCoreClock; //macro que tem a frequência padrão da placa.
}

/*------------------------------------------------------------------------------
 *
 *      File scope vars
 *
 *------------------------------------------------------------------------------*/

	uint16_t total_pixels;   //conta a quantidade de pixels
	uint16_t histogram[256]; //vetor que guarda a contagem de pixels
	uint32_t t_inicio;
	uint32_t t_fim;
	uint32_t t_total;

/*------------------------------------------------------------------------------
 *
 *      Functions
 *
 *------------------------------------------------------------------------------*/

	void showHistogram(void);
	extern "C"
		{
			void DWTinit();
		}
/**
 * Main function.
 *
 * @param[in] argc - not used, declared for compatibility
 * @param[in] argv - not used, declared for compatibility
 * @returns int    - not used, declared for compatibility
 */
 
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
    UARTStdioConfig(0, 115200, SystemCoreClock);
}

//Função para mostrar o histograma em forma de tabela
void showHistogram(void)
{
	
		if(total_pixels == 0)
		{
			UARTprintf("Erro: imagem maior que 64K pixels!");
		} 
		else
		{	
			UARTprintf("\n Tabela do histograma:\n");
			
			for (int i = 0; i < 256; i++)
			{ 
					UARTprintf(" Tom: %d , qtd de pixels: %d\n", i, static_cast<int>(histogram[i]));
			}
			
			UARTprintf(" Total de pixels processados : %d\n", static_cast<int>(total_pixels));
			UARTprintf(" Clock do sistema : %d\n", static_cast<int>(SystemCoreClock));
			UARTprintf(" Tempo de execucao do codigo: %u ciclos\n", t_total);
	}
}



 
int main()
{
	
	ConfigureUART(); // configura a comunicação UART
	DWTinit();       //inicia o timer
	t_inicio = DWT_CYCCNT; //Guarda quantos clocks ja temos antes de rodar o programa
	total_pixels = EightBitHistogram(10003, 1500, p_start_image0, histogram);
	t_fim = DWT_CYCCNT; //Guarda quantos clocks temos após rodar o programa
	t_total = t_fim - t_inicio; //Calcula a quantidade efetiva de clocks em que o programa rodou.
	showHistogram();
	
	return 0;
}