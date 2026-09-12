/*__________________________________________________________________________________
|       Disciplina de Sistemas Embarcados - 2023-1
|       Prof. Douglas Renaux
|
__________________________________________________________________________________
|
|		Lab 1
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

/*------------------------------------------------------------------------------
 *
 *      Global vars
 *
 *------------------------------------------------------------------------------*/

//Trazendo as variáveis direto do arquivo images.c
extern "C" {
uint16_t EightBitHistogram(uint16_t width, uint16_t height,
                           const uint8_t *p_image, uint16_t *p_histogram);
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

	uint16_t total_pixels; //conta a quantidade de pixels
	uint16_t histogram[256];//tabela que guarda a contagem de pixels

/*------------------------------------------------------------------------------
 *
 *      Functions
 *
 *------------------------------------------------------------------------------*/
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
		
    UARTprintf("\n Tabela do histograma:\n");
    
    for (int i = 0; i < 256; i++)
    { 
        UARTprintf(" Tom: %d , qtd de pixel: %d\n", i, static_cast<int>(histogram[i]));
    }
		
		UARTprintf(" Total de pixels processados : %d", static_cast<int>(total_pixels));
}
 
int main(){
	
	ConfigureUART(); // configura a comunicação UART

	total_pixels = EightBitHistogram(width1,height1,p_start_image1,histogram);
	showHistogram();
	
	return 0;
}