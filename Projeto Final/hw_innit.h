/*__________________________________________________________________________________
|       Disciplina de Sistemas Embarcados
|       Prof. Douglas Renaux
| __________________________________________________________________________________
|
|       Projeto Final - Inicialização de Hardware
| __________________________________________________________________________________
*/

/**
 * @file     hw_innit.h
 * @author   Guilherme e Laura
 * @brief    Protótipos das funções de inicialização de periféricos (ADC, uDMA,
 *           Timer0, PWM e botão do joystick).
 * @version  V1
 * @date     2026
 ******************************************************************************/

#ifndef HW_INNIT_H
#define HW_INNIT_H
#define USER_LED1 GPIO_PIN_1 // LED D0
#define USER_LED2 GPIO_PIN_0 // LED D1
#define USER_LED3 GPIO_PIN_4 // LED D2


/*------------------------------------------------------------------------------
 *
 *      File includes
 *
 *------------------------------------------------------------------------------*/
#include <stdbool.h>
#include <stdint.h>
#include "grlib.h"

/*------------------------------------------------------------------------------
 *
 *      Global Typedefs, constants and defines
 *
 *------------------------------------------------------------------------------*/
#define TAMANHO_BLOCO 100

/*------------------------------------------------------------------------------
 *
 *      Global vars declarations
 *
 *------------------------------------------------------------------------------*/
/* Se passar os buffers por parâmetro em uDMAInnit, não precisa de extern aqui. */

/*------------------------------------------------------------------------------
 *
 *      Function prototypes
 *
 *------------------------------------------------------------------------------*/
void JoyStickButtonInnit(void);
void ADCInnit(void);
void uDMAInnit(uint8_t *tabelaDMA, uint16_t *bufPrincipal, uint16_t *bufAlternativo, uint32_t tamanhoBloco);
void timerInit(void);
void PWMInnit(void);
void DisplaySetup(tContext *pContext, int16_t *pWidth, int16_t *pHeight);
void LEDS_innit();

#endif /* HW_INNIT_H */