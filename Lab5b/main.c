// Original file in Keil\TM4C_DFP\1.1.0\Device\Include\TM4C129
// Modified for purposes of integration to TivaWare
// Changes: main setsup clock/PLL
// By: Douglas Renaux - Oct 2023

// DR changes: file inclusions
#include <stdbool.h>
#include <stdint.h>

/* This is a small demo of the high-performance ThreadX kernel.  It includes examples of eight
   threads of different priorities, using a message queue, semaphore, mutex, event flags group, 
   byte pool, and block pool.  */

#include "tx_api.h"

// DR changes: file inclusions
#include "TM4C129.h"				//also has declaration of SystemCoreClock
#include "driverlib/sysctl.h"		//SysCtlClockFreqSet
#include "driverlib/rom_map.h" //botão
#include "driverlib/gpio.h" //gpio
#include "inc/hw_memmap.h" //hardware

#define USER_LED1  GPIO_PIN_1
#define DEMO_STACK_SIZE         1024
#define DEMO_BYTE_POOL_SIZE     9120

/* Define the ThreadX object control blocks...  */

TX_THREAD               thread_0;
TX_BYTE_POOL            byte_pool_0;
UCHAR                   memory_area[DEMO_BYTE_POOL_SIZE];

/* Define thread prototypes.  */

void    thread_0_entry(ULONG thread_input);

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
																			 
	
		// Enable e espera que a porta esteja pronta para acesso
    MAP_SysCtlPeripheralEnable(SYSCTL_PERIPH_GPION);
    while(!SysCtlPeripheralReady(SYSCTL_PERIPH_GPION))
    {
    }
    
    // Configura a porta pro LED
    MAP_GPIOPinTypeGPIOOutput(GPIO_PORTN_BASE, (USER_LED1));
	
	
    /* Enter the ThreadX kernel.  */
    tx_kernel_enter();
}


/* Define what the initial system looks like.  */

void    tx_application_define(void *first_unused_memory)
{

		CHAR    *pointer = TX_NULL;


    /* Create a byte memory pool from which to allocate the thread stacks.  */
    tx_byte_pool_create(&byte_pool_0, "byte pool 0", memory_area, DEMO_BYTE_POOL_SIZE);

    /* Put system definition stuff in here, e.g. thread creates and other assorted
       create information.  */

    /* Allocate the stack for thread 0.  */
    tx_byte_allocate(&byte_pool_0, (VOID **) &pointer, DEMO_STACK_SIZE, TX_NO_WAIT);

    /* Create the main thread.  */
    tx_thread_create(&thread_0, "thread 0", thread_0_entry, 0,  
            pointer, DEMO_STACK_SIZE, 
            1, 1, TX_NO_TIME_SLICE, TX_AUTO_START);

    /* Release the block back to the pool.  */
    tx_block_release(pointer);
}



/* Define the test threads.  */

void    thread_0_entry(ULONG thread_input)
{

UINT    status;


    /* This thread simply sits in while-forever-sleep loop.  */
    while(1)
    {
					MAP_GPIOPinWrite(GPIO_PORTN_BASE, (USER_LED1), 0x0); //apaga o led
					tx_thread_sleep(100); //espera  1 segundo
					MAP_GPIOPinWrite(GPIO_PORTN_BASE, (USER_LED1), USER_LED1); //acende o led
					tx_thread_sleep(100); //espera 1 segundo

    }
}
