#ifndef COEFICIENTES_FIR_H
#define COEFICIENTES_FIR_H

#include <stdint.h>
#include "arm_math.h"

#define NUM_FREQS_FIR      100
#define NUM_TAPS_FIR       51
#define NUM_MEIO_TAPS_FIR  26

// Tabela compactada em Flash (simetria + Q15): 100 x 26 x 2 bytes = 5200 bytes
extern const int16_t TabelaCoeficientesFIR[NUM_FREQS_FIR][NUM_MEIO_TAPS_FIR];

#endif // COEFICIENTES_FIR_H
