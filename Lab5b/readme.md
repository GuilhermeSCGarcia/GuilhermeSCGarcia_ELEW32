# Relatório Lab5b

## Sumário

- [1. Introdução](#1-introdução)  
- [2. Planejamento das fases do processo de desenvolvimento](#2-planejamento-das-fases-de-desenvolvimento)  
- [3. Definição do problema a ser resolvido](#3-definição-do-problema-a-ser-resolvido)  
- [4. Estudo da plataforma de HW (placa Tiva e seu processador)](#5-estudo-da-plataforma-de-hardware)  
- [5. Estudo da plataforma de SW](#6-estudo-da-plataforma-de-software)  
- [6. Projeto (design) da solução](#7-projeto-design-da-solução)  
- [7. Configuração do projeto na IDE (Keil uVision)](#8-configuração-do-projeto-na-ide-keil-uvision)  
- [8. Teste e depuração](#9-teste-e-depuração)

## 1\.Introdução 

Este relatório se refere ao Lab5b da disciplina de Sistemas Embarcados. O objetivo desse laboratório é verificar a configuração adequada dos arquivos do ThreadX para a Tiva, em  
particular quanto a temporização do RTOS, e testá-la visualmente fazendo um led acender e apagar.

## 2\.Planejamento das fases de desenvolvimento

1. Criar o projeto.   
2. Checar as configurações.  
3. Criar a função que acende e apaga o led.  
4. Testar.

## 3\.Definição do problema a ser resolvido

O problema a ser resolvido nesse laboratório é verificar a configuração adequada dos arquivos ThreadX e executar um programa que pisca um led a uma taxa de 2 segundos, utilizando uma **única** thread.

## 4\.Estudo da plataforma de Hardware

Foi utilizada a função SysCtlClockFreqSet() para inicializar o clock em 120 MHz, como configuração já utilizada no projeto base threadx\_demo, também usamos o LED padrão que vem integrado com a TM4C1294, que fica no pino 1 da porta N.

## 5\.Estudo da plataforma de Software 

**INICIAIS**

SysCtlPeripheralEnable (uint32\_t ui32Peripheral) Habilitar o clock no periférico específico.  
SysCtlPeripheralReady (uint32\_t ui32Peripheral) Determina se o periférico está pronto para uso.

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

**GPIO**

GPIOPinTypeGPIOOutput(uint32\_t ui32Port, uint8\_t ui8Pins)  Essa função serve para definir a porta (primeiro parâmetro) e o pino específico (segundo parâmetro) como saída(s).

GPIOPinWrite (uint32\_t ui32Port,uint8\_t ui8Pins,uint8\_t ui8Val) Essa função serve para escrever um valor na porta especificada.

## 6\. Projeto (design) da solução

A solução foi feita utilizando apenas duas funções principais:  tx\_thread\_sleep(100) para contar exatamente um segundo, uma vez que no projeto base threadx\_demo a temporização do sistema, que usa como base o Systick, foi configurada para contar a cada 10ms. Portanto, a função que suspende a thread\_0 contará exatamente 1000 milissegundos \= 1 segundo. Após a contagem, a função MAP\_GPIOPinWrite() é usada para acender o LED1, escrevendo HIGH no pino 1 da porta N, e para apagar escrevendo LOW. O diagrama de estados a seguir resume o  funcionamento do sistema:

![diagrama.png](diagrama.png)

## 7. Configuração do projeto na IDE

Placa TM4C1294NCPDT em Device.  
“Use default compiler version 6” em Target.  
Define de Preprocessor Symbols em C/C++ “rvmdk PART\_TM4C1294NCPDT TARGET\_IS\_TM4C129\_RA2” e os Include Paths para as pastas da Tivaware no computador.  
Stellaris ICDI em Debug.

## 8\. Teste e depuração 

Utilizando de um cronômetro e iniciando a contagem no momento em que iniciamos a execução do programa, dados 30 segundos foram constatadas 15 piscadas do LED, o que indica que o programa está acendendo o LED1 a cada um segundo e apagando o LED1 a cada um segundo como era o planejado. 
