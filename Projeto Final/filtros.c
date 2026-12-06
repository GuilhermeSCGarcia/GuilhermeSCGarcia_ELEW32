/*__________________________________________________________________________________
|       Disciplina de Sistemas Embarcados
|       Prof. Douglas Renaux
| __________________________________________________________________________________
|
|       Projeto Final - Modulo de Filtragem FIR (CMSIS-DSP)
| __________________________________________________________________________________
*/

/**
 * @file     filtros.c
 * @author   Guilherme e Laura 
 * @brief    Implementacao dos filtros FIR parametrizaveis (FPB, FPA e FPF)
 *           com janela de Hamming (101 taps) e ping-pong de saida para PWM.
 * @version  V1
 * @date     2026
 ******************************************************************************/

/*------------------------------------------------------------------------------
 *
 *      File includes
 *
 *------------------------------------------------------------------------------*/
#include <math.h>
#include <stdint.h>
#include "arm_math.h"
#include "hw_innit.h"
#include "filtros.h"

/*------------------------------------------------------------------------------
 *
 *      Global vars
 *
 *------------------------------------------------------------------------------*/
volatile uint16_t *pPwmAtivo   = 0;
volatile uint16_t *pPwmProximo = 0;

/*------------------------------------------------------------------------------
 *
 *      File scope vars
 *
 *------------------------------------------------------------------------------*/
static arm_fir_instance_f32 filtroFIR;
static float32_t CoeficientesFiltro[NUM_TAPS];
static float32_t EstadoFiltro[TAMANHO_BLOCO + NUM_TAPS - 1];
static float32_t entrada_do_filtro[TAMANHO_BLOCO];
static float32_t saida_do_filtro[TAMANHO_BLOCO];

/* Buffers Ping-Pong de saida para o PWM */
static uint16_t saidaPWM_A[TAMANHO_BLOCO];
static uint16_t saidaPWM_B[TAMANHO_BLOCO];

/*------------------------------------------------------------------------------
 *
 *      Private functions
 *
 *------------------------------------------------------------------------------*/

/* Calcula apenas a primeira metade simetrica (0..M) de um FIR Passa-Baixas com janela de Hamming */
static void Calcular_Metade_PassaBaixas(float32_t fc_hz, float32_t fs_hz, float32_t *metade)
{
    //Metade do filtro
    const int32_t M = (NUM_TAPS - 1) / 2;
    //Frequencia de corte normalizada pela freq de amostragem
    const float32_t wc = 2.0f * PI * (fc_hz / fs_hz);
    //Soma necessária para fazer a normalização do ganho unitário
    float32_t soma = 0.0f;

    for (int32_t n = 0; n <= M; n++)
    {
        //Reposiciona o indice da sinc para que o centro caia certo no vetor (já que o calculo original vai de -50 a 50 e o vetor vai de 0 a 100)
        int32_t k = n - M;
        //Proteção caso k = 0
        float32_t hd = (k == 0) ? (wc / PI) : (sinf(wc * (float32_t)k) / (PI * (float32_t)k));
        //Calcula o valor da janela de Hamming para suavizar a borda 
        float32_t janela = 0.54f - 0.46f * cosf((2.0f * PI * (float32_t)n) / (float32_t)(NUM_TAPS - 1));
        //Calcula o valor do coeficiente, multiplicando a janela pela sinc
        float32_t val = hd * janela;

        //Coloca o valor correto no vetor
        metade[n] = val;

        //Soma para normalizar o ganho
        soma += (n == M) ? val : (2.0f * val);
    }

    if (soma != 0.0f)
    {
        //Normailzação do ganho para o filtro não alterar a amplitude do sinal
        for (int32_t n = 0; n <= M; n++)
        {
            metade[n] /= soma;
        }
    }
}

/* Inversao espectral na metade simetrica: h_inv[n] = delta[n - M] - h[n] */
static void Inverter_Espectral_Metade(float32_t *metade)
{
    const int32_t M = (NUM_TAPS - 1) / 2;

    for (int32_t n = 0; n < M; n++)
    {
        metade[n] = -metade[n];
    }
    metade[M] = 1.0f - metade[M];
}

/*------------------------------------------------------------------------------
 *
 *      Public functions
 *
 *------------------------------------------------------------------------------*/

void atualizarCoeficientesFIR(TipoFiltro tipo, uint32_t fc1_hz, uint32_t fc2_hz)
{   
    //calculo da metado do número de coeficientes do filtro
    const int32_t M = (NUM_TAPS - 1) / 2;

    //vetor auxiliar para o calculo do passa faixa
    float32_t metade_aux[NUM_MEIO_TAPS];

    //guarda de segurança das frequências
    if (fc1_hz < 200)   fc1_hz = 200;
    if (fc1_hz > 10000) fc1_hz = 10000;
    if (fc2_hz < 200)   fc2_hz = 200;
    if (fc2_hz > 10000) fc2_hz = 10000;

    //faz  a conversão para float
    float32_t f1 = (float32_t)fc1_hz;
    float32_t f2 = (float32_t)fc2_hz;

    //determina qual tipo de filtragem deve ser realizada
    switch (tipo)
    {
        case FILTRO_PASSA_BAIXAS:
            Calcular_Metade_PassaBaixas(f1, TAXA_AMOSTRAGEM_HZ, CoeficientesFiltro);
            break;

        case FILTRO_PASSA_ALTAS:
            Calcular_Metade_PassaBaixas(f1, TAXA_AMOSTRAGEM_HZ, CoeficientesFiltro);
            Inverter_Espectral_Metade(CoeficientesFiltro);
            break;

        case FILTRO_PASSA_FAIXA:
        {
            //proteção para caso as frequencia superior e inferior estejam invertidas
            float32_t f_low  = (f1 < f2) ? f1 : f2;
            float32_t f_high = (f1 < f2) ? f2 : f1;
            float32_t w0 = 2.0f * PI * (0.5f * (f_low + f_high)) / TAXA_AMOSTRAGEM_HZ;
            float32_t ganho_centro = 0.0f;

            //Fazemos o calculo da frequencias do fc_h e do fc_l
            Calcular_Metade_PassaBaixas(f_high, TAXA_AMOSTRAGEM_HZ, CoeficientesFiltro);
            Calcular_Metade_PassaBaixas(f_low, TAXA_AMOSTRAGEM_HZ, metade_aux);

            for (int32_t n = 0; n <= M; n++)
            {
                //subtração da parte alta com a parte baixa
                CoeficientesFiltro[n] -= metade_aux[n];
                ganho_centro += (n == M)
                    ? CoeficientesFiltro[n]
                    : (2.0f * CoeficientesFiltro[n] * cosf(w0 * (float32_t)(n - M))); //ganho na coeficiente central usando a fórmula da resp. em frequencia do FIR na banda passante)
            }

            //proteção caso o usuário escolha f_l próximo de f_h
            if (fabsf(ganho_centro) > 1e-4f)
            {
                for (int32_t n = 0; n <= M; n++)
                {
                    CoeficientesFiltro[n] /= ganho_centro;
                }
            }
            break;
        }

        default:
            Calcular_Metade_PassaBaixas(f1, TAXA_AMOSTRAGEM_HZ, CoeficientesFiltro);
            break;
    }

    /* Copia a metade calculada para a outra metade aproveitando a simetria do FIR */
    for (int32_t n = 0; n < M; n++)
    {
        CoeficientesFiltro[NUM_TAPS - 1 - n] = CoeficientesFiltro[n];
    }

    arm_fir_init_f32(&filtroFIR, NUM_TAPS, CoeficientesFiltro, EstadoFiltro, TAMANHO_BLOCO);
}

void Inicializar_FiltroFIR_DSP(void)
{
    atualizarCoeficientesFIR(FILTRO_PASSA_BAIXAS, 2000, 2000);
}

void filtrarSinal(volatile uint16_t *bloco_de_entrada, uint32_t filtro_ativo)
{
    uint32_t i;
    if (bloco_de_entrada == 0)
    {
        return;
    }

    /* Ping-pong do PWM: escreve no buffer que nao esta sendo lido pela ISR */

    //Esse teste serve para no começo o PWM não começar lendo o bloco que vai começar a ser filtrado
    volatile uint16_t *pOcupado = (pPwmAtivo != 0) ? pPwmAtivo : pPwmProximo;
    //Escreve no buffer o qual o pwm não está lendo
    uint16_t *pDestino = (pOcupado == saidaPWM_A) ? saidaPWM_B : saidaPWM_A;

    for (i = 0; i < TAMANHO_BLOCO; i++)
    {
        entrada_do_filtro[i] = (float32_t)bloco_de_entrada[i] - 2048.0f;
    }

    /* Se o filtro estiver ligado (filtro_ativo == 1), aplica o FIR; senao, bypass */
    if (filtro_ativo == 1)
    {
        arm_fir_f32(&filtroFIR, entrada_do_filtro, saida_do_filtro, TAMANHO_BLOCO);
    }
    else
    {
        for (i = 0; i < TAMANHO_BLOCO; i++)
        {
            saida_do_filtro[i] = entrada_do_filtro[i];
        }
    }

    //preenhce o bloco com os valores calculados e com o offset devolvido para manter a integridade do sinal
    for (i = 0; i < TAMANHO_BLOCO; i++)
    {
        int32_t duty = (int32_t)(((saida_do_filtro[i] + 2048.0f) * 750.0f) / 4095.0f);
        if (duty < 1)   duty = 1;
        if (duty > 748) duty = 748;
        pDestino[i] = (uint16_t)duty;
    }
    
    //atualiza o buffer para a próxima amostra
     pPwmProximo = pDestino;
}
