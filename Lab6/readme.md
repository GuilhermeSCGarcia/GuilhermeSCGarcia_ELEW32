# Relatório Lab6

## Sumário

- [1. Introdução](#1-introdução)  
- [2. Planejamento das fases do processo de desenvolvimento](#2-planejamento-das-fases-de-desenvolvimento)  
- [3. Definição do problema a ser resolvido](#3-definição-do-problema-a-ser-resolvido)  
- [4. Especificação da solução](#4-especificação-da-solução)  
- [5. Estudo da plataforma de HW (placa Tiva e seu processador)](#5-estudo-da-plataforma-de-hw)  
- [6. Estudo da plataforma de SW](#6-estudo-da-plataforma-de-sw)  
- [7. Projeto (design) da solução](#7-projeto-design-da-solução)  
- [8. Configuração do projeto na IDE (Keil uVision)](#8-configuração-do-projeto-na-ide)  
- [9. Teste e depuração](#9-teste-e-depuração)

## 1\. Introdução 

Este relatório refere-se ao Laboratório 6 da disciplina de Sistemas Embarcados. O objetivo é entender como os diferentes algoritmos de escalonamento em conjunto do uso de um mutex afetam a execução das threads usando o RTOS ThreadX. Para isso, implementamos 3 threads com temporizações conhecidas para observar os efeitos das execuções por meio do acendimento de leds com período determinado. 

## 2\. Planejamento das fases de desenvolvimento

1. Criar o projeto.  
2. Checar as configurações.  
3. Carregar o ThreadX.  
4. Estudar métodos de fazer a rotina de acender o led ser “thread-safe”.  
5. Implementar a rotina para acender o led.  
6. Testá-la em uma thread.  
7. Medir o tempo de execução de loop.  
8. Determinar a quantidade de repetições para as 3 threads.  
9. Implementar os diferentes métodos de escalonamento.  
10. Registrar os efeitos de cada método.

## 3\. Definição do problema a ser resolvido

Identificar através de 3 threads com temporizações conhecidas os efeitos de diferentes algoritmos de escalonamento na execução delas. 

## 4\. Especificação da solução

A implementação da função blink\_led precisa ser thread-safe, assim as threads concorrentes não afetarão o funcionamento uma da outra.

Parâmetros de entrada:  
	uint8\_t led \- porta que vai ser escrita para acender/apagar o led.  
	uint32\_t repetitions \- quantidade de vezes o led vai acender/apagar.

Calcular corretamente o tempo de execução de um loop que acende e apaga os leds para que tenhamos um erro de até 20% usando o registrador que conta ciclos (DWT).  
Implementar as temporizações corretas para cada thread com base na contagem de ciclos.  
Registrar os efeitos de cada tipo de escalonamento.

## 5\. Estudo da plataforma de HW 

Foi utilizada a função SysCtlClockFreqSet() para inicializar o clock em 120 MHz, como configuração já utilizada no projeto base threadx\_demo.

Registrador **Cycle Counter And Related Timers (CYCCNT) :** Esse registrador incrementa a cada ciclo de clock, usamos ele para estudar o tempo da função blink\_led,o acionamento é feito na inicialização do RTOS, diretamente pelo registrador DWT Control (no endereço 0xE0001000), setando o bit CYCCNTENA (bit 0\) para habilitar a contagem de ciclos do CYCCNT.

Os LED 's da placa Tiva que serão utilizados serão os User LED ‘s 1 e 2 os quais estão na porta N pinos 1 e 0, e o User LED 3, que está na porta F no pino 4\. 

## 6\.Estudo da plataforma de SW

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

**GPIO**  
GPIOPinTypeGPIOOutput(uint32\_t ui32Port, uint8\_t ui8Pins)  Essa função serve para definir a porta (primeiro parâmetro) e o pino específico (segundo parâmetro) como saída(s).

GPIOPinWrite (uint32\_t ui32Port,uint8\_t ui8Pins,uint8\_t ui8Val) Essa função serve para escrever um valor na porta especificada.

## 7\. Projeto (design) da solução

A função blink\_led recebe como parâmetro o led que deve ser aceso e a quantidade de repetições. Dentro da função deve ser feito um teste para determinar em quais portas deve ser escrito o valor para acender e para apagar, uma vez que os User LED ‘s 1 e 2 estão presentes na porta N e o user LED 3 está na porta F. Selecionado o led, temos que garantir que só ele seja aceso, então desligamos os LED 's da outra porta e passamos a máscara correta para acender o LED, garantindo que apenas o LED selecionado seja ativado. Por fim, desligamos todos os LED ‘s e esse processo se repete por meio de um loop for, pela quantidade de vezes passada pelo usuário. Para garantir que essa função seja thread-safe, a função da TivaWare GPIOPinWrite roda apenas fazendo um STR  no endereço do LED pela máscara passada na função, e não faremos uso de nenhuma variável global dentro da função.

Para cada uma das tarefas será criada uma thread que terá uma pilha estática alocada como variável global. Usaremos a função tx\_thread\_create() para criar as threads, que terão como base o endereço da pilha e um tamanho fixo na memória definida por uma constante. Os parâmetros de prioridade e time\_slice de execução serão particulares para cada caso.

Para obter o tempo de execução do loop da função blink\_led, executaremos a função por 1.000.000 repetições e medimos com o registrador CYCNT o número de ciclos antes e após a execução da rotina, fazendo a diferença para saber a quantidade de ciclos necessários para as 1.000.000 repetições e em seguida dividindo por 1.000.000 obtemos o número de ciclos para apenas uma repetição da rotina. Assim é possível determinar em nanossegundos a quantidade de tempo que leva para a execução aproximada do código e enfim calcular a quantidade de repetições necessárias para cada uma das Threads.

Com a função blink\_led piscando a quantidade de tempo exata, basta fazer a thread ficar suspensa para completar seu período através da função tx\_thread\_sleep(), considerando que cada tick do ThreadX leva 10 ms, como configurado na inicialização do SO. Basta passar como parâmetro (Período \- Tempo de Execução) o valor em ms / 10\. Garantimos assim a execução correta de todos os períodos de execução.

**IMPLEMENTAÇÃO DAS ALTERNATIVAS DE ESCALONAMENTO**

a) Escalonamento por time-slice de 50 ms. Todas as tarefas com a mesma prioridade.  
→ time\_slice \= 5 e prioridade \= 1 para as 3 threads, configurados na função tx pthread\_create().

b) Escalonamento sem time-slice e sem preempção. Prioridades estabelecidas no passo 3\. A preempção pode ser evitada com o “preemption threshold” do ThreadX.  
→ TX\_NO\_TIME\_SLICE, preempt\_threshold \= 0 e prioridades 1, 2  e 3 respectivamente. 

c) Escalonamento preemptivo por prioridade.  
→ TX\_NO\_TIME\_SLICE, preempt\_threashold \= prioridade da tarefa e prioridades 1, 2  e 3 respectivamente. 

d) Implemente um Mutex compartilhado entre T1 e T3. No início de cada job estas tarefas devem solicitar este mutex e liberá-lo na metade do tempo de execução. Use mutex sem herança de prioridade. Observe o efeito na temporização das tarefas. Configurado na função tx\_mutex\_create()  
→ TX\_NO\_INHERIT.

e) Idem acima, mas com herança de prioridade.  
→ TX\_INHERIT.

## 8\. Configuração do projeto na IDE

Placa TM4C1294NCPDT em Device.  
“Use default compiler version 6” em Target.  
Define de Preprocessor Symbols em C/C++ “rvmdk PART\_TM4C1294NCPDT TARGET\_IS\_TM4C129\_RA2” e os Include Paths para as pastas da Tivaware e do ThreadX no computador.  
Stellaris ICDI em Debug.

## 9\. Teste e depuração

**TESTE DE TEMPO**

![img1.jpeg](img1.jpeg)

Como é possível notar pela imagem acima, para cada 1.000.000 execuções do loop da função blind\_led, temos um total de aproximadamente 53.005.767 ciclos de clock. Fazendo a divisão pelo número de clocks daria 53 ciclos por loop, que arredondamos para 50 deixando o números de repetições menos quebrados.

Então, para a tarefa 1 e considerando que a placa roda a um clock de 120 MHz, temos que os 300 ms equivalem a exatamente 300ms/(50 \* 8,333) ns \= 720000 repetições. A imagem abaixo mostra a medição da contagem de ciclos para a tarefa 1, que ficou na casa de 38.164.079 ciclos, que equivale a aproximadamente a 318 ms, dentro da margem de erro. A imagem abaixo mostra a medição do tempo de execução para a tarefa 1\.

![img2.jpeg](img2.jpeg)

Dito isso, para confirmar o que se era esperado das mudanças de escalonamento, foi observado o comportamento dos 3 LED’s da placa, sendo possível entender se a prática bate com a teoria.

**ANÁLISE DAS ALTERNATIVAS DE ESCALONAMENTO**

a) Escalonamento por time-slice de 50 ms.

Nos primeiros momentos as 3 threads alteram entre si de forma igual por conta do time\_slice de 50 ms e depois elas passam a não alternar em ordem, porque após os 50 ms quem é escolhida é a primeira na fila de prontas já que todas têm a mesma prioridade. Isso adiciona um atraso perceptível no tempo em que os LED’s ficam acesos piscando.   
No início 1 \- 2 \- 3 \- 1 \- 3 \- 1 \- 2 \- 3\.

b) Escalonamento sem time-slice e sem preempção

Agora as threads executam todo o seu tempo de execução sem serem interrompidas, porque não há preemption\_threshold. A thread 1 executa seu tempo acesa de 300ms e entra em suspensão (por 700 ms), a thread 2 executa seu tempo acesa de 500 ms e entra em suspensão (por 1000 ms), então a thread 3 executa seu tempo acesa de 800 ms mas a thread 1 nesse meio tempo acorda e apesar de ela ter maior prioridade, como não tem preempção, ela não é atendida até que a thread 3 execute seu tempo acesa e seja suspensa. Na visualização dos LED’s, esse efeito é mais difícil de ser notado já que o atraso é menor, mas ainda sim é possível perceber um leve atraso no tempo de execução do led.

c) Escalonamento preemptivo por prioridade.

Agora como há preempção por prioridade sempre que a thread 2 está executando e a thread 1 termina seu sleep ela é preempitada. E a thread 3 quando está executando é preempitada pelas threads 1 e 2 quando acordam antes do fim da sua execução. A visualização dos leds é dificultada pela troca rápida de escalonamento entre os LED’S, no entanto, podemos concluir que a thread 1 terá seu tempo de execução atendido pois ela sempre será escolhida no escalonamento quando sair da suspensão por causa da maior prioridade, já as outras tarefas demorarão mais para sua execução completa, já que precisam esperar a execução das tarefas de maior prioridade. 

d) Implemente um Mutex compartilhado entre T1 e T3. No início de cada job estas tarefas devem solicitar este mutex e liberá-lo na metade do tempo de execução. Use mutex sem herança de prioridade. Observe o efeito na temporização das tarefas.

Agora quando a thread 3 está na primeira metade da sua execução a thread 1 não pode preempitá-la, precisa esperar que ela libere o mutex para isso. Isso pode causar uma inversão de prioridade caso a thread 2 quisesse executar antes da thread 3 chegar na metade e então ela executaria porque sua prioridade é maior que a da 3 e a thread 1 ficaria esperando.    
No início : 1 \- 2 \- 3 (a thread 3 só para de executar na metade do tempo quando devolve o mutex, mesmo que a 1 tenha terminado antes) \- 1 \- 3 \- 2 \- 1

e) Idem acima, mas com herança de prioridade.

Agora quando a thread 3 está executando e a thread 1 pede pelo mutex, a thread 3 executa com a prioridade 1 para liberar o mutex mais rápido e não causar inversão de prioridade. Sobre a visualização dos LED’s, ela se manteve igual a da letra d), uma vez que a thread 3 teve que soltar o mutex na metade do caminho para thread 1 conseguir executar. Em ambos os casos, o período de execução das tarefas é afetado, esperando o recurso ser liberado para começar seu ciclo de execução.  
