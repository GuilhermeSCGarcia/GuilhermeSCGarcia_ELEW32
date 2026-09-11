# Laboratório 2 — Sistemas Embarcados (ELEW32)

## Sumário

- [2. Questões Iniciais](#2-questões-iniciais)
  - [2.1. Adaptação do TivaWare aos Modelos da Família TM4C](#21-as-funções-do-tivaware-sabem-se-adaptar-aos-diferentes-modelos-de-processadores-da-família-tm4c-de-que-maneira-informamos-ao-ambiente-de-compilação-qual-o-processador-que-estamos-usando)
  - [2.2. Significado do Prefixo MAP_ nas Funções](#22-o-que-significa-o-prefixo-map_-antes-das-chamadas-de-funções-do-tivaware-a-exemplo-de-map_sysctlperipheralenable)
- [4. Processo de Inicialização antes da Função `main`](#4-entenda-como-é-o-processo-de-inicialização-que-ocorre-antes-da-função-main-ser-chamada)
- [5. Projeto do Jogo de Tempo de Reação](#5-projeto-do-jogo-de-tempo-de-reação)
  - [5.1. Projeto em si](#51-projeto-em-si)
    - [Introdução](#introdução)
    - [Planejamento das Fases de Desenvolvimento](#planejamento-das-fases-do-processo-de-desenvolvimento)
    - [Definição do Problema](#definição-do-problema-a-ser-resolvido)
    - [Especificação da Solução](#especificação-da-solução)
    - [Estudo da Plataforma de Hardware (HW)](#estudo-da-plataforma-de-hw)
    - [Estudo da Plataforma de Software (SW)](#estudo-da-plataforma-de-sw)
    - [Projeto (Design) da Solução](#projeto-design-da-solução)
    - [Configuração do Projeto na IDE (Keil µVision)](#configuração-do-projeto-na-ide-keil-uvision)
    - [Teste e Depuração](#teste-e-depuração)
  - [5.2. O Registrador VTOR](#52-qual-o-papel-do-registrador-vtor-de-um-cortex-m4-em-que-periférico-integrado-está-localizado-consultando-o-valor-corrente-do-vtor-é-possível-saber-se-o-vetor-de-exceções-está-na-flash-ou-na-ram)
  - [5.3. Alteração da Posição do Vetor de Exceções](#53-que-funções-do-tivaware-alteram-a-posição-do-vetor-de-exceções-por-quê)
- [6. Questões Adicionais](#6-questões-adicionais)

---

## 2. Questões Iniciais

### 2.1. As funções do TivaWare "sabem" se adaptar aos diferentes modelos de processadores da família TM4C. De que maneira informamos ao ambiente de compilação qual o processador que estamos usando?

Informamos o ambiente de compilação sobre qual dispositivo estamos usando através do menu **"Options for Target"** na aba **Device**, e selecionamos o modelo da placa que estamos usando. Na instalação do software baixamos os *packs* necessários para o funcionamento da placa, contendo seus arquivos de inicialização e mapas de memória. 

Além disso, precisamos também especificar as configurações de compilação, como o caminho de funcionamento da biblioteca do TivaWare (*Include Paths*), assim como os símbolos pré-definidos (*Preprocessor Symbols*), ambos encontrados na aba **C/C++ (AC6)**. 

Uma vez feito isso, o TivaWare, através das suas macros definidas nos cabeçalhos, lê essa informação através de diretivas de pré-processamento atribuídas a tal modelo.

---

### 2.2. O que significa o prefixo `MAP_` antes das chamadas de funções do TivaWare, a exemplo de `MAP_SysCtlPeripheralEnable`?

O prefixo `MAP_` significa que a função tem um cabeçalho que decide automaticamente se aquela função está sendo chamada pela definição da ROM ou da Flash, sem ter que se preocupar em qual tipo de ambiente essa função foi definida, já que diferentes modelos de placas podem ter diferentes definições de funções carregadas ou não direto na sua memória ROM, através do seu DriverLib interno. 

Dessa forma, também pode ocorrer uma execução mais rápida e uma economia de memória Flash se a função já estiver na ROM e não precisar ser carregada na Flash como seria se não houvesse o `MAP_`.

---

## 4. Entenda como é o processo de inicialização que ocorre antes da função `main` ser chamada

*(Desmarcando a opção "Run to main" nas configurações de debug do Keil para execução passo a passo em assembly).*

Antes de iniciar o processo principal do programa, temos alguns passos iniciais que são executados, tais como:

1. **Leitura dos endereços iniciais da Flash pelo Hardware da CPU:**  
   Antes de executar alguma instrução do programa em si, o hardware da CPU vai até os dois endereços iniciais da memória Flash para buscar:
   - **1.1.** O valor inicial do ponteiro da pilha principal, no endereço `0x00000000`, que aponta para o topo da memória RAM e que fica no registrador `R13` (`MSP`).
   - **1.2.** O endereço da primeira instrução, no endereço `0x00000004`, que será carregada no registrador `R15` (`PC`).

2. **Execução das primeiras instruções Assembly (`startup_TM4C129.s`):**  
   A partir disso, ele vai para as primeiras instruções assembly, localizadas no arquivo de inicialização do programa que tem extensão `.s`. Esse arquivo contém instruções de máquina para a inicialização de alguns parâmetros e processos, como:
   - **2.1.** Ativar operações matemáticas importantes para o funcionamento do código, como operação com pontos flutuantes (FPU).
   - **2.2.** Checagem do endereço da pilha principal.
   - **2.3.** Carregar informações de variáveis e constantes para obedecer especificações da linguagem C, copiando valores iniciais da seção `.data` para a RAM, por exemplo.
   - **2.4.** Feitos todos os passos iniciais, o programa vai até a primeira instrução da função principal (`main`).

---

## 5. Projeto do Jogo de Tempo de Reação

### 5.1. Projeto em si

#### Introdução
Esse relatório se refere ao Laboratório 2 de disciplina ELEW32 de Sistemas Embarcados e tem como objetivo entender como usar a biblioteca TivaWare (biblioteca feita pela Texas Instruments) que serve para acessar de maneira transparente periféricos do Cortex-M4, em um jogo simples com o objetivo de medir o tempo de reação do usuário. 

Aprenderemos como utilizar as funções presentes na biblioteca para interagir com o usuário, ao mesmo tempo que desenvolvemos um maior entendimento sobre os recursos que o nosso sistema possui.

---

#### Planejamento das fases do processo de desenvolvimento
O planejamento do laboratório pode ser entendido nesses seguintes passos:

1. Entender como acender o LED.
2. Executar o LED acendendo.
3. Entender como usar o botão.
4. Executar o botão sendo usado.
5. Entender como fazer uma interrupção para o botão.
6. Executar a interrupção para o botão.
7. Entender como usar a UART.
8. Executar algumas frases na UART.
9. Entender como fazer o temporizador com o SysTick.
10. Executar o temporizador contando algum tempo.
11. Integrar as partes.
12. Ajustar seus funcionamentos para os requeridos.
13. Testar.

---

#### Definição do problema a ser resolvido
O problema que queremos resolver é informar o usuário sobre qual o tempo de reação dele dado um estímulo visual utilizando do conceito de um jogo simples.

---

#### Especificação da solução
- O jogo deve ligar o LED D1 para informar ao jogador o início do jogo.
- O LED D1 deve ser aceso até 1 segundo após o início da operação da placa.
- O botão SW1 deve ser a entrada do jogador.
- O jogo deve contar o número de clocks entre ligar o LED e apertar o botão.
- Essa contagem deve ser mostrada no Terminal Serial pela UART em clocks e em ms.
- Depois de 3 segundos o jogo acaba se o jogador não apertou o botão.
- Usar o SysTick pra contar tempo.
- Usar interrupções de GPIO.
- Pode usar interrupções de SysTick.
- O vetor de exceções deve estar na memória Flash e não na RAM.

---

#### Estudo da plataforma de HW
- **Clock do Sistema:** A frequência do cristal da placa é de 25 MHz, mas optamos por usar, assim como nos projetos de exemplo, o clock de 120 MHz por meio do PLL (*Phase-Locked Loop*).
- **LED D1:** Conectado na porta `N` e no pino `0` (`PN0`). Sua lógica é positiva (`1` no `PN0` significa aceso e `0` significa apagado).
- **Botão SW1:** Conectado no pino `J` e no pino `0` (`PJ0`). Sua lógica é negativa (`0` no `PJ0` significa botão pressionado e `1` no `PJ0` significa botão solto). É possível fazer a leitura do valor bruto/sem *debouncing* ou a leitura já na lógica positiva/com *debouncing* por meio da função `ButtonPoll()`.
- **Contador do SysTick:** Foi utilizado um `int` de 32 bits. Não era realmente necessário pro contador dos milisegundos porque ele ia até no máximo 3000 que cabe em 12 bits, mas deixamos assim para ficar padronizado com o contador dos clocks que de fato precisava de 32 bits porque para o valor máximo de 360000000 é preciso pelo menos 29 bits. 

---

#### Estudo da plataforma de SW
Analisando a documentação do TivaWare e os projetos exemplo, chegamos à conclusão de que as seguintes funções poderiam ser úteis no desenvolvimento do projeto:

- `SysCtlClockFreqSet()`: Essa função serve para estabelecer a frequência de clock desejada.

**Funções para acessar e utilizar o SysTick e suas interrupções:**
- `SysTickPeriodSet()`: Estabelece a frequência com que as interrupções do SysTick são geradas; seu parâmetro é apenas o valor desejado.
- `SysTickEnable()`: Ativa o *enable* do SysTick para que ele comece a contagem. Não são utilizados parâmetros.
- `SysTickIntEnable()`: Ativa a interrupção gerada pelo fim da contagem do SysTick, chamando a rotina de tratamento da interrupção. Não são utilizados parâmetros.
- `SysTickDisable()`: Desativa o *enable* do SysTick, parando/pausando sua contagem. Não são utilizados parâmetros.
- `SysTickIntDisable()`: Desativa as interrupções geradas. Não são utilizados parâmetros.

**Funções para gerar interrupções a partir do GPIO:**
- `IntRegister(INT_GPIOJ, ButtonHandler)`: Responsável por registrar uma função com nome específico (segundo parâmetro) como Handler da interrupção de uma porta de GPIO (primeiro parâmetro).
- `GPIOIntTypeSet(GPIO_PORTJ_BASE, GPIO_PIN_0, GPIO_FALLING_EDGE)`: Especifica, dada a porta (1º parâmetro), em qual pino exatamente (2º parâmetro) deve se dar a interrupção e se ela deve ser de borda de subida, descida, etc. (3º parâmetro).
- `IntEnable(INT_GPIOJ)`: Habilita a interrupção na porta de GPIO desejada. Seu parâmetro é a porta.

**Funções para lidar com o GPIO (LED e Botão):**
- `ButtonsInit()`: Inicializa os dois botões de usuário para uso.
- `ButtonsPoll()`: Retorna o estado dos botões.
- `SysCtlPeripheralEnable(SYSCTL_PERIPH_GPION)`: Dá *enable* no periférico do GPIO especificado no parâmetro.
- `SysCtlPeripheralReady(SYSCTL_PERIPH_GPION)`: Informa se a porta já está pronta para uso.
- `GPIOPinTypeGPIOOutput(GPIO_PORTN_BASE, (USER_LED1))`: Define a porta (1º parâmetro) e o pino específico (2º parâmetro) como saída(s).
- `GPIOPinWrite(GPIO_PORTN_BASE, (USER_LED1), USER_LED1)`: Escreve um valor na porta, no nosso caso especificamente para acender ou apagar o LED.

**Interrupções globais e comunicação UART:**
- `IntMasterEnable()`: Habilita as interrupções do processador em nível global. Necessária para que tanto a interrupção do SysTick quanto a do GPIO funcionem.
- `ConfigureUART()`: Configura o necessário para utilizar a UART. Não possui parâmetros.
- `UARTprintf("frase")`: Escreve no terminal serial uma determinada frase ou informação. O parâmetro é a frase ou valor formatado.

 Depois percebemos que a função `IntRegister(INT_GPIOJ, ButtonHandler)` impediria que o vetor de exceções estivesse na Flash como solicitado, porque ao usar um nome diferente do padrão CMSIS o endereço da tabela teria de ser carregado na memória RAM. Então, para garantir que o vetor estivesse na Flash, mudamos os nomes das nossas funções para o padrão e deixamos de utilizar essa função.

---

#### Projeto (design) da solução
Das funções abordadas no passo anterior, não foram utilizadas a `IntRegister()` pelo motivo já citado e a `ButtonsPoll()` porque não houve a necessidade de checar o valor dos botões, apenas de utilizar a interrupção causada por ele. 

Além disso, foi necessário usar as seguintes funções que não se tinha conhecimento anteriormente:
- `IntPrioritySet(FAULT_SYSTICK, 0x80)`: Seta a prioridade da interrupção. Utilizamos essa função para dar ao botão uma prioridade maior que a do SysTick, garantindo que o botão seja atendido antes do SysTick caso ocorram simultaneamente. O primeiro parâmetro é a interrupção e o segundo a prioridade.
- `GPIOIntStatus(GPIO_PORTJ_BASE, true)` e `GPIOIntClear(GPIO_PORTJ_BASE, status)`: Servem para limpar o *acknowledge* (ACK) da interrupção, fazendo com que no momento em que a interrupção do botão ocorrer ela ocorra uma única vez e não fique disparando o *Handler* indefinidamente.

#### Fluxograma do Jogo
Abaixo está apresentado o fluxo lógico de operação do jogo de tempo de reação:

![Fluxograma de execução do jogo](image1.png)

---

#### Configuração do projeto na IDE (Keil µVision)
- **Device:** Seleção da placa `TM4C1294NCPDT`.
- **Target:** Habilitar a opção *"Use default compiler version 6"*.
- **C/C++ (AC6) Preprocessor Symbols:** `rvmdk PART_TM4C1294NCPDT TARGET_IS_TM4C129_RA2`.
- **Include Paths:** Configuração dos caminhos para as pastas da biblioteca TivaWare no computador.
- **Debug:** Seleção do driver `Stellaris ICDI`.

---

#### Teste e depuração
Para testes e depuração, iremos mostrar que as configurações escolhidas para o nosso projeto realmente estão sendo implementadas.

##### CLOCK
Começando com o clock, que foi configurado para 120 MHz. Conferindo os registradores que controlam o sistema (`SYSCTL`), podemos conferir se a função `SysCtlClockFreqSet(uint32_t ui32Config, uint32_t ui32SysClock)` realmente configura corretamente o clock no registrador *Run and Sleep Mode Configuration Register* (`RSCLKCFG`), usado para configurar o clock. 

Abaixo uma imagem do *debugger* do Keil:

![Configuração do Keil](image2.png)

- Consultando a **Tabela 5.3** do manual da placa, confirmamos que o sistema está usando o seu oscilador principal e que o PLL está ativado, como mostram as linhas `PLLSRC` e `USEPLL`.
- Além disso, o registrador `PLLSTAT` confirma que a configuração do PLL foi estabelecida, respeitando a configuração escolhida. A função retorna o número configurado para a frequência de operação da placa na variável `g_ui32SysClock`: `0x07270E00` = **120.000.000 Hz**.
- Podemos também conferir as configurações do SysTick e confirmar que a função `void SysTickPeriodSet(uint32_t ui32Period)` colocou as informações necessárias para o funcionamento correto do SysTick baseado no valor da variável `g_ui32SysClock`, que armazena o valor retornado da frequência do microprocessador. Onde:
  $$\text{SysTick}\rightarrow\text{LOAD} = \text{0x0001D4BF} = 119.999$$
  contando exatamente os 120.000 *ticks* para 1 ms. 
- Temos também outras informações relevantes, como a *flag* `ENABLE`, que confirma a ativação do SysTick, e a *flag* `CLKSOURCE`, que confirma o funcionamento do SysTick através do oscilador principal.

---

##### Tabela de Vetor em FLASH (RNF 5)
Garantindo que a tabela de vetor de interrupções e exceções está na memória Flash, podemos conferir que após a execução das funções que fazem a configuração do programa, ao entrar no loop principal onde é esperado o aperto do botão do usuário, o valor do endereço do registrador (`VTOR`) está contido no espaço de endereço da memória Flash da placa, como visto na imagem acima.

---

### 5.2. Qual o papel do registrador VTOR de um Cortex-M4? Em que periférico integrado está localizado? Consultando o valor corrente do VTOR é possível saber se o vetor de exceções está na Flash ou na RAM?

O registrador **VTOR** (*Vector Table Offset Register*) serve para armazenar o endereço inicial de onde está localizada a tabela de Exceções e Interrupções, localizado no periférico **System Control Block (SCB)**. Ele contém o valor de inicialização do ponteiro da pilha e dos vetores de exceção, que armazenam os endereços das rotinas de tratamento de interrupção. Inicialmente, ela se encontra na faixa inicial da memória Flash, mas pode ser realocada de acordo com o desenvolvedor.

**Sim**, é possível saber onde o vetor está armazenado, já que o VTOR guarda a posição base da tabela na memória. Com isso, é possível determinar em qual faixa de endereço ele se encontra presente, seja na faixa da RAM (`0x20000000` em diante) ou na faixa da memória Flash (`0x00000000` em diante).

---

### 5.3. Que funções do TivaWare alteram a posição do vetor de exceções? Por quê?

Funções como a `IntRegister()` e a `SysTickIntRegister()` fazem sobrescrita na tabela mudando dinamicamente a função que trata a interrupção. 

Como a tabela localizada na Flash (definida no arquivo de inicialização `.s`) é gravada como memória não-volátil/somente-leitura (*read-only*), o compilador/biblioteca precisa copiar a tabela inteira e movê-la para a memória RAM para poder permitir essa alteração de ponteiros em tempo de execução.

---

## 6. Questões adicionais

Na situação em que a execução está parada na primeira linha da função `main`, logo após a carga do programa:

![Registradores da CPU e NVIC na entrada da função main](image4.png)

---

### Qual o valor do registrador VTOR e o que este valor significa?

- **Valor no registrador VTOR:** `0x00000000`.
- **Significado:** Representa o endereço do início da tabela de interrupções e exceções. Neste caso, confirma que o vetor está alocado no início da memória **FLASH**.

---

### Qual o valor corrente do PC e o respectivo significado?

- **Valor do registrador PC (`R15`):** `0x00000AD4`.
- **Significado:** Representa o endereço de memória da primeira instrução executável da função principal (`main`).

---

###  Qual o valor corrente do registrador CONTROL e o que isto significa (examine cada campo deste registrador)?

- **Valor do registrador CONTROL:** `0x00000004`.

Análise detalhada de cada campo:

- **FPCA** (*Floating-Point Context Active*) = `1` (bit 2): Indica que o contexto de ponto flutuante está ativo; o processador salva automaticamente os registradores de ponto flutuante (FPU) em caso de exceção.
- **ASP / SPSEL** (*Stack Pointer Select*) = `0` (bit 1): Significa que o **MSP** (*Main Stack Pointer*) está selecionado como o ponteiro de pilha ativo para a execução principal.
- **nPRIV / TMPL** (*Thread Privilege Level*) = `0` (bit 0): Significa que o processador está operando em **modo privilegiado** (*Privileged*).

---

### Qual o valor corrente do registrador xPSR e o que isto significa (examine cada campo deste registrador)?

- **Valor do registrador xPSR:** `0x21000000` (em binário: `0010 0001 0000 0000 0000 0000 0000 0000`).

Analisando cada campo do registrador combinado (*APSR*, *IPSR*, *EPSR*):

- **Flag N** (*Negative or Less*) = `0`: Indica que a última operação testada não resultou em valor negativo.
- **Flag Z** (*Zero*) = `0`: Indica que a última operação não teve resultado igual a zero.
- **Flag C** (*Carry or Borrow*) = `1`: Indica que alguma instrução anterior a essa gerou *carry* (estouro) em operação sem sinal ou não exigiu empréstimo de bits em operação de subtração/comparação.
- **Flag V** (*Overflow*) = `0`: Indica que não ocorreu estouro de representação com sinal (*signed overflow*).
- **Flag Q** (*Overflow and Saturation* flag) = `0`: Indica que não houve saturação em operações aritméticas.
- **Flags GE** (*Greater than or Equal*) = `0000`: Indica que não foram executadas instruções SIMD com condição maior ou igual.
- **Flags ICI / IT** = `0`: Indica que não há bloco de execução condicional `IT` (*If-Then*) ativo.
- **Flag T** (*Thumb*) = `1`: Indica que o processador está operando no conjunto de instruções da arquitetura Thumb-2.
- **IPSR (Bits [8:0])** = `0`: Indica que o processador está executando em **Modo Thread** (*Thread mode*), ou seja, no fluxo principal do programa (nenhuma interrupção/exceção está ativa).


**A imagem do Keil mostra que algumas flags que não deveriam estar habilitadas aparecem marcadas no menu visual da IDE; no entanto, o valor numérico lido diretamente do registrador (`0x21000000`) reflete a situação técnica descrita acima, sendo a divergência visual provavelmente fruto de um bug de renderização do *debugger* do Keil.**

---

### Quem está em uso, o MSP ou o PSP? Qual seu valor? Para onde ele aponta (RAM, Flash)?

- **Ponteiro em uso:** Pelo registrador de controle (`CONTROL.SPSEL = 0`), está em uso o **MSP** (*Main Stack Pointer*).
- **Valor do registrador:** `0x20000278`.
- **Região de memória:** Aponta para a faixa de endereços da memória RAM (endereços `0x20000000` em diante), correspondendo ao topo alocado para a pilha de execução.
