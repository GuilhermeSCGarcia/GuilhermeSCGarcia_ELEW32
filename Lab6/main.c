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

// Prioridade das Threads
#define THREAD_1_PRIORITY 1 //prioridade alta (menor)
#define THREAD_2_PRIORITY 2 //prioridade média (um pouco maior)
#define THREAD_3_PRIORITY 3 //prioridade baixa (maior)

/* Fun��es declaradas*/

void blink_led(uint8_t led, uint32_t repetitions);

/* Define the ThreadX object control blocks...  */
TX_THREAD thread_1;
TX_THREAD thread_2;
TX_THREAD thread_3;
TX_MUTEX  mutex_0;

/* Pilhas estáticas */
UCHAR thread_1_stack[DEMO_STACK_SIZE];
UCHAR thread_2_stack[DEMO_STACK_SIZE];
UCHAR thread_3_stack[DEMO_STACK_SIZE];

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

	// THREAD 1
	/*tx_thread_create(&thread_1, "thread 1", thread_1_entry, 0, pointer,                       //a
                   DEMO_STACK_SIZE, THREAD_1_PRIORITY, THREAD_1_PRIORITY, 5,
                   TX_AUTO_START); */
	/*tx_thread_create(&thread_1, "thread 1", thread_1_entry, 0, pointer,                       //b
                   DEMO_STACK_SIZE, THREAD_1_PRIORITY, 0, TX_NO_TIME_SLICE,
                   TX_AUTO_START); */
   tx_thread_create(&thread_1, "thread 1", thread_1_entry, 0, thread_1_stack,
                   DEMO_STACK_SIZE, THREAD_1_PRIORITY, THREAD_1_PRIORITY, TX_NO_TIME_SLICE,   //c, d e e
                   TX_AUTO_START); 

	// THREAD 2					 
  /*tx_thread_create(&thread_2, "thread 2", thread_2_entry, 0, pointer,                      //a
                   DEMO_STACK_SIZE, THREAD_2_PRIORITY, THREAD_2_PRIORITY, 5,
                   TX_AUTO_START);*/
	/*tx_thread_create(&thread_2, "thread 2", thread_2_entry, 0, pointer,
                   DEMO_STACK_SIZE, THREAD_2_PRIORITY, 0, TX_NO_TIME_SLICE,                  //b
                   TX_AUTO_START);*/
  tx_thread_create(&thread_2, "thread 2", thread_2_entry, 0, thread_2_stack,
                   DEMO_STACK_SIZE, THREAD_2_PRIORITY, THREAD_2_PRIORITY, TX_NO_TIME_SLICE,  //c, d e e
                   TX_AUTO_START);

	// THREAD 3
  /*tx_thread_create(&thread_3, "thread 3", thread_3_entry, 0, pointer,                      //a
                   DEMO_STACK_SIZE, THREAD_3_PRIORITY, THREAD_3_PRIORITY, 5,
                   TX_AUTO_START);*/
  /*tx_thread_create(&thread_3, "thread 3", thread_3_entry, 0, pointer,                      //b
                   DEMO_STACK_SIZE, THREAD_3_PRIORITY, 0, TX_NO_TIME_SLICE,
                   TX_AUTO_START);*/
  tx_thread_create(&thread_3, "thread 3", thread_3_entry, 0, thread_3_stack,
                   DEMO_STACK_SIZE, THREAD_3_PRIORITY, THREAD_3_PRIORITY, TX_NO_TIME_SLICE,  //c, d e e
                   TX_AUTO_START);
				
	//tx_mutex_create(&mutex_0, "mutex 0", TX_NO_INHERIT);	  //d			
	tx_mutex_create(&mutex_0, "mutex 0", TX_INHERIT);       //e
}

/* Função para acender o led,
Cada iteração dura aproximadamente 416 ns (50 ciclos x 8,333 ns para um loop de execução).
A quantidade de ciclos foi calculada executando 10.000.000 repetições do loop e dividino pelo valor registrado DWT_CYCCNT, que deu 50.005.281 ciclos.
50.005.281 ciclos para 10.000.00 repetições -> 50 ciclos para 1 repetição.

Calculado através do registrador DWT_CYCCNT, fazendo a diferenca entre o tempo
antes da função executar e depois, com as variaveis t_inicio,t_final e t_total.

*/

void blink_led(uint8_t led, uint32_t repetitions) 
{
  for (uint32_t i = 0; i < repetitions; i++) 
	{
    if (led == USER_LED1 || led == USER_LED2) 
		{
			GPIOPinWrite(GPIO_PORTF_BASE, USER_LED3, 0x0);              //apaga o led 3
      GPIOPinWrite(GPIO_PORTN_BASE, USER_LED1 | USER_LED2, led);  //acende ou o led1 ou o led2 dependendo da entrada
    } 
		else if (led == USER_LED3) 
		{
      GPIOPinWrite(GPIO_PORTN_BASE, USER_LED1 | USER_LED2, 0x0);  //apaga o led 1 e o led 2
      GPIOPinWrite(GPIO_PORTF_BASE, USER_LED3, led);              //acende o led 3
    }
		
    GPIOPinWrite(GPIO_PORTN_BASE, USER_LED1 | USER_LED2, 0x0);    //apaga o led 1 e o led 2
    GPIOPinWrite(GPIO_PORTF_BASE, USER_LED3, 0x0);                //apaga o led 3 
  }
}

/* Seguindo a tabela no lab e fazendo uma regra de 3: (300e-3 / 416.67e-9) = 720.000 repetições */
void thread_1_entry(ULONG thread_input) 
{
  UINT status;
	
  while (1) 
	{
		/* tenta pegar o mutex */
		status = tx_mutex_get(&mutex_0, TX_WAIT_FOREVER);
	
    /* Check status.  */
		if (status != TX_SUCCESS)
			break;
	
		t_inicial = DWT_CYCCNT;
    //blink_led(USER_LED1, 7200000); // 720.000 repetições para 300 ms (a, b e c)
		
		blink_led(USER_LED1, 3600000);   // executa metade
		status = tx_mutex_put(&mutex_0); //libera o mutex
    /* Check status.  */
    if (status != TX_SUCCESS)
      break;
		blink_led(USER_LED1, 3600000);   // executa a outra metade
		
    tx_thread_sleep(700);          // 1 tick -> 10 ms portanto 70 ticks -> 700 ms
		t_final = DWT_CYCCNT;
		t_total = t_final - t_inicial;
  }
	                                // total = 1000 ms = 1 s
}


/* Seguindo a tabela no lab e fazendo uma regra de 3: (500e-3 / 416.67e-9) = 1.200.000 repetições */
void thread_2_entry(ULONG thread_input) 
{
  UINT status;

  while (1) 
	{
    blink_led(USER_LED2, 12000000); // 1.200.000 repetições para 500 ms
    tx_thread_sleep(1000);          // 1000 ms
  }																 // total = 1500 ms = 1,5 s
}


/* Seguindo a tabela no lab e fazendo uma regra de 3: (800e-3 / 416.67e-9) = 1.920.000 repetições */
void thread_3_entry(ULONG thread_input) 
{
  UINT status;

  while (1) 
	{
		/* tenta pegar o mutex */
		status = tx_mutex_get(&mutex_0, TX_WAIT_FOREVER);
		
		/* Check status.  */
		if (status != TX_SUCCESS)
			break;
		
    //blink_led(USER_LED3, 19200000);  // 1.920.000 repetições para 800 ms (a, b e c)
		
		blink_led(USER_LED3, 9600000);    // executa metade
		status = tx_mutex_put(&mutex_0); //libera o mutex
    /* Check status.  */
    if (status != TX_SUCCESS)
      break;
		blink_led(USER_LED3, 9600000);    // executa a outra metade
		
    tx_thread_sleep(3200);            // 3200 ms
  }                                  // total = 4000 ms = 4 s
}
