/**************************************************************************//**
Arquivo para iniciar o DWT
 ******************************************************************************/

#include <stdint.h>
#include "TM4C129.h"


void DWTinit()
{
	CoreDebug->DEMCR |= CoreDebug_DEMCR_TRCENA_Msk; // ativa os blocos de debug da placa
	DWT->CYCCNT = 0; //zera o contador 
	DWT->CTRL |= DWT_CTRL_CYCCNTENA_Msk; // ativa o contador no registrador de controle
}
