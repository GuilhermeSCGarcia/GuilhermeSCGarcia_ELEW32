// Original file in Keil\TM4C_DFP\1.1.0\Device\Include\TM4C129
// Modified for purposes of integration to TivaWare
// Changes: main setsup clock/PLL
// By: Douglas Renaux - Oct 2023

// DR changes: file inclusions
#include <stdbool.h>
#include <stdint.h>

/* This is a small demo of the high-performance ThreadX kernel.  It includes
   examples of eight threads of different priorities, using a message queue,
   semaphore, mutex, event flags group, byte pool, and block pool.  */

#include "tx_api.h"

// DR changes: file inclusions
#include "TM4C129.h"           //also has declaration of SystemCoreClock
#include "driverlib/gpio.h"    //gpio
#include "driverlib/rom_map.h" //bot�o
#include "driverlib/sysctl.h"  //SysCtlClockFreqSet
#include "inc/hw_memmap.h"     //hardware

#define USER_LED1 GPIO_PIN_1 // LED D0
#define USER_LED2 GPIO_PIN_0 // LED D1
#define USER_LED3 GPIO_PIN_4 // LED D2

#define DWT_CYCCNT                                                             \
  (*((volatile uint32_t                                                        \
          *)0xE0001004)) // Endere�o do registrador que conta clocks

#define DEMO_STACK_SIZE 1024
#define DEMO_BYTE_POOL_SIZE 9120

// Prioridade das Threads
#define THREAD_1_PRIORITY 1
#define THREAD_2_PRIORITY 1
#define THREAD_3_PRIORITY 1

/* Fun��es declaradas*/

void blink_led(uint8_t led, uint32_t repetitions);

/* Define the ThreadX object control blocks...  */

TX_THREAD thread_1;
TX_THREAD thread_2;
TX_THREAD thread_3;
TX_BYTE_POOL byte_pool_0;
UCHAR memory_area[DEMO_BYTE_POOL_SIZE];

/* Define thread prototypes.  */

void thread_1_entry(ULONG thread_input);
void thread_2_entry(ULONG thread_input);
void thread_3_entry(ULONG thread_input);

// Variaveis para calcular tempo de itera��o do loop da fun��o blink_led
int32_t t_total;
uint32_t t_inicial;
uint32_t t_final;

/* Define main entry point.  */

int main() {
  //
  // Run from the PLL at 120 MHz.
  // Note: SYSCTL_CFG_VCO_240 is a new setting provided in TivaWare 2.2.x and
  // later to better reflect the actual VCO speed due to SYSCTL#22.
  //

  // see comments in sysctl.h regarding SYSCTL_CFG_VCO_480
  SystemCoreClock = SysCtlClockFreqSet((SYSCTL_XTAL_25MHZ | SYSCTL_OSC_MAIN |
                                        SYSCTL_USE_PLL | SYSCTL_CFG_VCO_240),
                                       120000000);

  // Enable e espera que a porta esteja pronta para acesso
  MAP_SysCtlPeripheralEnable(SYSCTL_PERIPH_GPION);
  while (!SysCtlPeripheralReady(SYSCTL_PERIPH_GPION)) {
  }

  // Configura a porta pro LED
  MAP_GPIOPinTypeGPIOOutput(GPIO_PORTN_BASE, (USER_LED1 | USER_LED2));

  // Enable e espera que a porta esteja pronta para acesso
  MAP_SysCtlPeripheralEnable(SYSCTL_PERIPH_GPIOF);
  while (!SysCtlPeripheralReady(SYSCTL_PERIPH_GPIOF)) { }

  // Configura a porta pro LED
  MAP_GPIOPinTypeGPIOOutput(GPIO_PORTF_BASE, (USER_LED3));

  /* Enter the ThreadX kernel.  */
  tx_kernel_enter();
}

/* Define what the initial system looks like.  */

void tx_application_define(void *first_unused_memory) {

  CHAR *pointer = TX_NULL;

  /* Create a byte memory pool from which to allocate the thread stacks.  */
  tx_byte_pool_create(&byte_pool_0, "byte pool 0", memory_area,
                      DEMO_BYTE_POOL_SIZE);

  /* Put system definition stuff in here, e.g. thread creates and other assorted
     create information.  */

  /* Allocate the stack for thread 1.  */
  tx_byte_allocate(&byte_pool_0, (VOID **)&pointer, DEMO_STACK_SIZE,
                   TX_NO_WAIT);

  /* Create the main thread.  */
  tx_thread_create(&thread_1, "thread 1", thread_1_entry, 0, pointer,
                   DEMO_STACK_SIZE, THREAD_1_PRIORITY, THREAD_1_PRIORITY, 5,
                   TX_AUTO_START);

  /* Allocate the stack for thread 2.  */
  tx_byte_allocate(&byte_pool_0, (VOID **)&pointer, DEMO_STACK_SIZE,
                   TX_NO_WAIT);

  tx_thread_create(&thread_2, "thread 2", thread_2_entry, 0, pointer,
                   DEMO_STACK_SIZE, THREAD_2_PRIORITY, THREAD_2_PRIORITY, 5,
                   TX_AUTO_START);

  /* Allocate the stack for thread 3.  */
  tx_byte_allocate(&byte_pool_0, (VOID **)&pointer, DEMO_STACK_SIZE,
                   TX_NO_WAIT);

  tx_thread_create(&thread_3, "thread 3", thread_3_entry, 0, pointer,
                   DEMO_STACK_SIZE, THREAD_3_PRIORITY, THREAD_3_PRIORITY, 5,
                   TX_AUTO_START);
}

/* Função para acender o led,
Cada iteração dura aproximadamente 416 ns (50 ciclos x 8,333 ns para cada um loop  de execução)
A quantidade de loop foi calculada executando 10000000 de loops e dividino pelo valor registrado DWT_CYCCNT, que deu 50005281 ciclos.

Calculado através do registrador DWT_CYCCNT, fazendo a diferenca entre o tempo
antes da função executar e depois, com as variaveis t_inicio,t_final e t_total

*/

void blink_led(uint8_t led, uint32_t repetitions) {
  for (uint32_t i = 0; i < repetitions; i++) {
    if (led == USER_LED1 || led == USER_LED2) {
			GPIOPinWrite(GPIO_PORTF_BASE, USER_LED3, 0x0);
      GPIOPinWrite(GPIO_PORTN_BASE, USER_LED1 | USER_LED2, led);
    } else if (led == USER_LED3) {
      GPIOPinWrite(GPIO_PORTN_BASE, USER_LED1 | USER_LED2, 0x0);
      GPIOPinWrite(GPIO_PORTF_BASE, USER_LED3, led);
    }
    GPIOPinWrite(GPIO_PORTN_BASE, USER_LED1 | USER_LED2, 0x0);
    GPIOPinWrite(GPIO_PORTF_BASE, USER_LED3, 0x0);
  }
}

/* Define the test threads.  */

/* Seguindo a tabela no lab e fazendo uma regra de 3: (300e-3 / 416.67e-9) = 720.000 repetições */
void thread_1_entry(ULONG thread_input) 
{
  UINT status;
  while (1) 
	{
		t_inicial = DWT_CYCCNT;
    blink_led(USER_LED1, 720000);
    //tx_thread_sleep(70);
		t_final = DWT_CYCCNT;
		t_total = t_final - t_inicial;
  }
}


/* Seguindo a tabela no lab e fazendo uma regra de 3: (500e-3 / 416.67e-9) = 1.200.000 repetições */
void thread_2_entry(ULONG thread_input) 
{
  UINT status;

  while (1) 
	{
    blink_led(USER_LED2, 1200000);
    tx_thread_sleep(100);
  }
}


/* Seguindo a tabela no lab e fazendo uma regra de 3: (800e-3 / 416.67e-9) = 1.920.000 repetições */
void thread_3_entry(ULONG thread_input) 
{
  UINT status;

  while (1) 
	{
    blink_led(USER_LED3, 1920000);
    tx_thread_sleep(320);
  }
}


