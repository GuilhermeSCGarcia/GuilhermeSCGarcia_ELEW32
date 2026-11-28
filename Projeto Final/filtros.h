/*__________________________________________________________________________________
|       Disciplina de Sistemas Embarcados
|       Prof. Douglas Renaux
| __________________________________________________________________________________
|
|       Projeto Final - Modulo de Filtragem FIR (CMSIS-DSP)
| __________________________________________________________________________________
*/

/**
 * @file     filtros.h
 * @author   Guilherme e Laura 
 * @brief    Definicoes, tipos e prototipos das funcoes de filtragem FIR
 *           (Passa-Baixas, Passa-Altas e Passa-Faixa com 101 taps).
 * @version  V1
 * @date     2026
 ******************************************************************************/

#ifndef FILTROS_H
#define FILTROS_H

/*------------------------------------------------------------------------------
 *
 *      File includes
 *
 *------------------------------------------------------------------------------*/
#include <stdint.h>

/*------------------------------------------------------------------------------
 *
 *      Global Typedefs, constants and defines
 *
 *------------------------------------------------------------------------------*/
#define TAXA_AMOSTRAGEM_HZ  32000.0f
#define NUM_TAPS            101
#if (NUM_TAPS % 2) == 0
#error "NUM_TAPS deve ser impar para manter simetria Tipo I (FPB/FPA/FPF)."
#endif
#define NUM_MEIO_TAPS       ((NUM_TAPS + 1) / 2)

typedef enum {
    FILTRO_PASSA_ALTAS = 0,  /* Topo da lista (indice 0) */
    FILTRO_PASSA_FAIXA = 1,  /* Meio da lista (indice 1) */
    FILTRO_PASSA_BAIXAS = 2, /* Base da lista (indice 2) */
    TOTAL_FILTROS            /* Vale 3 automaticamente */
} TipoFiltro;

/*------------------------------------------------------------------------------
 *
 *      Global vars declarations
 *
 *------------------------------------------------------------------------------*/
extern volatile uint16_t *pPwmAtivo;
extern volatile uint16_t *pPwmProximo;

/*------------------------------------------------------------------------------
 *
 *      Function prototypes
 *
 *------------------------------------------------------------------------------*/
void Inicializar_FiltroFIR_DSP(void);
void atualizarCoeficientesFIR(TipoFiltro tipo, uint32_t fc1_hz, uint32_t fc2_hz);
void filtrarSinal(volatile uint16_t *bloco_de_entrada, uint32_t filtro_ativo);

#endif /* FILTROS_H */
