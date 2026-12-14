# Documentação de Projeto – Parte 2 Design e Estudo da Plataforma

Projeto: Sistema de Filtro Parametrizado  
Autores: Guilherme de Souza Carneiro Garcia e Laura Knoll Garcia de Oliveira

Versão: Nov-2026

# Introdução

O presente documento detalha o estudo da plataforma e as escolhas de design para o Sistema de Filtro Parametrizado  do Projeto Final da disciplina de Sistemas Embarcados. Nele são explicados o estudo que foi feito do hardware e do software para que pudesse ser realizado o design da solução que atendesse aos requisitos do documento 1, o detalhamento do funcionamento da interface humano-máquina, e os planejamentos temporais e de escalonamento que garantem o funcionamento do sistema. 

# Estudo da Plataforma de HW e de SW

## Clock do Sistema e ISR

Aqui usaremos o clock do sistema configurado na sua velocidade máxima de 120 MHz por meio do PLL (Phase-Locked Loop) para obter o máximo de velocidade no cálculo da filtragem, na conversão ADC e DAC e na responsividade da interface IHM. 

Funções de Software que poderão ser úteis:

* SysCtlClockFreqSet (uint32\_t ui32Config, uint32\_t ui32SysClock) Configura o clock do sistema, escolhemos se usaremos o PLL e ajustando a frequência central.   
* IntPrioritySet (uint32\_t ui32Interrupt, uint8\_t ui8Priority) Configura a prioridade de uma interrupção.  
* IntEnable (uint32\_t ui32Interrupt) — usada para habilitar as interrupções específicas no NVIC.  
* IntMasterEnable (void) Habilita interrupções do processador.

## GPIO

Funções para a ativação e configuração das funções especiais dos periféricos que poderão ser usadas na solução:

* GPIOPinTypeGPIOOutput (uint32\_t ui32Port, uint8\_t ui8Pins)  Essa função serve para definir a porta (primeiro parâmetro) e o pino específico (segundo parâmetro) como saída(s).  
* GPIOPinWrite (uint32\_t ui32Port,uint8\_t ui8Pins,uint8\_t ui8Val) Essa função serve para escrever um valor na porta especificada.   
* GPIOPinRead (uint32\_t ui32Port, uint8\_t ui8Pins) Essa função serve para ler o valor da porta especificada.   
* GPIODirModeSet (uint32\_t ui32Port, uint8\_t ui8Pins, uint32\_t ui32PinIO)  Essa função serve para definir um pino como input ou output, fornecemos a porta base, os pinos e o tipo de função nos parâmetros.  
* GPIOPadConfigSet (uint32\_t ui32Port, uint8\_t ui8Pins, uint32\_t ui32Strength, uint32\_t ui32PinType) Essa função serve para configurar as propriedades elétricas do pad do pino, tal como capacidade da corrente e o tipo de resistor pull-up interno da porta GPIO.  
* GPIOPinConfigure (uint32\_t ui32PinConfig) Essa função configura funções alternativas no pino, importante para mudar a configuração para UART.  
* GPIOPinTypeADC (uint32\_t ui32Port, uint8\_t ui8Pins) Essa função serve para configurar a entrada dos pinos do joystick e da entrada de sinal como analógico.  
* GPIOPinTypePWM (uint32\_t ui32Port, uint8\_t ui8Pins) Essa função é usada para configurar o pino referente como saída do módulo PWM.

## Conversor ADC 

O conversor ADC é um periférico que possui a função de converter um sinal analógico para um número digital discreto. O módulo possui resolução de conversão de 12 bits (4096 valores digitais possíveis) e suporta até 20 canais. A placa Tiva possui dois módulos ADC e cada um deles irá desempenhar uma função diferente no escopo do projeto.

ADC0: 	Periférico responsável por ler o valor do sinal analógico vindo do gerador de sinais. 

ADC1: Periférico responsável pelo joystick, explicado mais adiante.

Funções de Software que poderão ser úteis:

* ADCSequenceConfigure (uint32\_t ui32Base, uint32\_t ui32SequenceNum, uint32\_t ui32Trigger, uint32\_t ui32Priority) Configura um sequenciador de amostras para o conversor analógico, indicamos o dispositivo base, o tipo de sequenciador escolhido, o tipo de evento que vai ativar a amostragem e a prioridade do sequenciador.  
* ADCSequenceStepConfigure (uint32\_t ui32Base, uint32\_t ui32SequenceNum, uint32\_t ui32Step, uint32\_t ui32Config) Configure a ordem a qual iremos fazer essa leitura, escolhendo o dispositivo base, os passos que vamos tomar e no final as flags de configuração que determinam como a forma com que serão dados os passos.  
* ADCSequenceEnable (uint32\_t ui32Base, uint32\_t ui32SequenceNum) Habilita a leitura no dispositivo base e o número de sequência.  
* ADCSequenceDisable (uint32\_t ui32Base, uint32\_t ui32SequenceNum)  Previne que a amostra no ADC seja capturado quando é detectado o sequenciamento.  
* ADCSequenceDMAEnable (uint32\_t ui32Base, uint32\_t ui32SequenceNum) Habilita o uDMA para ler a requisição do sequenciador.  
* ADCIntEnableEx (uint32\_t ui32Base, uint32\_t ui32IntFlags) Habilita a fonte de interrupção para o sequenciador do ADC.  
* ADCIntClearEx (uint32\_t ui32Base, uint32\_t ui32IntFlags) Limpa a flag de interrupção para a fonte do ADC.  
* ADCProcessorTrigger (uint32\_t ui32Base, uint32\_t ui32SequenceNum) Ativa o sequenciador para fazer a leitura nos pinos escolhidos.  
* ADCIntStatus (uint32\_t ui32Base, uint32\_t ui32SequenceNum, bool bMasked) Dá o status da leitura, para saber se foram feitas todas as conversões no sequenciador do dispositivo base.  
* ADCSequenceDataGet (uint32\_t ui32Base, uint32\_t ui32SequenceNum, uint32\_t \*pui32Buffer) Faz a captura das amostras pelo sequenciador do dispositivo base, através de um buffer na memória.  
* ADCIntClear (uint32\_t ui32Base, uint32\_t ui32SequenceNum) Limpa o ACK de leitura, para permitir ativar nas leituras.

## Timer

A Tiva dispõe de timers programáveis de uso geral. A placa possui dois módulos de contagem que contêm 16/32 bits, cada bloco possui 2 contadores de 16 bits (Timer A e Timer B) que podem ser configurados para operar de forma independente como timers e contadores de eventos, ou concatenados em um para contar até 32 bits. Eles podem ser configurados em modo periódico e regressivo. 

Funções de Software que poderão ser úteis:

* TimerConfigure (uint32\_t ui32Base, uint32\_t ui32Config) Essa função permite configurar um timer, recebendo como parâmetros a base, um endereço do módulo e um tipo de configuração (one-shot, periódico,etc).  
*  TimerLoadSet (uint32\_t ui32Base, uint32\_t ui32Timer, uint32\_t ui32Value)  Carrega o valor de recarga no registrador de contagem, isso é, o quanto ele vai contar para um módulo de timer base.  
* TimerControlTrigger (uint32\_t ui32Base, uint32\_t ui32Timer, bool bEnable) Usada para habilitar e desabilitar o controle do trigger do ADC.  
* TimerDisable(uint32\_t ui32Base, uint32\_t ui32Timer) Usada para desabilitar um timer antes de usá-lo.  
* TimerEnable (uint32\_t ui32Base, uint32\_t ui32Timer) Dá a partida no temporizador, quando essa função é chamada, o temporizador começa a rodar.  
* TimerIntEnable (uint32\_t ui32Base, uint32\_t ui32IntFlags) Usada para habilitar a interrupção no estouro do timer.  
* TimerIntClear (uint32\_t ui32Base, uint32\_t ui32IntFlags) Usada para limpar o ACK de interrupção do Timer.


## uDMA

Esse dispositivo oferece uma alternativa para tirar uma carga de transferência de dados do processador, permitindo um uso mais eficiente e de disponibilidade de barramento. O controlador uDMA pode fazer transferências entre a memória RAM e os periféricos. Quando configurado em modo Ping-Pong, o hardware consegue alternar entre fazer a conversão e transmitir continuamente dados em um buffer, e a CPU consegue concentrar-se em outras tarefas.

Funções de Software que poderão ser úteis:

* uDMAEnable (void) Ativa o módulo para usar o uDMA.  
* uDMAControlBaseSet (void \*pControlTable) Configura o endereço base para a tabela de estruturas de controle dos canais. Essa tabela reside na memória do sistema e contém informações de  controle de cada canal do uDMA. Essa tabela **precisa** ter um alinhamento de 1024-bytes de memória.  
* uDMAChannelControlSet (uint32\_t ui32ChannelStructIndex, uint32\_t ui32Control) Essa função é usada para controlar os parâmetros da transferência de blocos de dados via uDMA.  
* uDMAChannelTransferSet (uint32\_t ui32ChannelStructIndex, uint32\_t ui32Mode, void \*pvSrcAddr, void \*pvDstAddr, uint32\_t ui32TransferSize) Configura os parâmetros de transferência para a estrutura de controle do uDMA.  
* uDMAChannelEnable (uint32\_t ui32ChannelNum) Ativa o canal do uDMA passado.  
* uDMAChannelDisable (uint32\_t ui32ChannelNum) Desativar o canal do uDMA passado.  
* uDMAChannelModeGet (uint32\_t ui32ChannelStructIndex) Faz a consulta de qual modo de operação está ocorrendo.  
* uDMAChannelAttributeDisable (uint32\_t ui32ChannelNum, uint32\_t ui32Attr) desabilita/limpa atributos anteriores do canal.  
* uDMAChannelAttributeEnable (uint32\_t ui32ChannelNum, uint32\_t ui32Attr) habilita atributos específicos do canal.  

## PWM

A modulação por largura de pulso é uma técnica utilizada para codificar digitalmente níveis de sinais analógicos. O circuito dispõe de contadores de alta resolução para gerar uma onda quadrada, e o ciclo de trabalho (*duty cycle)* da onda para codificar um sinal analógico. A placa Tiva contém um módulo PWM, com quatro blocos geradores de sinal e um de controle, num total de 8 saídas. O bloco de controle determina a polaridade do sinal, e quais são passados aos pinos. Através de suas funcionalidades, conseguimos controlar se os pinos funcionarão de forma independente ou de forma complementar. Para isso, o módulo PWM recebe o clock do sistema e utiliza um contador interno configurado com um valor máximo de recarga.

Funções de Software que poderão ser úteis:

* PWMClockSet (uint32\_t ui32Base, uint32\_t ui32Config): Define o divisor de clock que alimenta o módulo gerador de PWM a partir do clock do sistema.  
* PWMGenConfigure (uint32\_t ui32Base, uint32\_t ui32Gen, uint32\_t ui32Config) Configura o modo de contagem do gerador especificado, como atualização assíncrona ou síncrona.  
* PWMGenPeriodSet (uint32\_t ui32Base, uint32\_t ui32Gen, uint32\_t ui32Period) Carrega o valor máximo do contador, definindo a frequência fixa da portadora.  
* PWMPulseWidthSet (uint32\_t ui32Base, uint32\_t ui32PWMOut, uint32\_t ui32Width)  Escreve o valor da amostra diretamente no registrador de comparação do canal de saída, alterando o ciclo de trabalho.  
* PWMGenEnable (uint32\_t ui32Base, uint32\_t ui32Gen) Liga o gerador PWM.  
* PWMOutputState (uint32\_t ui32Base, uint32\_t ui32PWMOutBits, bool bEnable) Habilita/desabilita a conexão entre o gerador interno do PWM e o pino de GPIO da placa.

## Joystick

A conexão entre o Cortex-M4 e o Joystick não é feita diretamente, pois o analógico transmite um sinal analógico para o pino, proveniente dos resistores internos que fazem a tensão variar conforme o mexemos. Para fazer essa integração, ativamos o conversor A/D presente na Tiva, nesse caso especificamente o ADC1. Como o conversor possui um sequenciador, que é um módulo programável que faz a conversão dos sinais registrados nos pinos da placa de maneira automática, não é preciso reconfigurar nenhum parâmetro no processador. Como o ADC1 é de 12 bits, ele tem 4096 posições para representar todo o espaço que o joystick percorre horizontalmente ou verticalmente, e o meio é aproximadamente no valor 2048\. Para saber se na horizontal ele foi movimentado para a direita ou para a esquerda, consideramos valores maiores que 3000 e menores que 1000 respectivamente, já que ele possui variações de valores mesmo parado e não queremos falsos positivos. 

O botão do analógico Joystick funciona por GPIO, o qual queremos fazer uma leitura de nível que se encontra, ALTO ou BAIXO. A conexão é feita pela placa Tiva, onde é possível configurar o tipo de resistor.

Considerando a seção Conexões, para usar o joystick precisamos configurar a porta E como entrada analógica digital, para que o módulo conversor leia os valores do pino E4 e E3.

Além disso, precisamos configurar a porta C como GPIO digital de entrada, configurando um resistor pull up para o funcionamento correto e não deixando o valor lido pelo processador flutuando, lemos o pino PC6.

Funções de Software que poderão ser úteis aqui, serão apenas funções de GPIO já usadas/listadas anteriormente. 

## Push Buttons

A conexão entre os 2 push buttons disponíveis na BoosterPack e a placa é feita por meio de entrada digital no GPIO onde o botão solto é nível lógico alto e o botão pressionado é nível lógico baixo.   
Considerando a seção Conexões, para usar os push buttons, precisamos configurar a porta L como entrada digital, em especial para ler os pinos L1 e L2.

Funções de Software que poderão ser úteis aqui, serão apenas funções de GPIO já usadas/listadas anteriormente. 

## Display LCD

O módulo display LCD 128x128 da BoosterPack suporta até 20 FPS e se comunica com a placa por meio do protocolo de comunicação SPI. Dessa forma, ele possui um pino de clock para saber quando ler os dados, um pino MOSI para transmitir os dados, um pino chip select que poderia ser usado caso outro dispositivo compartilhasse o mesmo barramento SPI, um pino register select para diferenciar quando são enviados comandos de configuração (0) e quando são enviados os dados que serão desenhados na tela (1), um pino de reset para reiniciar o componente e um pino de backlight para controlar a luz de fundo da tela.  

Para manipular o display LCD usaremos as funções de alto nível do driver do controlador ST7735 adaptado à tela Crystalfontz (128x128) e da biblioteca grlib.lib. 

Funções de Software que poderão ser úteis:

* void Crystalfontz128x128\_Init () Inicializa o display para uso.   
* void Crystalfontz128x128\_SetDrawFrame (uint32\_t x0, uint32\_t y0, uint32\_t x1, uint32\_t y1) Delimita a área de memória do display, o frame buffer.   
* void Crystalfontz128x128\_SetOrientation (uint8\_t orientation) Define a orientação do LCD.  
* void Crystalfontz128x128\_PixelDraw (void \*pvDisplay, int32\_t lX, int32\_t lY, uint32\_t ulValue) Define o pixel especificado com uma determinada cor.  
* static void Crystalfontz128x128\_LineDrawH (void \*pvDisplayData, int32\_t lX1,  int32\_t lX2, int32\_t lY,  uint32\_t ulValue) Desenha uma linha horizontal da extensão do display.  
* static void Crystalfontz128x128\_LineDrawV (void \*pvDisplayData, int32\_t lX1,  int32\_t lY1, int32\_t lY2,  uint32\_t ulValue) Desenha uma linha vertical da extensão do display.  
* static void Crystalfontz128x128\_Flush (void \*pvDisplayData) Limpa quaisquer operações de desenho armazenadas em cache.  
* extern void GrContextInit (tContext \*psContext, const tDisplay \*psDisplay) Inicializa a estrutura de contexto gráfico, associando-a ao display.  
* GrFlush (psContext) Descarrega operações em cache, ou seja atualiza a tela.   
* extern void GrContextFontSet (tContext \*psContext, const tFont \*pFnt) Define a fonte a ser utilizada em escrita de strings.   
* GrContextDpyWidthGet (psContext) Retorna a largura da tela que está sendo utilizada por esse contexto gráfico.   
* GrContextDpyHeightGet (psContext) Retorna a altura da tela que está sendo utilizada por esse contexto gráfico.   
* GrContextForegroundSet (psContext, ui32Value)  Define a cor das letras/primeiro plano.  
* GrContextBackgroundSet (psContext, ui32Value)  Define a cor do fundo das letras a serem escritas.   
* extern void GrLineDrawH (const tContext \*psContext, int32\_t i32X1, int32\_t i32X2, int32\_t i32Y).   
* void GrStringDraw (const tContext \*psContext, const char \*pcString, int32\_t i32Length, int32\_t i32X, int32\_t i32Y, bool bOpaque) Escreve uma string numa posição específica do display.   
* GrStringDrawCentered (psContext, pcString, i32Length, i32X, i32Y, bOpaque) Desenha uma string centralizada em relação às coordenadas X e Y fornecidas. 

## Conexões

Colocaremos na tabela a seguir o nome original da entrada, e onde ela está localizada nos pinos da Tiva, assim como sua função:

| Sinal na BoosterPack MKII | Conector / Pino Físico | Sinal / Pino do TM4C1294 | Função do Sinal no Projeto |
| ----- | ----- | ----- | ----- |
| JOYSTICK, HOR(X) | Conector J1 (pino 2\) | PE4 (AIN9) | Entrada Analógica Eixo X |
| JOYSTICK, SELECT | Conector J1 (pino 5\) | PC6 (GPIO) | Entrada Digital Botão (Pull-Up) |
| JOYSTICK, VER(Y) | Conector J3 (pino 26\) | PE3 (AIN0) | Entrada Analógica Eixo Y |
| BUTTON\_S2 | Conector J4 (pino 32\) | PL2 (GPIO) | Entrada Digital Push Button 2 |
| BUTTON\_S1 | Conector J4 (pino 33\) | PL1 (GPIO) | Entrada Digital Push Button 1 |
| LCD\_SPI\_CLK | Conector J1 (pino 7\) | PD3 (SPI CLK) | Saída SPI clock |
| LCD\_SPI\_CS | Conector J2 (pino 13\) | PN2 (GPIO) | Saída chip select |
| LCD\_SPI\_MOSI | Conector J2 (pino 15\) | PD1 (SPI MOSI) | Saída de dados |
| LCD\_RESET | Conector J2 (pino 17\) | PH3 (GPIO) | Saída reset |
| LCD\_RS\_PIN | Conector J4 (pino 31\)  | PL3 (GPIO) | Saída register select |
| LCD\_BACKLIGHT | Conector J4 (pino 39\) | PF2 (GPIO) | Saída luz de fundo |

## ThreadX

Funções úteis para utilização do ThreadX:

**INICIAIS**  
SysCtlPeripheralEnable (uint32\_t ui32Peripheral) Habilitar o clock no periférico específico.  
SysCtlPeripheralReady (uint32\_t ui32Peripheral) Determina se o periférico está pronto para uso.

tx\_kernel\_enter();  
Coordena a inicialização de várias estruturas de dados internas do ThreadX e, em seguida, chama a função tx\_application\_define(). 

VOID tx\_application\_define(  
     VOID \*first\_unused\_memory);  
Define todos os recursos iniciais da aplicação, incluindo threads, filas, semáforos, mutexes, flags de eventos, pools de memória e temporizadores. 

**MEMORY**  
UINT tx\_byte\_pool\_create(  
    TX\_BYTE\_POOL \*pool\_ptr,  
     CHAR \*name\_ptr,  
     VOID \*pool\_start,  
     ULONG pool\_size);  
Cria um pool de memória de tamanho total fixo, que começa em pool\_start e tem tamanho pool\_size.

UINT tx\_byte\_allocate(  
    TX\_BYTE\_POOL \*pool\_ptr,  
     VOID \*\*block\_ptr,  
     ULONG pool\_size,  
     ULONG wait\_option);  
Aloca blocos de bytes de memória de tamanho variável, e coloca o endereço inicial em block\_ptr do tamanho pool\_size. 

**THREAD**  
UINT tx\_thread\_create(  
    TX\_THREAD \*thread\_ptr,  
    CHAR \*name\_ptr,   
    VOID (\*entry\_function)(ULONG),  
    ULONG entry\_input,   
    VOID \*stack\_start,  
    ULONG stack\_size,   
    UINT priority,  
    UINT preempt\_threshold,   
    ULONG time\_slice,  
    UINT auto\_start);  
Cria uma thread de aplicação que inicia a execução na função de entrada de tarefa especificada, passando onde começa o endereço da sua pilha, o tamanho da pilha, a sua prioridade, o limiar para preempção, quantos ciclos ela deve executar antes que outra com a mesma prioridade possa e se ela deve iniciar automaticamente ou não. 

UINT tx\_thread\_sleep(ULONG timer\_ticks);  
Faz com que a thread que o chama seja suspensa pelo número especificado de pulsos do temporizador.

**QUEUE**  
UINT tx\_queue\_create(  
    TX\_QUEUE \*queue\_ptr,   
    CHAR \*name\_ptr,  
    UINT message\_size,  
    VOID \*queue\_start,   
    ULONG queue\_size);  
Cria uma fila de mensagens que será alocada em queue\_start, com queue\_size e que recebe mensagens de tamanho message\_size. 

UINT tx\_queue\_receive(  
    TX\_QUEUE \*queue\_ptr,  
    VOID \*destination\_ptr,   
    ULONG wait\_option);  
Recupera uma mensagem da fila de mensagens especificada e coloca em destination\_ptr. 

UINT tx\_queue\_send(  
    TX\_QUEUE \*queue\_ptr,  
    VOID \*source\_ptr,   
    ULONG wait\_option);  
Envia uma mensagem de source\_ptr para a fila de mensagens especificada.

**EVENT FLAGS**  
UINT tx\_event\_flags\_create(  
    TX\_EVENT\_FLAGS\_GROUP \*group\_ptr,  
    CHAR \*name\_ptr);  
Cria um grupo de 32 flags de eventos do ThreadX utilizado para sincronização entre interrupções e threads.

UINT tx\_event\_flags\_set(  
    TX\_EVENT\_FLAGS\_GROUP \*group\_ptr,  
    ULONG flags\_to\_set,  
    UINT set\_option);  
Seta (ou limpa, conforme set\_option) as flags de eventos especificadas no grupo, podendo ser chamada a partir de uma ISR para acordar threads suspensas.

UINT tx\_event\_flags\_get(  
    TX\_EVENT\_FLAGS\_GROUP \*group\_ptr,  
    ULONG requested\_flags,  
    UINT get\_option,  
    ULONG \*actual\_flags\_ptr,  
    ULONG wait\_option);  
Suspende a thread (quando usada com TX\_WAIT\_FOREVER) até que as flags de eventos solicitadas sejam setadas, consumindo-as de acordo com get\_option (por exemplo, TX\_OR\_CLEAR).

## Funções de Filtragem

1) Como funcionam as funções de filtro do CMSIS-DSP ?

As funções de filtro foram projetadas para processamento em bloco (um vetor de sinal amostrado), essa forma foi escolhida para aproveitar o fato de que é comum usar um conversor ADC que transfira grupos de amostra por DMA, ao invés de fazer a transferência amostra por amostra. Isso resulta em menos overhead de chamadas de função e trocas de contexto para cada amostra e melhor aproveitamento dos coeficientes e acumuladores das unidades de ponto flutuante do sistema (FPU), o que causa menos acessos à memória.

Além disso, as funções de filtro possuem preservação de memória, já que para calcular as primeiras amostras de saída de um novo bloco, ela depende das últimas amostras processadas no bloco anterior. Sem essa memória, surgiram descontinuidades nas fronteiras que separam as amostras de cada bloco.

Explicando sobre o processo de instanciação, inicialização e execução:

**Estrutura da instância:** É uma struct que encapsula as informações do filtro como ordem, um ponteiro para o vetor de coeficientes do filtro (*taps)* e outro para o vetor de estado para a preservação de memória. Como cada instância guarda suas próprias informações, é possível instanciar vários filtros.

**Função de inicialização:** Ela deve ser executada antes de qualquer filtragem, ela valida ponteiros, a estrutura de instância e zera o vetor de estados para garantir que o filtro inicie sem informações antigas na memória.

**Função de processamento**: Essa é a função que efetivamente faz a filtragem do sinal para cada novo bloco de dados. A função lê esses blocos e aplica a equação correspondente a cada tipo de filtro, escrevendo o resultado num bloco de saída. Por fim, atualiza o seu estado interno para as amostras do próximo bloco.

Escolher a função depende de alguns fatores como:

**Ponto flutuante(\_f32)**: Algumas funções da biblioteca funcionam com o tipo float32\_t (32 bits). Em processadores com unidade de ponto flutuante em hardware (FPU) como o caso da Tiva utilizada aqui, essas funções conseguem usar os registradores dedicados da FPU e instruções de multiplicação e acumulação para entregar maior qualidade.

**Ponto fixo(\_q31, \_q15, \_q7)**: Utiliza inteiros fracionários com  sinal, são otimizados por meio de instruções SIMD/DSP, sendo mais indicado para microcontroladores sem FPU ou com severa restrição de memória. 

Na biblioteca CMSIS-DSP estão disponíveis na seção de funções de filtragem as seguintes funções:

* Filtros FIR (arm\_fir\_): Implementação dos filtros de resposta finita em ponto fixo e flutuante, alguns com diferentes funcionalidades como filtro para síntese de voz, cancelamento de eco e filtragem de ondas.  
* Filtros IIR: Implementação de filtros de resposta infinita usando filtros de segunda ordem.  
* Filtros Adaptativos e Estimação: Filtros que ajustam os próprios coeficientes em tempo real a partir de um sinal de erro como o LMS/NLMS e de equações de autocorrelação e predição linear.  
* Operações de convolução/correlação.

A escolha feita para o projeto foi a função de filtro FIR arm\_fir\_f32 pelos seguintes motivos:

+ Uso da FPU em hardware pela placa Tiva: a placa possui um processador Cortex-M4 com unidade de ponto flutuante de precisão simples e instruções MAC. A versão de \_f32 consegue usufruir diretamente dessas características.  
+ Fase linear e preservação da forma de onda: Por causa dos coeficientes simétricos, o filtro FIR apresenta fase linear na banda passante, garantindo atraso de grupo constante para todas as componentes de frequência. Em sinais compostos ou não senoidais, isso preserva a forma de onda original sem desvios de fase não-linear.  
+ Estabilidade na parametrização em tempo real: Como o sistema permite que o usuário altere a frequência de corte $f_c$ para FPB e FPA, e a frequência de corte inferior e superior para o filtro Passa Faixas, o filtro FIR oferece estabilidade garantida em qualquer transição de coeficientes, sem risco de alguma oscilação transitória associada a polos de realimentação.

Além disso, como a taxa de amostragem é fixa e os coeficientes são densos, dispensamos funções como FIR Decimator/Interpolator e Sparse. Como vamos aplicar um tipo específico de filtragem (passa baixas,altas e passa faixas/parametrizável) descartamos filtros que servem para outros propósitos como o LMS/NLMS, Levinson-Durbin, Convolução e Correlação, e embora o filtro IIR consuma menos ciclos, a frequência de 120 MHz do Cortex-M4 permite fazer mais cálculos para entregar um sinal com maior fidelidade sem prejudicar a amostragem do ADC e o processamento do sinal.

**EXPERIMENTOS**

Para verificar o desempenho dos filtros escolhidos, foram feitos alguns testes com a biblioteca executando um código auxiliar na placa Tiva com alguns sinais gerados sinteticamente. Para isso foi gerado um sinal contínuo com 300 amostras utilizando a função arm\_sin\_f32 da biblioteca arm\_math.h com 101 taps (janela de Hamming e recálculo dinâmico dos coeficientes), que entregam a atenuação desejada, dividido em 3 blocos consecutivos de 100 amostras e frequência de amostragem de 32 kHz, plotando o resultado final das últimas 100 amostras (terceiro bloco) para observar a resposta do filtro sem a parte de transição.

**1. Filtro Passa-Baixas (FPB)**

Os resultados de um experimento com uma frequência de corte de $f_c = 2000$ Hz analisando 3 tipos de sinais são:

Exp 1: Senoide pura de 500 Hz e amplitude de 1 (1000 mV).

$x_1(t) = \sin(2\pi \cdot 500t)$ 

Exp 2: Senoide pura de 6000 Hz e amplitude de 1 (1000 mV).

$x_2(t) = \sin(2\pi \cdot 6000t)$ 

Exp 3: Sinal Composto pela soma dos experimentos 1 e 2 .

$x_3(t) = \sin(2\pi \cdot 500t) + 0{,}5\sin(2\pi \cdot 6000t)$   

![formas_de_onda_FPB_101taps.png](formas_de_onda_FPB_101taps.png)  
Figura 1a \- Experimentos de filtragem Passa-Baixas (FPB)

Como podemos observar nos gráficos, para o experimento 1, a senoide de 500 Hz manteve sua amplitude intacta, apenas com uma defasagem natural do filtro. No experimento 2 temos um sinal com um frequência 6000 Hz que teve sua faixa de frequência totalmente atenuada. Por fim, no experrimento 3 temos um sinal composto pelas duas frequências dos experimentos anteriores, com a frequência mais alta de 6000 Hz totalmente atenuada, mantendo a componente de 500 Hz defasada, mostrando que o filtro cumpre seu papel com a atenuação desejada.

**2. Filtro Passa-Altas (FPA)**

Os mesmos 3 sinais ($x_1$, $x_2$ e $x_3$) foram aplicados ao Filtro Passa-Altas com frequência de corte $f_c = 2000$ Hz, correspondendo aos experimentos 4 (500 Hz), 5 (6000 Hz) e 6 (500 Hz + 6000 Hz):

![formas_de_onda_FPA_101taps.png](formas_de_onda_FPA_101taps.png)  
Figura 1b \- Experimentos de filtragem Passa-Altas (FPA)

Nos gráficos do FPA observa-se o comportamento complementar ao FPB: no experimento 4, a senoide de 500 Hz foi totalmente atenuada; no experimento 5, a senoide de 6000 Hz manteve sua amplitude (~1000 mV); e no experimento 6, a componente de 500 Hz foi removida do sinal composto, preservando apenas a componente de 6000 Hz com sua amplitude original de 0,5 (~500 mV).

**3. Filtro Passa-Faixa (FPF)**

Para validar o Filtro Passa-Faixa com banda passante de $f_{c1} = 2000$ Hz a $f_{c2} = 5000$ Hz, foi gerado um sinal composto por 3 frequências (500 Hz abaixo da banda, 3500 Hz dentro da banda e 8000 Hz acima da banda):

$x_7(t) = 0{,}5\sin(2\pi \cdot 500t) + \sin(2\pi \cdot 3500t) + 0{,}5\sin(2\pi \cdot 8000t)$   

![formas_de_onda_FPF_101taps.png](formas_de_onda_FPF_101taps.png)  
Figura 1c \- Experimentos de filtragem Passa-Faixa (FPF)

Como esperado, as componentes fora da banda passante (500 Hz e 8000 Hz) foram rejeitadas, isolando na saída a senoide de 3500 Hz com amplitude preservada (~1000 mV).

**Tempo de Execução, Recálculo de Coeficientes e Tamanho do Bloco de Amostras:**

Usando o registrador contador de ciclos nas rodagens do experimento, a execução da função arm\_fir\_f32 com 101 taps e 1 bloco de 100 amostras levou aproximadamente 0,863 ms (103679 ciclos) para concluir o processamento do bloco nos três tipos de filtro (FPB, FPA e FPF).

Para o recálculo dinâmico dos 101 coeficientes (calculando metade dos taps e copiando por simetria), os tempos medidos foram:

* Passa-Baixas (FPB): 24782 ciclos (~206 $\mu\text{s}$).
* Passa-Altas (FPA): 24500 ciclos (~204 $\mu\text{s}$).
* Passa-Faixa (FPF): 60528 ciclos (~504 $\mu\text{s}$).


**Filtro RC Externo**

Para avaliar o filtro RC externo ($R = 1{,}3\,\text{k}\Omega$ e $C = 10\,\text{nF}$, resultando em frequência de corte $f_c \approx 12\,\text{kHz}$), fizemos uma simulação do circuito através do módulo Simulink, presente no software MATLAB, que permite a construção em blocos de circuitos elétricos (Figura 2). Além disso, foi usado o aplicativo *Model Linearizer* para a construção do gráfico de Bode, apresentado na Figura 3.

![Circuito_Simulink_FPB_Externo.png](Circuito_Simulink_FPB_Externo.png)  
Figura 2 \- Circuito do filtro RC passa-baixas externo simulado no Simulink

![bode_filtro_embarcados.png](bode_filtro_embarcados.png)  
Figura 3 \- Diagrama de Bode do filtro RC passa-baixas externo ($f_c \approx 12\,\text{kHz}$)

Como podemos perceber, o circuito atinge aproximadamente $-3\,\text{dB}$ ($-2{,}92\,\text{dB}$) na frequência de corte de $12\,\text{kHz}$ desejada para o projeto.

## Perguntas

1. É possível comandar o início de cada conversão do ADC a partir de um timer  
   de hardware? Qual o benefício?

Sim, é possível configurar um timer via hardware diretamente através de uma linha física interna no microcontrolador, esse é um dos recursos oferecidos na Tiva que serve para coordenar tarefas periódicas. O benefício de fazer isso via hardware é que o timer funciona de maneira determinística, garantindo uma taxa de amostragem constante sem depender da latência do software. Além disso, o timer dedicado exonera a responsabilidade do processador de ter que ficar contando esse tempo, o que consequentemente gera menos trocas de contexto, basta que o timer avise o processador quando ele precisa atender alguma solicitação causada por esse evento.

2. Terminada uma conversão, o ADC consegue “avisar” que tem dado para ser  
   lido? Como?

Sim. Assim como o timer, o ADC consegue avisar que sua conversão foi concluída quando o sequenciador termina, ele avisa que há dados prontos na FIFO por meio de uma flag de fim de conversão. Esse aviso pode ser tratado via uma interrupção ou uma requisição para o controlador do uDMA. No caso deste projeto, a sinalização do ADC aciona o uDMA em segundo plano para transferir cada amostra para um buffer na memória RAM, gerando uma interrupção para o processador apenas quando o bloco completo de dados é preenchido.

# Detalhamento da IHM

A Figura 4 apresenta uma das telas do sistema Filtro Parametrizado, a tela de parametrização em três momentos diferente. Essa tela tem como função permitir a entrada de parâmetros específicos (do filtro indicado na parte superior) por parte do usuário. Nela existem 4 entradas de dados: 

1. B1: Corresponde ao botão da BoosterPack denominado S1. Esse botão é responsável por ligar ou desligar a filtragem, alterando se o usuário espera ver a entrada filtrada ou não na saída. (Não inicia a filtragem!!)
2. JOY: Corresponde ao joystick da BoosterPack e é responsável por mudar a frequência de corte do sistema. Como indicado pelas setas \<\< \>\> no valor da frequência atual, o usuário pode movimentar o dispositivo para a direita para aumentar em 100 Hz a frequência e para a esquerda para diminuir em 100 Hz a frequência.
3. BJOY: Corresponde ao botão do Joystick da BoosterPack e é responsável por mudar o tipo de filtro que é aplicado. Diferente dos outros, esse botão leva o usuário para uma segunda tela, que é apresentada na Figura 5. 
4. B2: Corresponde ao botão da BoosterPack denominado S2. Esse botão é responsável por confirmar os parâmetros atuais na imagem, e começar o processamento. Quando o sistema está pausado, o texto em B2 é “confirmar”. Imediatamente depois de apertar o botão B2 o seu texto é substituído por “Aplicando parâmetros” e em 2 segundos vai para "editar" enquanto o filtro está funcionando, para que o usuário possa escolher reconfigurar o filtro novamente.
   
![pb.png](pb.png) 

Figura 4 \- Interface Passa Baixas e Passa Altas

Na Figura 5, vemos a segunda tela do sistema, a qual é responsável por escolher o tipo de filtro entre passa baixas, passa altas e passa faixa. Nessa tela temos 2 entradas de dados:

1. JOY: Aqui o Joystick deve ser movimentado para cima e para baixo para alternar entre os três tipos.
2. BJOY : Quando o usuário estiver com o filtro desejado selecionado, ele deve apertar o botão do joystick, que selecionará o filtro e o levará novamente para a tela de parametrização do filtro correspondente.

![seleciona.png](seleciona.png)

Figura 5 \- Interface de seleção de tipo

Para o filtro passa altas, a interface é idêntica a do filtro passa baixas, mudando apenas o título e o significado da frequência de corte. Já o filtro passa faixa possui a particularidade de ter duas frequências a serem escolhidas, então o usuário deve mexendo o joystick para cima e para baixa escolher se quer mudar a frequência de corte superior ou inferior e mexendo para a direita ou para a esquerda mudar o valor da frequência selecionada, como mostrado na Figura 6.  

![pf.png](pf.png) 

Figura 6 \- Interface Passa Faixa

É indicado o sentido que o usuário deve movimentar o joystick por setas \< \> para movimentação horizontal ou \^\v para movimentação vertical. O valor atual é representado por uma cor amarela, para que quando existir mais de uma variável parametrizável, ele saiba o que está modificando a cada momento. Quando a frequência chega no seu valor limite, o símbolo deixa de ser \<\< \>\> para ser \[ 200 \>\> ou \<\< 10000 \]  indicando que o limite foi alcançado. O passo de 100Hz não é indicado na interface por falta de espaço útil na tela. 

# Diagrama UML e Projeto (design) da solução

![diagrama_componentes.png](diagrama_componentes.png)

Figura 7 \- Diagrama de componentes do sistema  

![sequencia1.png](sequencia1.png)

Figura 8 \- Diagrama de sequência parte 1  

![sequencia2.jpeg](sequencia2.png)

Figura 9 \- Diagrama de sequência parte 2  

![sequencia3.jpeg](sequencia3.png)

Figura 10 \- Diagrama de sequência parte 3

Agora, descreveremos o planejamento da solução, representado nos diagramas de componentes e de sequência.

## HARDWARE EXTERNO

Os dispositivos de hardware externos com os quais o usuário interage diretamente na nossa solução são o joystick, os botões B1 e B2 e a tela.

O **joystick** permite selecionar a frequência de corte do filtro e o tipo do filtro, tornando o sistema parametrizável e atendendo a um dos requisitos estabelecidos. O **botão B1** permite escolher entre visualizar o sinal de entrada puro ou o sinal após a filtragem, o **botão do Joystick** permite entrar na tela para trocar o tipo de filtro e confirmar a escolha, enquanto o **botão B2** é utilizado para confirmar a configuração selecionada na tela de paramatrização e iniciar/pausar o processo de filtragem. Por fim, a **tela** apresenta informações sobre o funcionamento do sistema, permitindo que o usuário acompanhe o processo e compreenda os resultados obtidos.

## BUFFERS

O nosso sistema possui quatro buffers. Dois deles localizados mais no início do sistema chamados **buffer\_principal** e **buffer\_alternativo** e dois localizados mais na saída, chamados **saidaPWM\_A** e **saidaPWM\_B**. Os quatro possuem 100 posições, cada uma um int de 16 bits. 

## THREADS

Para a nossa solução faremos o uso de 3 threads como requisitado para as 3 atividades que ocorrem “simultaneamente”. 

* **Thread\_In\_IHM**: Thread dos botões/joystick. Essa thread é responsável por monitorar continuamente em polling o estado dos botões e do joystick e quando um botão for apertado ou o joystick movimentado para um valor \> 3000 ou \< 1000 ela deve enviar essa informação para as demais threads interessadas por meio de mensagens nas filas que serão explicadas mais adiante. O polling é feito a cada 200ms para que quando o usuário mexer no joystick, a mudança de 100 Hz na frequência possa ser acompanhada a olho nu, e não uma pequena movimentação aumentar o valor em 1000 Hz de uma única vez por exemplo. Sua prioridade é 2\.   
* **Thread\_Filtro**: Thread do filtro. Essa thread é responsável por ler os dados de entrada do buffer onde eles estiverem armazenados e de acordo com a informação que receber na fila enviada pela Thread\_In\_IHM ou enviar os dados sem mudança para o buffer de saída disponível ou filtrar os dados com a frequência especificada e depois enviá-los para o buffer disponível. Sua prioridade é 1\.  
* **Thread\_Tela**: Thread da tela. Essa thread é responsável por inserir os dados padrão na interface e ficar recebendo informações da Thread\_In\_IHM. A cada mensagem recebida do estado do filtro, da frequência de corte ou da troca de tela pela Thread\_In\_IHM ela faz as mudanças na tela para informar o usuário sobre as suas ações. Sua prioridade é 3\.

## COMUNICAÇÃO INTER-THREAD

A comunicação entre a Thread\_In\_IHM e Thread\_Tela é feita por meio de uma fila de mensagens chamada **fila 0**, onde cada mensagem é uma struct, que tem como campos um ULONG que deve receber unicamente um dos seguintes valores : ‘ALTERA\_FREQ’, ‘ALTERA\_FILTRO’, ‘ALTERA\_ESTADO’ ou ‘ALTERA\_CONFIRMA’, o valor da(s) frequência(s) de corte, um valor indicando o tipo do filtro (PB, PA, PF), um valor indicando se o filtro deve ser ativado ou não e um valor indicando se ocorreu a confirmação dos parâmetros. A fila possui capacidade máxima de 25 mensagens. 

Sempre que ocorre uma movimentação relevante do joystick, pressionamento do botão 1, 2 ou do botão do joystick, a Thread\_In\_IHM envia uma mensagem para a Thread\_Tela de forma bloqueante (\<\<B\_send\>\>, com o parâmetro TX\_WAIT\_FOREVER), o que na prática não trava a thread já que a fila comporta 25 mensagens e o envio ocorre no ritmo de 200 ms do polling, sendo consumido muito antes de encher. A Thread\_Tela por sua vez, fica bloqueada esperando as mensagens da fila 0 pelo parâmetro TX\_WAIT\_FOREVER (\<\<B\_receive\>\>), e quando ela recebe uma mensagem por exemplo de ‘ALTERA\_FREQ’, ela atualiza na tela o valor recebido como sendo da nova frequência. 
   
A comunicação entre a Thread\_In\_IHM e Thread\_Filtro é feita também por meio de uma fila, a **fila 1**, usando a mesma estrutura de mensagem e envio bloqueante (\<\<B\_send\>\>). No entanto diferente da Thread\_Tela que fica bloqueada esperando pela mensagem, a Thread\_Filtro depois do primeiro start precisa continuar processando o sinal que está chegando até que o usuário decida reconfigurar os parâmetros, então a cada iteração do loop while a Thread\_Filtro consulta se há alguma mensagem na fila com o parâmetro TX\_NO\_WAIT (\<\<NB\_receive\>\>). A Thread\_In\_IHM só envia uma mensagem para a Thread\_Filtro quando ocorre o pressionamento do botão 2 e o usuário quer mudar os parâmetros ou acabou de mudar. Se houver essa mensagem, ou ela pausa a sua execução ou atualiza os coeficientes do filtro e começa a filtrar os dados. 

Apesar da Thread\_Filtro não ficar bloqueada esperando a mensagem da fila 1, durante a execução ela passa um tempo considerável bloqueada esperando a **flag acorda**, representada na Figura 7 e na Figura 9. Essa flag é implementada com o recurso de Event Flags do ThreadX, onde a Thread\_Filtro fica suspensa esperando com o parâmetro TX\_WAIT\_FOREVER (liberando o processador para as outras threads) até que a ISR\_ADC0 sete essa flag ao completar um bloco de 100 amostras. 

## TIMER

Na nossa solução faremos o uso do TIMER0A para sincronizar 1 evento à frequência de amostragem estabelecida. Ele foi configurado para contar 3.750 ciclos do clock da placa, que opera a 120 MHz. Dessa forma, ele gera 32.000 eventos por segundo, correspondendo à frequência de 32 kHz pretendida. 

A cada vez que ele conta, é ativada a conversão analógica-digital, avisando por meio de um gatilho de hardware o ADC0 que nesse momento ele deve amostrar a entrada do sinal de onda que está recebendo, como indicado na Figura 8\. Isso garante que não haja latência de software como foi explicado na pergunta 1\.  

Isso faz com que esse evento aconteça sempre na taxa de amostragem, o que é bastante importante para a temporização do sistema. 

## ADCs

Na nossa solução, fazemos o uso dos dois ADCs disponíveis na placa. Como a função do ADC é converter um sinal analógico para números digitais discretos, eles são usados nas duas entradas no sistema que vem do “mundo analógico”. 

O **ADC0** é usado para converter o sinal da onda de entrada, que vem do gerador de sinais, para um sinal discreto que possa ser utilizado no sistema. Ele foi configurado para receber o sinal do pino PK0, canal 16 (AIN16) e sequenciador SS3, já que ele permite uma única conversão que é o que precisamos. E ele possui o TIMER0A como fonte de disparo como comentado anteriormente. O ADC0 armazena o resultado digital de cada amostra na sua FIFO e foi configurado para fazer uma DMA\_req, que fará com que o uDMA consuma esse dado antes da próxima amostra ser amostrada. Possui também configurada a interrupção que executa a função ADC0SS3\_Handler, a qual será explicada mais adiante. Seu funcionamento é ilustrado na Figura 8\. 

 O **ADC1** por outro lado é usado para converter o sinal dos movimentos do Joystick para um sinal discreto que possa ser interpretado pelo sistema. Ele foi configurado para receber os sinais no pino E3 e E4, canal 9 (AIN9) para o eixo x e canal 0 (AIN0) para o eixo y e sequenciador SS1 já que são feitas 2 conversões e ele aceita até 4\. Diferente do ADC0 que é disparado pelo timer, o ADC1 é disparado pelo processador. 

## INTERRUPT SERVICE ROUTINE

Na nossa solução temos o uso de duas interrupções, ISR\_ADC0 e ISR\_PWM.

**ISR\_ADC0**: Essa interrupção é executada a cada 100 amostras amostradas na entrada e guardadas ou no buffer\_principal ou no buffer\_alternativo. Ela executa a função ADC0SS3\_Handler que é responsável por setar a flag "acorda" como mostrado na Figura 9\. Quem está bloqueada esperando por essa flag é a Thread\_Filtro, portanto a cada vez que um dos buffers é preenchido com 100 amostras, a interrupção avisa a Thread\_Filtro que ela pode executar, lendo o buffer que foi preenchido.  

**ISR\_PWM**: Essa interrupção é gerada cada vez que o contador do PWM0 completa um ciclo, ou seja, na frequência definida de 64 kHz (executando a função PWM0_Handler a cada 1.875 ciclos do clock de 120 MHz), e sua função é atualizar o ciclo de trabalho na borda do pulso para reconstruir a onda filtrada. Para manter o sincronismo após o início da amostragem, a ISR alterna um contador divisor a 64 kHz e, a cada 2 contagens (64 kHz / 2 = 32 kHz), lê a próxima amostra do buffer ativo (saidaPWM_A ou saidaPWM_B) e atualiza o PWM, trocando para o próximo buffer pronto apenas ao final das 100 amostras do bloco (200 interrupções, como mostrado na Figura 10). Dessa forma, o PWM reproduz o bloco já processado enquanto o ADC0 com o uDMA transfere novas amostras e a Thread_Filtro filtra o bloco seguinte.

## uDMA

Como a função do uDMA é transferir dados de um lugar para outro sem ocupar a CPU, na nossa solução ele é responsável por ler a FIFO do ADC0 e transferir automaticamente essa amostra para uma posição na memória RAM, mais conhecida como buffer. Como configuramos o uDMA para funcionar em modo Ping-Pong, ele inicia seus trabalhos transferindo 100 amostras para o buffer\_principal, após isso ele marca esse buffer como cheio (o que informa o ADC0 que é o momento  da interrupção ISR\_ADC0) e começa a preencher o buffer\_alternativo com mais 100 amostras. Quando o buffer\_alternativo está cheio (interrupção novamente), ele volta a preencher o buffer\_principal, porque nesse momento o processador já usou os dados que estavam nele, como é explicado no planejamento temporal. Isso se repete durante todo o funcionamento do sistema. Ele é essencial para que o processador possa se concentrar em processar o sinal, porque se não, a cada amostra seria necessário gerar uma interrupção para que o processador recebesse esse dado e fizesse a transferência para o buffer. 

## PWM

O PWM é responsável por converter os valores digitais das amostras processadas em um sinal de saída cuja tensão média representa esses valores, encerrando a nossa solução. O PWM0 é responsável por manter o sinal de saída, configurado no pino PK4, em nível alto durante o intervalo determinado pelo *duty cycle* e em nível baixo durante o restante do período. O valor do *duty cycle* é atualizado periodicamente pela ISR\_PWM, que lê os valores armazenados no buffer de saída e os utiliza para configurar a largura dos pulsos, como comentado anteriormente. Ele é uma parte do DAC, que é complementada pelo filtro passa baixas externo que será colocado na saída

# Planejamento temporal

Para que a forma de onda que sairá do nosso sistema e será observada no osciloscópio apareça da forma mais correta possível, é imprescindível que a entrada seja amostrada a uma taxa fixa e a saída possa ser reproduzida na mesma taxa, sem lacunas nem sobrescrita de amostras que ainda não foram processadas.

Base do tempo: Toda a dinâmica temporal do sistema é governada pela frequência de amostragem de $f_s = 32\,\text{kHz}$.

Alguns parâmetros de tempo do sistema:

Período de amostragem: $T_s = 1/f_s = 31{,}25\,\mu\text{s}$.

Período da interrupção do PWM: $T_{\text{pwm}} = 1/64\,\text{kHz} = 15{,}625\,\mu\text{s}$ (atualiza a amostra a cada 2 ciclos, a $31{,}25\,\mu\text{s}$).

Tamanho do bloco: $N_b = 100$ amostras.

Período de coleta do bloco: $T_b = N_b \cdot T_s = 3{,}125\,\text{ms}$.

Período de varredura da IHM e intervalo mínimo de atualização da tela: $T_{\text{IHM}} = 200\,\text{ms}$.

O período do bloco $T_b$ define **o prazo máximo** de processamento: cada bloco de 100 amostras precisa ser filtrado e convertido para a saída antes que o próximo bloco termine de ser capturado.

**Como garantir a taxa correta e evitar perdas de dados**

1. Amostragem disparada por hardware: O TIMER0A dispara diretamente cada conversão do ADC0 a cada $31{,}25\,\mu\text{s}$ por meio do gatilho de hardware disponível no conversor. Isso torna a cadência de entrada de dados invulnerável a atrasos de software ou trocas de contexto do RTOS.  
2. uDMA em modo *Ping-Pong*: Ao invés de causar uma interrupção via CPU, o uDMA faz o armazenamento dos dados de entrada e concede à CPU uma janela de 3,125 ms para processar o bloco atual.  
3. Processamento por blocos e buffer duplo do PWM: Enquanto a interrupção do PWM0 atualiza o ciclo de trabalho amostra por amostra lendo um bloco já pronto (saidaPWM\_A e saidaPWM\_B), a Thread\_Filtro escreve no outro buffer, além de que a própria função de filtro tem memória e preserva os últimos estado do filtro, garantindo continuidade da onda na saída.

**Sequência dos Eventos**

Temos dois períodos importantes

A cada amostragem $T_s = 31{,}25\,\mu\text{s}$:

1. O TIMER0A gera o gatilho de conversão do ADC0.  
2.  Ao término da conversão A/D, o controlador do uDMA transfere o valor de 12 bits para o buffer de entrada (principal ou alternativo) sem o uso da CPU.  
3. A cada duas execuções da ISR do PWM0 (que dispara a 64 kHz, a cada $15{,}625\,\mu\text{s}$), a CPU atualiza o ciclo de trabalho do módulo PWM, mantendo a taxa na saída sincronizada com os 32 kHz.

A cada bloco $T_b = 3{,}125\,\text{ms}$:

1. O uDMA completa as 100 amostras no buffer da entrada atual, chaveia em hardware para outro buffer e dispara a execução da função ADC0SS3\_Handler.  
2. A função ADC0SS3\_Handler registra qual buffer ficou pronto, rearma o descritor do Ping-Pong que acabou de encerrar e seta a flag.  
3. A Thread\_Filtro sai do estado bloqueado, verifica na fila1 se ocorreu a solicitação para pausar a execução após ação do botão B2, executa o filtro FIR (ou deixa o sinal passar) e escreve no buffer de saída.  
4. Finalizado o bloco, a Thread\_Filtro volta a esperar pela flag, deixando a CPU livre para interagir com a IHM na Thread\_In\_IHM e Thread\_Tela até o término do bloco.


**Atualização da frequência de corte: Número de Taps:**

Optou-se por 101 taps para ter um equilíbrio do uso do processador. O custo de $\approx 0{,}863\,\text{ms}$ ocupa apenas cerca de 27,6% do orçamento de 3,125 ms por bloco, e o resto fica para interação com o usuário e atualização do duty cycle. Como a atualização da frequência de corte implica um novo formato para a forma de onda, seu tempo de cálculo não considera a chegada de novos blocos, assim o sistema pode levar o tempo necessário para fazer os calculos do filtro sem depender de novos sinais, e como vimos nos experimentos, o tempo máximo para recalcular os coeficientes (taps) do filtro é no máximo (passa faixas) é de 504us, que para o usuário final é imperceptível.

**Orçamento de tempo** 

Considerando então os fatos acima, podemos estabelecer um orçamento de tempo a partir das medidas já conhecidas e traçar um limite de tempo para que cada ação no sistema consiga desempenhar seu papel:

* Orçamento Total disponível: $T_b = 3{,}125\,\text{ms}$.  
* Captura das 100 amostras (ADC0 + uDMA): é feito por hardware, então não gasta nenhuma parcela de tempo do processador.  
* Filtragem FIR(101 taps): Consome aproximadamente 0,863 ms, medidos nos testes do filtro.

Com isso temos uma margem de tempo total de $3{,}125 - 0{,}863 = 2{,}262\,\text{ms}$ para comportar as demais atividades necessárias para as outras tarefas. Considerando que temos a parte mais pesada de processamento já calculada, ficamos com uma margem otimista de 72,4% de tempo para realizar as seguintes tarefas, que são simples:

* 200 execuções curtas da ISR PWM0\_Handler para atualizar o duty cycle que acontecem a 64 kHz (~0,325 $\mu\text{s}$ cada, totalizando ~65 $\mu\text{s}$ por bloco).  
* 1 execução do bloco na função ADC0SS3\_Handler (~0,933 $\mu\text{s}$ para identificar o buffer, rearmar o descritor Ping-Pong e setar a flag).  
* A conversão de deslocamento DC e escala do bloco de 100 amostras na Thread\_Filtro (estimada com folga em ~50 $\mu\text{s}$).   
* Overhead de escalonamento do RTOS e execução das fatias de tempo para a Thread\_In\_IHM e Thread\_Tela (acionadas a cada 200 ms).  
* A atualização pontual do vetor dos coeficientes do filtro selecionado ou a mudança do tipo de filtro (até 504 $\mu\text{s}$ no pior caso do Passa-Faixa, totalizando 1,417 ms no bloco mais pesado da Thread\_Filtro).

**Conclusão:** Mostramos principalmente que é possível montar o sistema de forma a sincronizar as informações de entrada com a filtrada na saída com a ajuda dos buffers auxiliares, do uso do uDMA em Ping-Pong e do uso de buffers auxiliares na escrita do PWM, tudo isso coordenado pelo TIMER0A. Um diagrama de tempo abaixo mostra isso aliado às margens de orçamento de tempo disponíveis para cada tarefa.

**Diagrama de tempo**

O diagrama de tempo da Figura 11 (na notação de Gantt vista em aula) exemplifica a dinâmica descrita ao longo de três blocos consecutivos. Nele, a PWM0\_Handler dispara periodicamente enquanto a ADC0SS3\_Handler acorda a Thread\_Filtro pela flag acorda a cada 3,125 ms (ilustrando no primeiro bloco o pior caso de 1,417 ms com recálculo de coeficientes e, nos seguintes, o regime normal de 0,913 ms). Ao concluir cada bloco, a Thread\_Filtro volta ao estado suspenso aguardando a próxima flag (trechos em branco, assim como o sono da Thread\_In\_IHM e a espera da fila 0 na Thread\_Tela), liberando a CPU para a troca de contexto e o fatiamento das demais threads.

![diagrama_escalonamento_contexto.png](diagrama_escalonamento_contexto.png)  
Figura 11 \- Planejamento temporal - diagrama de tempo

# Planejamento de Escalonamento

Definidos os prazos para as temporizações da seção de planejamento temporal, destacando a necessidade de conclusão da filtragem de cada bloco dentro da janela de $T_b = 3{,}125\\text{ms}$ e atualizar o PWM sem atraso a cada $T_s = 31{,}25\\mu\text{s}$, o escalonamento das threads via ThreadX e a configuração de hierarquia de interrupção no NVIC servem para garantir o cumprimento desses prazos. Para isso, faremos da seguinte forma:

Thread\_Filtro (prioridade 1\) \- Processamento DSP: essa thread é disparada pela flag acorda a cada 100 amostras, tendo um prazo mais rígido de $T_b = 3{,}125\\text{ms}$, que é o tempo o qual um bloco fica pronto, ele preempta imediatamente sob qualquer outra thread, ou seja, sempre quando há novos blocos a serem atendidos, essa thread é sempre escolhida de maneira rígida.

Thread\_In\_IHM (prioridade 2\) \- Leitura da interface IHM: realiza a varredura dos botões e do joystick a cada 200 ms, essa thread tem prioridade média.

Thread\_Tela (prioridade 3)- Atualização do display via SPI pode levar vários milissegundos \- mais longa que o próprio período de processamento do bloco ($T_b$). Porém, como essa thread tem uma prioridade menor que as outras, o desenho na tela é fatiado ao longo da margem de tempo distribuído entre as interrupções e serviços do sistema.

**Escalonamento de Interrupção**

Na arquitetura do Cortex-M4 e pelas regras do ThreadX, prioridades de hardware possuem precedência absoluta sobre as threads, então as prioridade das nossas duas interrupções principais serão:

PWM0\_Handler (prioridade 3): ISR de maior prioridade, ela dispara a cada $15,625\,\mu\text{s}$ para atualizar o ciclo de trabalho, como ela possui maior prioridade, o sistema não terá atraso na hora de fazer a reconstrução da onda.

ADC0SS3\_Handler (prioridade 4): ISR de menor prioridade, dispara uma vez a cada 3,125 ms ao fim do bloco do uDMA. Como o hardware possui dois buffers em comutação, a ISR tolera uma latência maior sem risco de perder amostras.

**Análise de Escalonabilidade (RMA)**

Para saber se o sistema é escalonável, usaremos o teorema de Lui & Layland para 3 tarefas periódicas executado no microcontrolador TM4C1294 a 120 MHz ($1\text{ ciclo} = 8,33\text{ ns}$).

**Períodos**

* **Período da amostragem (ADC0):** $1 / 32\text{ kHz} = 31,25\,\mu\text{s}$
* **Período `ISR_PWM0`:** $1 / 64\text{ kHz} = 15,625\,\mu\text{s}$
* **Período `ISR_ADC0` (bloco de 100 amostras):** $3,125\text{ ms}$ ($3125\,\mu\text{s}$)
* **Período da `Thread_Filtro`:** $3,125\text{ ms}$ ($3125\,\mu\text{s}$)
 
**Tempos de execução**

* **Tempo de execução ADC + uDMA:** $0\,\mu\text{s}$ (100\% em hardware)
* **Tempo de execução `PWM0_Handler()`:** $0,325\,\mu\text{s}$

Para estimar o tempo de execução da `PWM0_Handler()`, consideramos que são necessários $12$ ciclos para a entrada na ISR, ler o índice atual, o ponteiro do buffer da saída e o valor da amostra que são cerca de $6$ ciclos ($3$ `LDR`), incrementar o índice e testar o fim do vetor que são cerca de $3$ ciclos de instruções comuns, a escrita do duty no registrador, limpar a flag de interrupção e gravar o novo índice na RAM são cerca de $6$ ciclos ($3$ `STR`) e, por fim, mais $12$ ciclos para sair da interrupção, resultando em $39$ ciclos. Na frequência de $120\text{ MHz}$, isso leva aproximadamente **$0,325\,\mu\text{s}$**.

* **Tempo de execução `ADC0_Handler()`:** $0,933\,\mu\text{s}$

Para estimar o tempo de execução do `ADC0_Handler()`, consideramos que são necessários $12$ ciclos para a entrada na ISR, limpar a flag de interrupção e checar qual buffer está pronto que são cerca de $15$ ciclos chutando alto ($4$ `LDR`/`STR` + `CMP`), o rearme do descritor de ping-pong é uma operação mais pesada que pode levar até $70$ ciclos, mais $3$ ciclos para setar a flag acorda (`MOVS` + `STRB`) e mais $12$ ciclos para sair da ISR, resultando em cerca de $112$ ciclos. Na frequência de $120\text{ MHz}$, isso leva aproximadamente **$0,933\,\mu\text{s}$**.

* **Tempo de execução `Thread_Filtro`:** $1417\,\mu\text{s}$

Considerando o pior caso em que são gastos $863\\mu\text{s}$ na filtragem, mais o tempo de colocar na escala as $100$ amostras que vamos considerar um acréscimo de $50\,\mu\text{s}$ (cerca de 20 ciclos por amostra considerando leitura da amostra, conversões, escrita e controle de loop, no entanto o valor foi aumentado consideravelmente por precaução) e ainda somar ainda os $504\,\mu\text{s}$ para o caso de ser necessário atualizar os coeficientes do filtro, isso resulta em aproximadamente **$1417\,\mu\text{s}$**.

**Utilização da CPU**

Portanto, a utilização do processador para cada tarefa é:

* $U_{\text{PWM0}} = \frac{0,325\,\mu\text{s}}{15,625\,\mu\text{s}} = \mathbf{2,08}$%
  
* $U_{\text{ADC0}} = \frac{0,933\,\mu\text{s}}{3125\,\mu\text{s}} = \mathbf{0,03}$%
  
* $U_{\text{filtro}} = \frac{1417\,\mu\text{s}}{3125\,\mu\text{s}} = \mathbf{45,34}$%

 **Utilização Total ($n = 3$):**
$U_{\text{total}} = 2,08$% $+ \ 0,03$% $+ \ 45,34$% $= \mathbf{47,45}$%

Sabendo que pelo Teorema de Liu & Layland

$U_{\text{limite}}(3) = 3 \cdot \left(2^{1/3} - 1\right) = \mathbf{77,98}$%

Temos que $\mathbf{47,45\%} < 77,98\%$.

Dessa forma, essas $3$ tarefas são escalonáveis, e ainda restam **$1642,1\,\mu\text{s}$ ($52,55$%)** para a `Thread_In_IHM` e para a `Thread_Tela`, o que é bastante suficiente se considerarmos que, enquanto o filtro está funcionando (que é a situação crítica analisada), os únicos eventos possíveis são a atualização da tela de `"Aplicando parâmetros!"` para `"Editar"` e o pressionamento do botão B2. Como esses dois eventos acontecem em escala humana ($20\text{ ms}$ a $100\text{ ms}$), sua execução pode ser parcelada ao longo do tempo livre entre os blocos. A maior carga de entrada de dados pela `Thread_In_IHM` e as atualizações completas da tela acontecem apenas enquanto o filtro está pausado — momento em que não há restrição de tempo rígido. Portanto, todo o sistema é escalonável.

Os valores usados para estimar o tempo das instruções foram retirados do ARM Cortex-M4 Technical Reference Manual, apenas o tempo do rearme do descritor de ping-pong foi estimado sem fontes.


# Demonstração em Vídeo:

[![Vídeo de Funcionamento do Sistema](https://img.youtube.com/vi/GLv4HOPs-Ug/0.jpg)](https://youtu.be/GLv4HOPs-Ug)
