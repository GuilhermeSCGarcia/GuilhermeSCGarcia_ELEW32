# **Relatório Lab4A e Lab4B**

## Sumário

- [1. Introdução](#1-introdução)
- [2. Planejamento das fases do processo de desenvolvimento](#2-planejamento-das-fases-do-processo-de-desenvolvimento)
- [3. Definição do problema a ser resolvido](#3-definição-do-problema-a-ser-resolvido)
- [4. Especificação da solução](#4-especificação-da-solução)
- [5. Estudo da plataforma de HW (placa Tiva e seu processador)](#5-estudo-da-plataforma-de-hw)
- [6. Estudo da plataforma de SW](#6-estudo-da-plataforma-de-sw)
- [7. Projeto (design) da solução](#7-projeto-design-da-solução)
- [8. Configuração do projeto na IDE (Keil uVision)](#8-configuração-do-projeto-na-ide-keil-uvision)
- [9. Teste e depuração](#9-teste-e-depuração)

## **1 . Introdução**

Esse é o relatório do laboratório 4 da disciplina de Sistemas Embarcados. Nesse experimento, iremos interagir com alguns periféricos da placa educacional BoosterPack MKII: um analógico joystick com 2 eixos, e 3 leds RGB multicolorido, além do UART para a comunicação com o computador. Também iremos medir o tempo e comparar cada uma das técnicas para gerar um pulsos, sendo elas assembly, C e C \+ Tivaware. 

O objetivo desse experimento é aprofundar o conhecimento nas técnicas de interação da placa TM4C1294CNPDT com o BoosterPack, assim como com os periféricos. Além disso, conhecer os efeitos de se fazer um algoritmo de pulsos usando o Systick com 3 diferentes técnicas. 

## **2\. Planejamento das fases do processo de desenvolvimento**

**PRÉ-LABORATÓRIO**

1. Criar na pasta do lab 4, duas pastas separadas para cada parte do laboratório (A e B)  
2. Configurar a porta de comunicação UART para mostrar os valores lidos vindos dos periféricos.

**PARTE A:**

1. Entender a leitura do analógica do Joystick, do botão e dois eixos.  
2. Ler o pressionamento do botão do Joystick.  
3. Mostrar na comunicação o estado do pressionamento.  
4. Ler o valor do Joystick na posição horizontal (Eixo X).  
5. Mostrar na comunicação a posição horizontal.  
6. Ler o valor do Joystick na posição vertical (Eixo Y).  
7. Mostrar na comunicação a posição vertical.  
8. Entender a comunicação com os 3 leds RGB.  
9. Mandar uma leitura para os 3 leds.  
10. Converter a posição do analógico em valor para a leitura no LED.  
11. Integrar os dois periféricos.

 

**PARTE B:**

1. Configurar a comunicação com o LED1 com o Tivaware.   
2. Implementar um algoritmo assembly para geração de 1000 pulsos no LED1.  
3. Medir o seu desempenho e selecionar a variável resultante no watch 1\.   
4. Implementar um algoritmo em C para a geração de 1000 pulsos no LED1.  
5. Medir o seu desempenho e selecionar a variável resultante no watch 1\.  
6. Implementar um algoritmo em C \+ tivaware de geração de 1000 pulsos no LED1.  
7. Medir o seu desempenho e selecionar a variável resultante no watch 1\.  
8. Comparar os resultados.

## **3\. Definição do problema a ser resolvido**

O problema que queremos resolver na parte A do Lab4 é usar a posição horizontal e vertical do analógico do periférico BoosterPack MK II para mandar um padrão de sinais para os LEDS RGB e acendê-los de acordo com o estado dessas variáveis, informando isso ao usuário.

Na parte B, queremos implementar a geração de pulsos no LED1 com 3 diferentes técnicas para entender qual leva mais tempo e qual é mais rápida. 

## **4\. Especificação da solução**

A solução a ser implementada para a parte A consiste em usar o recurso de conversão analógica/digital da placa para ler a posição horizontal e vertical do analógico, e usar a leitura digital para ler o botão do analógico. Usando esses dados, conseguimos fazer um procedimento baseado na posição do analógico e do botão para acender os leds RGB. Por fim, informamos ao usuário sobre a posição do analógico, o estado do botão e os LEDS através de uma comunicação UART com o computador, a cada 200 ms .

A solução a ser implementada para a parte B consiste em no arquivo principal em C, inicializar o clock em seu valor máximo para alcançar a máxima frequência,  inicializar a porta do LED1 e em seguida implementar uma função em assembly que ligue e desligue o LED1 num for de 1000 vezes. Na sequência, será implementada a mesma função em C e em C \+ Tivaware. Partindo do baixo para o alto nível. 

## **5\. Estudo da plataforma de HW** 

Precisamos entender alguns aspectos importantes a respeito da arquitetura da placa, do BoosterPack MKII e do Cortex-M4:

**Systick**

O Systick é um periférico interno, um contador de 24 bits que tem reload e que serve para fazer contagens e gerar interrupções, esse recurso é indispensável para que consigamos contar 1 ms. Considerando o clock configurado de 120MHz, precisamos que conte 120000 ciclos, assim podemos gerar uma interrupção para fazer as informações serem mostradas na tela a cada 1 ms. 

**UART**

A comunicação UART é feita pelas portas RX e TX, servindo como uma interface serial assíncrona para comunicação entre o microcontrolador e o computador. A UART é configurada para transmissão e/ou recepção através dos bits TXE e RXE do registrador de controle da UART (UARTCTL).

**Joystick: como é a conexão entre Cortex-M e o Joystick ?**

A conexão entre o Córtex-M e o Joystick não é feita diretamente, pois o analógico transmite um sinal analógico para o pino, proveniente dos resistores internos que fazem a tensão variar conforme o mexemos. Para fazer essa integração, ativamos o conversor A/D presente na Tiva. A placa possui um módulo de conversão que tem uma resolução de 12-bits e suporta até 20 canais e possui um sequenciador, que é um módulo programável que faz a conversão dos sinais registrados nos pinos da placa de maneira automática, sem precisar reconfigurar algum parâmetro no processador.

Por fim, o botão da analógico JoyStick funciona por GPIO, o qual queremos fazer uma leitura de nível que se encontra, ALTO ou BAIXO. A conexão é feita pela placa Tiva, onde é possível configurar o tipo de resistor.

**LED RGB: como é a conexão entre Cortex-M e o LED RGB ?** 

Assim como o botão do analógico Joystick, os LEDS RGB também funcionam como GPIO. Existe um pino responsável por cada um desses LEDS, que determina que ele estará aceso com um sinal ALTO e apagado com um sinal BAIXO. Nesse caso, os pinos precisam ser configurados como saídas, por intermédio da placa Tiva. 

**Quais sinais do processador se conectam a quais sinais da BoosterPack quando esta está inserida na posição Booster Pack 1?**

Colocaremos na tabela a seguir o nome original da entrada, e onde ela está localizada nos pinos da Tiva:

| Sinal na BoosterPack MKII | Conector / Pino Físico | Sinal / Pino do TM4C1294 | Função do Sinal no Projeto |
| :---- | :---- | :---- | :---- |
| JOYSTICK, HOR(X) | Conector J1 (pino 2\) | PE4 (AIN9) | Entrada Analógica Eixo X |
| JOYSTICK, SELECT | Conector J1 (pino 5\) | PC6 (GPIO) | Entrada Digital Botão (Pull-Up) |
| JOYSTICK, VER(Y) | Conector J3 (pino 26\) | PE3 (AIN0) | Entrada Analógica Eixo Y |
| RGB\_LED, RED | Conector J4 (pino 39\) | PF2 (GPIO) | Saída Digital LED Vermelho |
| RGB\_LED, GRN | Conector J4 (pino 38\) | PF3 (GPIO) | Saída Digital LED Verde |
| RGB\_LED, BLU | Conector J4 (pino 37\) | PG0 (GPIO) | Saída Digital LED Azul |

**Quais pinos do processador são usados para cada interface e como devem ser configurados para correta operação dos periféricos em uso neste projeto ?** 

**Joystick:**

Para usar o joystick, precisamos configurar a porta E como saída analógica digital,  para que seja possível o módulo conversor ler os valores do pino E4 e E3.

Além disso, precisamos configurar a porta C como GPIO digital como input, configurando um resistor pull up para o funcionamento correto e não deixar o valor no lido pelo processador flutuando, lemos o pino PC6.

**LEDS RGB:**

Para mandar um sinal digital nos leds RGB, precisamos configurar as portas F e G como GPIO digital como modo output, assim é possível escrever um nessas portas de acordo com o padrão de cores que a gente quer emitir, sendo PF2 para vermelho, PF3 para verde e G0 para a cor azul .

O diagrama de blocos abaixo representa a ligação da BoosterPack MKII com a Tiva:

![image6.png](image6.jpg)

**Cycle Counter and Related Timers (CYCCNT):** 

Esse registrador incrementa a cada ciclo de clock e decidimos usá-lo novamente para poder medir e comparar o tempo das funções implementadas na parte B. Para isso criamos uma função chamada DWTinit() em DWT\_innit.c, a qual inicializa os registradores do Cortex-M4 para suportar a contagem, ligar os módulos de depuração e habilitar o registrador de contagem CYCNT. 

**Frequência do clock** 

Utilizamos o clock de 120MHz por meio do PLL (Phase-Locked Loop) visto que essa é a maior frequência que a placa suporta. 

**LED1**

O LED1 que já tinha sido utilizado em outros laboratórios estava como sempre conectado na porta N e no pino 1 e que sua lógica é positiva (1 para acesso e 0 para apagado). 

## **6\. Estudo da plataforma de SW**

**Inicialização:**

As funções descritas aqui são de uso geral no sistema, e precisam ser chamadas antes de qualquer operação para que as outras funções possam funcionar, as quais são essenciais para o funcionamento dos periféricos.

* SysCtlPeripheralEnable (uint32\_t ui32Peripheral) Habilitar o clock no periférico específico.  
* SysCtlPeripheralReady (uint32\_t ui32Peripheral) Determina se o periférico está pronto para uso.

**GPIO:**

As funções de GPIO seguem uma ordem lógica para a ativação.

* GPIOPinTypeGPIOOutput(uint32\_t ui32Port, uint8\_t ui8Pins)  Essa função serve para definir a porta (primeiro parâmetro) e o pino específico (segundo parâmetro) como saída(s).  
* GPIOPinWrite (uint32\_t ui32Port,uint8\_t ui8Pins,uint8\_t ui8Val) Essa função serve para escrever um valor na porta especificada.   
* GPIOPinRead (uint32\_t ui32Port, uint8\_t ui8Pins) Essa função serve para ler o valor da porta especificada.   
* GPIODirModeSet (uint32\_t ui32Port, uint8\_t ui8Pins, uint32\_t ui32PinIO)  Essa função serve para definir um pino como input ou output, fornecemos a porta base, os pinos e o tipo de função nos parâmetros.  
* GPIOPadConfigSet (uint32\_t ui32Port, uint8\_t ui8Pins, uint32\_t ui32Strength, uint32\_t ui32PinType) Essa função serve para configurar as propriedades elétricas do pad do pino, tal como capacidade da corrente e o tipo de resistor pull-up interno da porta GPIO.  
* GPIOPinConfigure (uint32\_t ui32PinConfig) Esse função configura funções alternativas no pino, importante para mudar a configuração para UART.  
* void GPIOPinTypeUART(uint32\_t ui32Port, uint8\_t ui8Pins) Essa função serve para configurar uma porta base para funcionar como UART, assim como os pinos que queremos selecionar.

**ENTRADAS ANALÓGICAS (ADC):**

Listando as funções de inicialização do dispositivo conversor na ordem que serão executadas, seguindo como exemplo o código de exemplo no manual do TivaWare

* ADCSequenceConfigure (uint32\_t ui32Base, uint32\_t ui32SequenceNum, uint32\_t ui32Trigger, uint32\_t ui32Priority) Configura um sequenciador de amostras para o conversor analógico, indicamos o dispositivo base, o tipo de sequenciador escolhido, o tipo de evento que vai ativar a amostragem e a prioridade do sequenciador.  
* ADCSequenceStepConfigure (uint32\_t ui32Base, uint32\_t ui32SequenceNum, uint32\_t ui32Step, uint32\_t ui32Config) Configura a ordem a qual iremos fazer essa leitura, escolhendo o dispositivo base, os passos que vamos tomar e no final as flags de configuração que determinam como a forma com que serão dados os passos.  
* ADCSequenceEnable (uint32\_t ui32Base, uint32\_t ui32SequenceNum) Habilita a leitura no dispositivo base e o número de sequência.  
* ADCProcessorTrigger (uint32\_t ui32Base, uint32\_t ui32SequenceNum) Ativa o sequenciador para fazer a leitura nos pinos escolhidos.  
* ADCIntStatus (uint32\_t ui32Base, uint32\_t ui32SequenceNum, bool bMasked) Da o status da leitura, para saber se foram feitas todas as conversões no sequenciador do dispositivo base.  
* ADCSequenceDataGet (uint32\_t ui32Base, uint32\_t ui32SequenceNum, uint32\_t \*pui32Buffer) Faz a captura das amostras pelo sequenciador do dispositivo base, através de um buffer na memória.  
* ADCIntClear (uint32\_t ui32Base, uint32\_t ui32SequenceNum) Limpa o ACK de leitura, para permitir ativar nos leituras.

**UART:**

* ConfigureUART(void) Função que chama a rotina para fazer a configuração uart.  
* UARTStdioConfig (uint32\_t ui32PortNum, uint32\_t ui32Baud, uint32\_t ui32SrcClock) Função da biblioteca uartstdio que habilita a comunicação UART, tendo parâmetros como a configurando porta, baud rate e clock do sistema.  
* UARTStdioConfig (uint32\_t ui32PortNum, uint32\_t ui32Baud, uint32\_t ui32SrcClock) Função que serve para mandar caracteres para uma porta uart, similar a biblioteca padrão.

**Clock e SYSTICK:**

* SysCtlClockFreqSet (uint32\_t ui32Config, uint32\_t ui32SysClock) Configura o clock do sistema, escolhemos se usaremos o PLL e ajustando a frequência central.   
* SysTickPeriodSet (uint32\_t ui32Period) Configure a frequência de operação do Systick.  
* IntPrioritySet (uint32\_t ui32Interrupt, uint8\_t ui8Priority) Configura a prioridade de uma interrupção.  
* SysTickIntEnable (void) Habilita a interrupção do Systick.  
* SysTickEnable (void) Habilita a contagem do Systick.  
* IntMasterEnable (void) Habilita interrupções do processador. 

## **7\. Projeto (design) da solução**

O projeto leva em consideração a seguinte regra: precisamos a cada 200ms, fazer uma leitura dos GPIO e ativar o sequenciador do dispositivo conversor analógico para fazer a leitura requisitada. Então primeiramente fazemos as configurações iniciais, aqui a velocidade de clock não será um fator crítico, então será usado a configuração base do projeto de exemplo, 120MHz, através da função SysCtlClockFreqSet.

Logo após a configuração do clock do dispositivo, rodamos rotinas que fazem as configurações dos dispositivos. DisplaySetup() oriunda do projeto base, é usado para configurar o display TFT do BoosterPack MK2, mas o qual não usaremos.

Todas as funções de inicialização abaixo irão dispor de duas funções padrão, SysCtlPeripheralEnable que habilita o liga o periférico, já que todos por padrão vem desativados, e o SysCtlPeripheralReady, que consulta a flag de inicialização do dispositivo e avisa se ele já está pronto para uso.  

A função ADCInnit() roda a rotina de inicialização do dispositivo que faz a conversão da leitura digital para analógica, ela usa as funções destacadas no capítulo de estudo da plataforma de hardware. Como são dois valores que precisamos ler, da posição vertical e da posição horizontal, presentes no analógico, ativamos a função digital para usar eles no ADC com GPIOPinTypeADC. Ligamos o ADC0 com o ADCSequenceConfigure, para que funcione através de software, já que queremos fazer a leitura na main. O ADCSequenceStepConfigure configura uma ordem de leitura, aqui escolhemos ler primeiro o eixo horizontal e depois o eixo vertical, onde configuramos as flags para que ele possa terminar a leitura ADC e carregar o valor  num buffer. Por fim ativamos a leitura dos pinos com ADCSequenceEnable.

A função UARTInnit(), proveniente de outros labs, ativa a comunicação uart, GPIOPinConfigure para configurar os pinos da porta A para que tenham a função TX/RX na comunicação e a UARTStdioConfig faz toda a configuração de comunicação no canal 0\.

A função JoyStickButtonInnit() habilita as configuraçõe de GPIO para o botão do analógico Joystick, GPIODirModeSet seleciona que o pino do botão vai ser configurado como input, e GPIOPadConfigSet configura a força de corrente e o tipo de resistor, no caso do lab como o botão funciona por lógica negativa.

A função RBG\_Leds\_Innit() habilita o GPIO para os LED RGB, que usa MAP\_GPIOPinTypeGPIOOutput para fazer a configuração dos pinos como output.

Precisamos garantir que a cada 200 ms, teremos uma leitura dos dados no periférico do BoosterPack MK2, então faremos a configuração do Systick para ativar uma interrupção a cada 1ms com SysTickPeriodSet. Configurando sua prioridade com IntPrioritySet, habilitamos sua interrupção com SysTickIntEnable e sua contagem SysTickEnable. A ideia do Systick é incrementar um contador que após 200 contagens, ativa uma flag no função main que rode os códigos de leitura dos dispositivos.

**LÓGICA DA FUNÇÃO MAIN**

O código terá uma flag que controlará a leitura dos dispositivos e mostrará na comunicação UART. A cada 200 ms, essa flag é ativada, então na main iniciaremos a leitura dos dispositivos, mas para garantir que o Systick não começe a contar novamente, teremos outra flag que impede o Systick enquanto faz as operações de leitura do ADC e print na UART. Quando a flag é ativada, iniciamos o processo de amostragem dos pinos com ADCProcessorTrigger, a função ADCIntStatus aguardará o fim da operação e por fim ADCIntClear desligaram o ACK do ADC0. Após isso, será possível armazenar os valores amostrados dos pinos num buffer e esses valores podem ser guardados em uma variável para ser mostrado no display.

Depois, leremos o valor do botão digital do analógico com GPIOPinRead para ler o valor do pino, e com todos esse valores é possível fazer uma lógica para acender os leds.

A função **setRGBLights** funcionará da seguinte maneira: caso o botão esteja pressionado, os leds ficarão desligados. Se o botão do analógico não estiver pressionado, então calcularemos a distância entre o centro do analógico até a borda, e dividiremos essa distância em 7 partes iguais, uma para cada combinação de padrão de leds (uma vez que temos até 8 combinações possíveis, e uma já está atribuída ao botão). Então a menor distância vai receber o valor 001, seguindo a ordem RGB(R=0, G=0, B=1). Quanto maior a distância, iremos atribuir combinações diferentes aos leds, seguindo a ordem crescente na contagem dos bits, ou seja, teríamos o valor R=0,G=1,B=0, até atingir a maior distância do centro do analógico, onde o valor final é R=1, G=1, B=1. Escrevemos esses valores nos leds com GPIOPinWrite, a tabela abaixo descreve o funcionamento dos leds.

| Valor  | LED (R, G, B) | Faixa de Distância | Cor |
| :---: | :---: | :---: | :---: |
| 0 | (0, 0, 0\) | \- | Apagado |
| 1 | (0, 0, 1\) | dist\<512 | Azul |
| 2 | (0, 1, 0\) | 512≤dist\<768 | Verde |
| 3 | (0, 1, 1\) | 768≤dist\<1024 | Ciano |
| 4 | (1, 0, 0\) | 1024≤dist\<1280 | Vermelho |
| 5 | (1, 0, 1\) | 1280≤dist\<1536 | Magenta |
| 6 | (1, 1, 0\) | 1536≤dist\<1792 | Amarelo |
| 7 | (1, 1, 1\) | dist≥1792 | Branco |

Guardados os valores convertidos de posição, do botão e os valores escolhidos nos LEDS, mostraremos essas informações no console UART, por meio UARTprintf. Por fim, zeramos a flag que habilita a função da main, até o Systick contar novamente os 200ms.

O fluxograma abaixo descreve o funcionamento da rotina para ler o valores e fazer a ativação dos leds, que foi separado em duas imagens, uma com o fluxograma principal do código, e o outro com a lógica para acender os LEDS. 

![](Diagramas%20mermaid/fluxoprincipal.png)![](Diagramas%20mermaid/setRGB.png)![](Diagramas%20mermaid/showUart.png)

Na parte B na função main() são usadas as funções citadas anteriormente para habilitar o clock de 120MHz e para habilitar a porta PN0 para uso. Em seguida é inicializado o DWT e o valor de DWT\_CYCNT é armazenado em variáveis antes e depois da chamada de cada uma das funções de geração de pulsos, assim como o valor correspondente em ms. Essas variáveis foram fixadas no Watch 1 para que seus valores pudessem ser acessados para análise. 

Na função mil\_pulsos\_assembly() foi implementado um loop de 1000 iterações com o BLO e em cada iteração o LED é acendido e apagado. Na função mil\_pulsos\_C() e na mil\_pulsos\_tiva() o procedimento é exatamente o mesmo, se diferenciando apenas pelo acesso direto às variáveis e pelo for direto invés do BLO. 

## **8\. Configuração do projeto na IDE (Keil uVision).**

Placa TM4C1294NCPDT em Device.

“Use default compiler version 6” em Target.

Define de Preprocessor Symbols em C/C++ “rvmdk PART\_TM4C1294NCPDT TARGET\_IS\_TM4C129\_RA2” e os Include Paths para as pastas da Tivaware no computador.

Stellaris ICDI em Debug.

No Lab A temos a inclusão da biblioteca grlib, já que foi usado como base o código exemplo do uso do display disponibilizado pelo professor

## **9\. Teste e depuração.**

**PARTE A:**

**Systick:** O funcionamento correto Systick é evidenciado pela debug do keil, colocando um breakpoint no início da função main e conferindo os valores nos registradores de controle:

![image8.png](image8.png)

Como mostra a imagem acima, temos exatamente 0x0001D4BF = 119999, com um clock de 120MHz, que confirma a contagem para 1ms 119999 + 1 = 120000, assim como os valores de flag em ENABLE, TICKINT e CLK SOURCE. Logo temos certeza que o Systick conta exatos 1ms, e com isso garantimos uma contagem segura de 200ms com variáveis de controle.

Além disso, garantimos que o vetor de exceções não fique na memória RAM, mas sim na FLASH.

**FUNCIONAMENTO:**

Para assegurar o real funcionamento do dispositivo, imprimimos valores das variáveis no console UART, da posição horizontal e vertical do analógico Joystick, com as variáveis joyXAxis e joyYAxis, respectivamente, o valor do botão, com joyStickButtonFlag e os valores que serão escritos nos pinos dos LED RGB, redFlag, greenFlag e blueFlag.

Foi feita uma inspeção visual dos valores mostrados no console, testado os extremos dos dois eixos, vertical e horizontal, com valores chegando bem próximos ao limite da amostragem (4095). O estado do botão analógico do Joystick desliga a luz do led quando é apertado e as luzes vão variando conforme a tabela:

| Valor  | LED (R, G, B) | Faixa de Distância | Cor |
| :---: | :---: | :---: | :---: |
| 0 | (0, 0, 0\) | \- | Apagado |
| 1 | (0, 0, 1\) | dist\<512 | Azul |
| 2 | (0, 1, 0\) | 512≤dist\<768 | Verde |
| 3 | (0, 1, 1\) | 768≤dist\<1024 | Ciano |
| 4 | (1, 0, 0\) | 1024≤dist\<1280 | Vermelho |
| 5 | (1, 0, 1\) | 1280≤dist\<1536 | Magenta |
| 6 | (1, 1, 0\) | 1536≤dist\<1792 | Amarelo |
| 7 | (1, 1, 1\) | dist≥1792 | Branco |

**PARTE B:**

Resultados

![](../Lab4b/tempo_execucao.png)

Fazendo a comparação, percebe-se que a função mais rápida é a feita em assembly com 6049 clocks e 0,05 ms seguida pela função feita em C com 21034 clocks e 0,18 ms e por último pela função feita com C + Tivaware com 71053 clocks e 0,59 ms. Essa diferença grande se dá porque no baixo nível é possível controlar quais instruções serão executadas e diminuir esse número o máximo possível, diferentemente do C que ao ser traduzido para assembly pode acabar se transformando em um número maior de instruções e da biblioteca Tivaware que por utilizar chamadas de funções adiciona ainda mais instruções do que o C. 
