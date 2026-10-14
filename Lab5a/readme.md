# Relatório Lab5a

\#\# Sumário

\- \[1. Introdução\](\#1-introdução)  
\- \[2. Planejamento das fases do processo de desenvolvimento\](\#2-planejamento-das-fases-do-processo-de-desenvolvimento)  
\- \[3. Definição do problema a ser resolvido\](\#3-definição-do-problema-a-ser-resolvido)  
\- \[4. Especificação da solução\](\#4-especificação-da-solução)  
\- \[5. Estudo da plataforma de HW (placa Tiva e seu processador)\](\#5-estudo-da-plataforma-de-hw)  
\- \[6. Estudo da plataforma de SW\](\#6-estudo-da-plataforma-de-sw)  
\- \[7. Projeto (design) da solução\](\#7-projeto-design-da-solução)  
\- \[8. Configuração do projeto na IDE (Keil uVision)\](\#8-configuração-do-projeto-na-ide-keil-uvision)  
\- \[9. Teste e depuração\](\#9-teste-e-depuração)

## Introdução 

Este relatório se refere ao Laboratório 5a da disciplina de Sistemas Embarcados. O objetivo desse laboratório é estudar o arquivo demo\_threadx.c. do projeto exemplo do ThreadX com a intenção de obter familiaridade com a utilização do ThreadX. 

## Planejamento das fases de desenvolvimento

1. Clonar o repositório [https\://github.com/eclipse-threadx/threadx](https://github.com/eclipse-threadx/threadx).  
2. Arrumar as configurações.  
3. Estudar o arquivo demo\_threadx.c.  
4. Executar o projeto.   
5. Preencher a tabela 1\.  
6. Preencher a tabela 2\.  
7. Fazer o diagrama do projeto.   
8. Descrever o processo de inicialização. 

## Definição do problema a ser resolvido

O problema a ser resolvido nesse laboratório é entender o ThreadX e como utilizar suas principais funções. 

## Estudo da plataforma de HW 

Foi utilizada a função SysCtlClockFreqSet() para inicializar o clock em 120 MHz. 

## Estudo da plataforma de Software 

As funções do ThreadX utilizadas no arquivo estudado foram : 

**INICIAIS**  
tx\_kernel\_enter();  
Coordena a inicialização de várias estruturas de dados internas do ThreadX e, em seguida, chama a função tx\_application\_define(). 

VOID tx\_application\_device(  
     VOID \*first\_unused\_memory);  
Define todos os recursos iniciais da aplicação, incluindo threads, filas, semáforos, mutexes, flags de eventos, pools de memória e temporizadores. 

**MEMORY**  
UINT tx\_byte\_pool\_create(  
    TX\_BYTE\_POOL pool\_ptr,  
     CHAR name\_ptr,  
     VOID pool\_start,  
     ULONG pool\_size);  
Cria um pool de memória de tamanho total fixo, que começa em pool\_start e tem tamanho pool\_size.

UINT tx\_byte\_allocate(  
    TX\_BYTE\_POOL \*pool\_ptr,  
     VOID \*\*block\_ptr,  
     ULONG pool\_size,  
     ULONG wait\_option);  
Alocar blocos de bytes de memória de tamanho variável, e coloca o endereço inicial em block\_ptr do tamanho pool\_size. 

UINT tx\_block\_pool\_create(  
    TX\_BLOCK\_POOL pool\_ptr,  
    CHAR name\_ptr,   
    ULONG block\_size,  
    VOID pool\_start,   
    ULONG pool\_size);  
Cria um conjunto de blocos de memória de tamanho fixo, e coloca o endereço inicial em pool\_size, cada bloco com o tamanho block\_size. 

UINT tx\_block\_allocate(  
    TX\_BLOCK\_POOL \*pool\_ptr,   
    VOID \*\*block\_ptr,  
    ULONG wait\_option);  
Alocar bloco de memória de tamanho fixo e coloca o endereço em block\_ptr. 

UINT tx\_block\_release(VOID \*block\_ptr);  
Liberar bloco de memória de tamanho fixo**.**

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
Recupera uma mensagem da fila de mensagens especificada e coloca em destinarion\_ptr. 

UINT tx\_queue\_send(  
    TX\_QUEUE \*queue\_ptr,  
    VOID \*source\_ptr,   
    ULONG wait\_option);  
Envia uma mensagem de source\_ptr para a fila de mensagens especificada.

**SEMAPHORE**  
UINT tx\_semaphore\_create(  
    TX\_SEMAPHORE \*semaphore\_ptr,  
    CHAR \*name\_ptr,   
    ULONG initial\_count);  
Cria um semáforo de contagem que começa a contar de initial\_count. 

UINT tx\_semaphore\_get(  
    TX\_SEMAPHORE \*semaphore\_ptr,  
    ULONG wait\_option);  
Recupera uma instância do semáforo de contagem especificado decrementando a contagem. 

UINT tx\_semaphore\_put(TX\_SEMAPHORE \*semaphore\_ptr);  
Coloca uma instância no semáforo de contagem especificado incrementando a contagem. 

**EVENT FLAGS**  
UINT tx\_event\_flags\_create(  
    TX\_EVENT\_FLAGS\_GROUP \*group\_ptr,  
    CHAR \*name\_ptr);  
Cria um grupo de 32 flags de evento, cada uma com 1 bit. 

UINT tx\_event\_flags\_get(  
    TX\_EVENT\_FLAGS\_GROUP \*group\_ptr,  
    ULONG requested\_flags,   
    UINT get\_option,  
    ULONG \*actual\_flags\_ptr,   
    ULONG wait\_option);  
Recupera flags de eventos do grupo de flags de eventos especificado, especificamente as requested\_flags e vê se todas as flags requisitadas precisam estar ativas (opções TX\_AND e TX\_AND\_CLEAR em get\_option) ou se pelo menos uma deve estar ativa (opções TX\_OR e TX\_OR\_CLEAR em get\_option). Escreve em actual\_flags\_ptr os valores das flags. 

UINT tx\_event\_flags\_set(  
    TX\_EVENT\_FLAGS\_GROUP \*group\_ptr,  
    ULONG flags\_to\_set,  
    UINT set\_option);  
Define ou limpa flags de eventos em um grupo de flags de eventos, específicamente as flags\_to\_set e escolhe se quer fazer um TX\_OR ou TX\_AND (set\_option) com os valores das flags que estão lá. 

**MUTEX**  
UINT tx\_mutex\_create(  
    TX\_MUTEX \*mutex\_ptr,  
    CHAR \*name\_ptr,   
    UINT priority\_inherit);  
Cria um mutex para exclusão mútua entre threads com ou sem herança de prioridade. 

UINT tx\_mutex\_get(  
    TX\_MUTEX \*mutex\_ptr,   
    ULONG wait\_option);  
Tenta obter a propriedade exclusiva do mutex especificado.   
   
UINT tx\_mutex\_put(TX\_MUTEX \*mutex\_ptr);  
Devolve a propriedade exclusiva do mutex diminuindo a contagem de propriedade do mutex especificado. 

## Projeto (design) da solução

| Thread Name | entry fuction | stack size | priority | auto start | time slicing |
| :---- | :---- | :---- | :---- | :---- | :---- |
| thread 0 | thread\_0\_entry | 1024 | 1 | sim | não |
| thread 1 | thread\_1\_entry | 1024 | 16 | sim | sim(4) |
| thread 2 | thread\_2\_entry | 1024 | 16 | sim | sim(4) |
| thread 3 | thread\_3\_and\_4\_entry | 1024 | 8 | sim | não |
| thread 4 | thread\_3\_and\_4\_entry | 1024 | 8 | sim | não |
| thread 5 | thread\_5\_entry | 1024 | 4 | sim | não |
| thread 6 | thread\_6\_and\_7\_entry | 1024 | 8 | sim | não |
| thread 7 | thread\_6\_and\_7\_entry | 1024 | 8 | sim | não |

Tabela 2

| Name | control structure | Size of control struct | Size of additional data | Where in memory is the control struct and additional data stored? |
| :---- | :---- | :---- | :---- | :---- |
| byte pool 0 | byte\_pool\_0 | 52 | 9120 | .bss/.bss |
| block pool 0 | block\_pool\_0 | 48 | 100 | .bss/ThreadX\_pool |
| thread 0 | thread\_0 | 180 | 1024 | .bss/ThreadX\_pool |
| queue 0 | queue\_0 | 60 | 400 | .bbs/ThreadX\_pool |
| semaphore 0  | semaphore\_0  | 32 | 0 | .bbs/- |
| event flags 0  | event\_flags\_0 | 40 | 0 | .bss/- |
| mutex 0  | mutex\_0 | 52 | 0 | .bss/- |

Diagrama

**PROCESSO DE INICIALIZAÇÃO**

No processo de inicialização depois de um reset ou quando a placa é ligada, antes de executar qualquer linha de código assembly, o processador executa a nível de hardware os seguintes passos, consultando a Tabela de Vetores (NVIC):

1\. Realiza a leitura do primeiro endereço da Flash, 0x00000000 e carrega o valor guardado nesse endereço, que é o endereço inicial de Pilha, no registrador SP.  
2\. Realiza a leitura do próximo endereço, o 0x00000004, e carrega o valor guardado nesse endereço no registrador PC. Esse valor guardado é a primeira instrução da rotina de interrupção Reset\_Handler, e é a primeira rotina de software a ser executada e a de maior prioridade. 

Então, o processador salta para a função Reset\_Handler e começa a executar. Nessa função é feito o import dos endereços das funções SystemInit e \_\_main.   
Na função SystemInit são realizadas operações iniciais para o funcionamento da placa, como:

1. Habilitar os bits para a inicialização da unidade de ponto flutuante.  
2. Bloquear a leitura desalinhada de endereços de 32 bits, caso a diretiva UNALIGNED\_SUPPORT\_DISABEL esteja ativada.  
3. Guardar o Clock Inicial do sistema em SystemCoreClock.

Na função \_\_main que pertence a ARM C Runtime Library (a qual faz parte de uma biblioteca pré-compilada fornecido pelo compilador ARM) ocorre a inicialização de dados na memória (variáveis globais/estáticas) e as configurações globais para o uso de subsistemas da linguagem C. Analisando o disassembly, vemos que a \_\_main executa duas rotinas:   
A primeira é a \_\_scatterload, que faz a inicialização de dados na memória.  
A segunda é a \_\_rt\_entry, que executa a inicialização do ambiente de execução do C.  
Dentro dessa rotina, é feito um branch para o endereço da função principal main(). 

Na função main() são executadas duas funções, a SysCtlClockFreqSet() da TivaWare usada para configurar o clock da placa para a maior frequência e a tx\_kernel\_enter() que faz a inicialização de várias estruturas de dados internas do ThreadX.   
Na função tx\_kernel\_enter() são executados os seguintes passos:

Na função main() é então chamada a função que faz a inicialização de várias estruturas de dados internas do ThreadX, a tx\_kennel\_enter(). Dentro da tx\_kernel\_enter() é chamada a função tx\_initialize\_low\_leve() do arquivo tx\_initialize\_low\_level.s.    
São executados os seguintes passos para inicialização do kernel:

1\. O estado do sistema (\_tx\_thread\_system\_state) recebe o valor INICIALIZAÇÃO EM PROGRESSO.  
2\. É executada uma macro de pré inicialização do sistema, que depende do hardware usado.  
3\. É executada a função \_tx\_inicializate\_low\_level() do arquivo tx\_initialize\_low\_level.s. Essa função é responsável por desabilitar interrupções durante a execução da inicialização, calcular o endereço da primeira área de memória disponível, configurar a tabela NVIC, configurar o contador DWT, o Systick e configurar as interrupções do sistema.  
4\. É executada a rotina \_tx\_inicializate\_high\_level(), que é responsável por inicializar parâmetros do sistema como o sistema gerenciador de eventos (se habilitado), o controle de início de threads, semáforos, filas, flags de eventos, bytes pools, block pools e mutexes, cada um com uma função para gerenciar essa inicialização.  
5\. O programa passa por algumas macros de pós-inicialização.  
6\. O estado do sistema é novamente colocado em INICIALIZAÇÃO EM PROGRESSO, para segurança.  
7\. É chamada a função tx\_application\_device(), para a qual é passado o endereço calculado no passo 3.2 da primeira memória disponível. Aqui são definidos todos os recursos iniciais da aplicação, incluindo threads, filas, semáforos, mutexes, flags de eventos, pools de memória e temporizadores usados no sistema.  
8\. O estado do sistema é configurado como INICIALIZAÇÃO TERMINADA.  
9\. O programa passa por macros antes da execução do escalonamento.  
10\. É executada a função \_tx\_thread\_schedule(), o  loop de agendamento de threads. Aqui as interrupções são habilitadas novamente e o sistema começa a funcionar, executando a thread de maior prioridade (thread\_0).

## Configuração do projeto na IDE

Placa TM4C1294NCPDT em Device.  
“Use default compiler version 6” em Target.  
Define de Preprocessor Symbols em C/C++ “rvmdk PART\_TM4C1294NCPDT TARGET\_IS\_TM4C129\_RA2” e os Include Paths para as pastas da Tivaware no computador.  
Stellaris ICDI em Debug.

