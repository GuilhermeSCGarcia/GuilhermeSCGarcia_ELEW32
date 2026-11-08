# Documentação de Projeto – Parte 1 / CONOPS, Domínio do Problema, Especificação

Projeto: Filtro Passa-Baixas Parametrizado  
Autores: Guilherme de Souza Carneiro Garcia e Laura Knoll Garcia de Oliveira

Versão: Nov-2026

# Parte 1a – CONOPS

## 1 Introdução

O presente documento apresenta o Conceito de Operações (CONOPS) do sistema de Filtro Passa-Baixas Digital Parametrizado que tem como objetivo atenuar as componentes de frequência acima de uma frequência definida pelo usuário. O sistema permite escolher a frequência de corte, o que oferece flexibilidade sem a necessidade de modificar componentes físicos.   

Suas aplicações se concentram em duas frentes. No meio acadêmico, o sistema poderia ser utilizado por professores do ensino básico e superior na demonstração prática de conceitos de filtragem em laboratórios. No meio profissional poderia ser integrado por engenheiros como parte de projetos maiores das áreas de filtragem de biosinais, crossover ativo ou análise de vibrações. 

## 2 Descrição do Sistema

O sistema receberá como entrada um sinal analógico proveniente de um gerador de sinais, configurado pelo usuário. Esse sinal será digitalizado por meio de um Conversor Analógico-Digital e processado pelo filtro passa-baixas digital, cuja frequência será selecionada pelo usuário por meio da IHM do sistema. A interface do sistema mostrará ao usuário se o filtro está em uso e a frequência de corte selecionada, além das instruções de uso. O sinal filtrado será então convertido novamente para sinal analógico por um Conversor Digital-Analógico que será implementado por modulação por largura de pulso seguida de um filtro passa-baixas externo. A saída poderá ser visualizada por meio de um osciloscópio, permitindo ao usuário analisar as diferenças entre o sinal de entrada e de saída.  

O sistema deve ser operado em ambiente interno e sobre a bancada de laboratórios de eletrônica ou locais de desenvolvimento de projetos de engenharia (para uso profissional) onde haja disponibilidade de alimentação elétrica e ao gerador de ondas e osciloscópio. 

![Figura1.png](Figura1.png)
Figura 1

## 3 Interface com o Usuário

A interface com o usuário será feita preferencialmente por meio de uma tela, um joystick e dois botões.   
A tela apresentará informações sobre o filtro, como seu estado atual (ligado/ON ou desligado/OFF), a frequência de corte atual que será utilizada se o filtro estiver ligado, a faixa de frequências disponíveis e as informações sobre a operação da interface, como ilustrado na Figura 2\.  

A frequência de corte poderá ser ajustada para um valor entre 200 Hz e 6000 Hz, em passos de 100 Hz. Supondo que a interface disporá de um joystick, o usuário deve mover o joystick para a direita, aumentando o valor, ou para a esquerda, diminuindo o valor. Ao atingir os limites, o valor permanece inalterado. Caso não tenha, poderão ser usados 2 botões, um para aumentar e um para diminuir o valor.   

O “botão 1” será responsável por ligar e desligar o filtro, alternando o estado cada vez que é pressionado. Quando o filtro estiver desligado o sinal de entrada deverá ser repassado para a saída sem atenuação. O “botão 2” deverá ser pressionado depois que a frequência de corte for selecionada para iniciar a filtragem. 

![Figura2.jpeg](Figura2.jpeg) Figura 2

## 4 Identificação dos Stakeholders

Os stakeholders do sistema são tanto os usuários diretos como os demais envolvidos.   
Usuários: Professores (ensino básico e superior), alunos/estudantes e engenheiros.  
Outros: Equipe de desenvolvimento, professor orientador e instituição.   
Durante o desenvolvimento a equipe representa o engenheiro e os alunos e o professor orientador os docentes. 

## 5 Necessidades de Stakeholders

As necessidades dos Stakeholders são explicadas na tabela abaixo:

| ID | Necessidade | Stakeholder |
| :---- | :---- | :---- |
| N-01 | Demonstrar na prática o efeito da filtragem, comparando o sinal filtrado e o não filtrado.  | Professores |
| N-02 | Variar a frequência de corte sem alterar a estrutura física do sistema. | Professores e Equipe de desenvolvimento |
| N-03 | Operar o sistema de forma simples. | Professores e Engenheiros |
| N-04 | Compreender de forma interativa o efeito da frequência de corte no sinal. | Alunos |
| N-05 | Mostrar a relação entre filtragem e sistemas embarcados. (não..?) | Professores |
| N-06 | Integrar o filtro a sistemas maiores. | Engenheiros |
| N-07 | Ter requisitos documentados e verificáveis sobre o desenvolvimento. (não..?) | Equipe de desenvolvimento |
| N-08 | Desenvolver com o microcontrolador, software e equipamentos disponíveis. | Equipe de desenvolvimento |
| N-09 | Cumprir os pré-requisitos definidos/sugeridos pelo professor orientador. | Equipe de desenvolvimento |
| N-10 | Disponibilizar gerador de sinais, osciloscópio e laboratório. (não..?) | Instituição |
| N-11 | A filtragem do filtro desse ser correta do ponto de vista teórico.  | Professores, Engenheiros e Equipe de desenvolvimento |

Tabela 1

## 6 Cenários de Operação

Pré requisitos: Laboratório com bancada e acesso a alimentação elétrica, gerador de ondas, unidade de processamento, IHM (Interface Humano-Máquina), filtro passa-baixas externo e osciloscópio. 

Cenário 1: Operação básica

1. Conectar o Gerador de Sinais à unidade de processamento.  
2. Conectar a unidade de processamento ao filtro passa-baixas externo.  
3. Conectar o filtro passa-baixas externo ao osciloscópio.   
4. Conectar a IHM à unidade de processamento.  
5. Energizar os equipamentos.  
6. Aplicar um sinal no gerador de sinais de 0 a 3,3 V.  
7. Selecionar a opção Filtro: OFF com o “botão 1” se não estiver selecionada.  
8. Observar no osciloscópio se a forma de onda mostrada é igual a da entrada.   
9. Ligar o filtro (opção Filtro: ON) com o “botão 1”.  
10. Selecionar a frequência de corte desejada com o joystick/botões dentro da faixa especificada (200 Hz a 6000 Hz).  
11. Pressionar o “botão 2” para confirmar a frequência escolhida.  
12. Observar o efeito da atenuação no sinal de saída e comparar com a entrada.   
13. Repetir os passos 10 \- 12 quantas vezes julgar necessário, dependendo do objetivo do usuário.   
14. Quando terminar, desconectar os equipamentos da energia.  
15. Desconectar todos os equipamentos uns dos outros.   
    

Cenário 2: Situação anormal 1

1. Se IHM não funcionar OU se a forma de onda não aparecer no osciloscópio.  
2. Checar as conexões do sistema e as conexões com a energia.  
3. Testar novamente. 

Cenário 3: Situação anormal 2

1. Se a forma de onda apresentada nos passos 8 e/ou 12 não for a esperada.  
2. Checar as conexões do sistema.   
3. Testar novamente.  
4. Se o problema persistir, contatar os desenvolvedores do sistema. 

## Parte 1b – Domínio do Problema

Para a construção do Sistema Digital de Filtro Parametrizado, é necessário conhecer os conceitos por trás da construção de um filtro digital e de amostragem, além do processo de conversão analógica-digital e digital-analógica. Esses conceitos são apresentados nas seções abaixo:

### Teoria de amostragem e Frequência de Nyquist

Para qualquer sinal contínuo $x(t)$ ser lido por um dispositivo eletrônico, ele precisa ser discretizado, isto é, definir uma quantidade de vezes a qual queremos capturar o valor desse sinal em um intervalo de tempo definido. Precisamos de uma frequência de amostragem ${f}_{S}$ e a a cada instante  ${T}_{s\ }\ =\ \frac{1}{{f}_{s}}$ (chamado de período de amostragem), para instantes definidos em intervalos discretos $n*{T}_{s}$, o sinal assumirá a forma de $x[n]\ =\ x[n*{T}_{s}]$.  

Porém, não podemos escolher qualquer frequência de amostragem, pois de acordo com o Teorema de Nyquist-Shannon, para um sinal de tempo contínuo ser amostrado e perfeitamente reconstruído sem perdas de informação a taxa de amostragem tem que ser superior ao dobro de sua frequência mais alta, ou seja  ${f}_{s}\ >\ 2\ *\ {f}_{max}$, onde$\ {f}_{max}$ é a maior frequência sinal $x(t)$.

### Quantização 

A quantização do sinal refere-se ao ato de transformar o valor contínuo de um sinal de entrada em um conjunto finito de valores digitais. Dado um intervalo de tensão unipolar em Volts ${V}_{ref}$ que o sistema consegue monitorar, divide-se sobre a resolução ${2}^{N}$ níveis discretos, onde $N$ é a resolução de bits que o sistema consegue reter de informação. Temos então que cada número binário representa um passo da quantização $q\ =\ \frac{{V}_{ref}}{{2}^{N}}$.

### Deslocamento

O oscilamento de sinais costuma ocorrer em torno de uma referência de zero, assumindo valores negativos e positivos. No entanto, quando se trata de sistemas microcontrolados que leem valores unipolares numa faixa ${V}_{ref}$ de tensão e da conversão do sinal digital para o analógico modulado por largura de pulso, a representação negativa não é adequada para esses dispositivos, podendo gerar resultados inválidos para a modulação.  

É conveniente neste caso aplicar um deslocamento contínuo ao sinal amostrado via software, posicionado na metade da faixa de operação $\frac{{V}_{ref}}{2}$. Essa operação transforma a representação unipolar em uma centrada aproximadamente em 0\. O sinal passa por valores positivos e negativos, aproveita a faixa de processamento dos algoritmos de filtros digitais.

Ao final do processamento, precisamos redirecionar o deslocamento ao nível original para adequar o sinal à faixa de operação na saída do PWM, permitindo a reconstrução fiel do sinal de entrada.

### Filtros Digitais

Um filtro tem a função de alterar o conteúdo espectral de um sinal, mantendo inalteradas determinadas faixas de frequência, às quais chamamos de banda de passagem, e atenuar ou eliminar outras em relação a uma frequência de corte escolhida. A natureza do filtro digital depende do seu tipo, um filtro passa-baixas mantém intactas frequências que sejam mais baixas que a frequência de corte escolhida  ($f\ <{f}_{c}$) e atenua as frequências mais altas. Filtros passa-altas mantêm frequências mais altas ($f>{f}_{c}$) e atenuam as mais baixas, e filtros passa faixas permitem que uma determinada faixa de frequência passe inalterada, comumente chamado de banda de passagem.

#### Filtros FIR e IIR

**FIR (*Finite Impulse Response*):** Esse tipo de filtro funciona sob uma média móvel ponderada sob a amostra presente e as $M$ amostras passadas, onde $M$ é a ordem de filtro e $M+1$ é o número de coeficientes, o cálculo do sinal é dado por 

$y[n]\ =\ \sum\limits_{k\ =\ 0}^{M}\ {b}_{k}x[n-k]$

Cada coeficiente ${b}_{k}$ representa um ganho atribuído a amostra que foi capturado em k amostras atrás  $t\ =\ n{T}_{s}\ -\ k{T}_{s}$. Conforme o sinal percorre essa soma de atrasos, as componentes de frequência dentro da banda passante se somam em fase, enquanto as frequências na banda de rejeição se cancelam em interferência destrutiva.  

Para uma frequência normalizada ${\omega }_{c\ }=\ \frac{2\pi {f}_{c}}{{f}_{s}}$, os coeficientes ${b}_{k}$ são calculados a partir da resposta ao impulso, que corresponde a uma sinc aplicado sobre uma janela espectral de suavização como a janela de Hamming.

**Filtros IIR (*Infinite Impulse Response*):** A diferença para os filtros FIR é que essa abordagem reutiliza partes da saída anterior somada a entrada do sinal para calcular a saída:

$y[n]\ =\ \sum\limits_{k\ =\ 0}^{M}\ {b}_{k}x[n-k]\ -\ \sum\limits_{i\ =\ 0}^{N}\ {a}_{i}y[n-i]$

Atingindo atenuações acentuadas com menor número de coeficientes (por exemplo, filtros Butterworth em seções de 2ª ordem / biquads).

Em princípio, filtros FIR são mais fáceis de implementar e são sempre estáveis a um maior custo computacional, além de que apresentam um atraso constante, o que resulta em baixa distorção do sinal em toda sua banda. O filtro IIR embora apresente menos custo computacional, possui implementação mais complexa que os filtros FIR, risco de instabilidade em filtros de ordens elevadas assim como uma distorção de fase.  

Em ambas as abordagens, parametrizar o filtro consiste em recalcular ou atualizar o vetor de coeficientes sempre que o usuário altera a frequência de corte ${f}_{c}$ .

### Conversão Digital-Analógica por PWM e Filtro passa baixas externo

A modulação por largura de pulso *Pulse Width Modularization* consiste em qualquer técnica para representar um trem periódico de pulsos em onda retangular de período $T$. Um pulso PWM está sujeito a dois estados, um ativo em nível alto, e outro em nível baixo. Esses estados são representados em porcentagem total de $T$ e o que chamamos de ciclo de trabalho (*duty cycle, D*) é o total de porcentagem em nível alto. O PWM emula um sinal analógico através do controle do ciclo de trabalho, alterando a proporção dos tempos do sinal em nível alto e baixo. Com isso é possível obter a extração do valor médio do trem de pulsos, considerando uma amplitude de alimentação ${V}_{ref}$, o valor médio de tensão é linearmente proporcional o ciclo de trabalho do sinal   
${V}_{méd}={V}_{ref}\cdot D$

(onde $D$ é o ciclo de trabalho, variando de 0 a 1 ou de 0% a 100%).    

Assim, podemos mapear cada amostra discreta $y[n]$ processada pelo sistema a um ciclo de trabalho correspondente. A resolução da amplitude do sinal reconstruída é limitado pela granularidade com que a base de tempo do microcontrolador divide o período da onda.  

Por fim, o sistema possui um circuito RC analógico de primeira ordem de 6dB/oitava e frequência de corte ${f}_{c}$ em cerca de 12 kHz. Sua função primária é atenuar as componentes espectrais em torno da frequência que fazemos o chaveamento, preservando a componente de interesse no sinal de saída. Para que isso funcione na prática, a frequência do PWM (${f}_{pwm}$) precisa ser muito mais alta que esses 12 kHz para ser eliminada pelo capacitor, mas a escolha desse valor esbarra diretamente na resolução em bits do sinal reconstruído: 

${N}_{bits}={\log }_{2}\left({\frac{{f}_{clock}}{{f}_{pwm}}}\right)$

Ou seja, existe um compromisso direto entre a frequência do PWM e a qualidade da onda, já que se escolhermos uma frequência de chaveamento alta demais, sobram menos pulsos do clock da placa dentro de cada período, diminuindo a resolução em bits. Por outro lado, se a frequência for baixa demais e ficar perto dos 12 kHz, o circuito RC não consegue filtrar a onda quadrada direito. Por isso, escolher uma frequência de PWM na faixa de 120 kHz a 240 kHz é o ideal para a melhor qualidade no resultado final.

Como consequência de sua utilização a faixa da frequência de corte do sistema é diretamente influenciado por sua utilização, a função de transferência ${H}_{PB}$ determina a faixa da frequência de corte escolhida para o sistema (em porcentagem):

$|{H}_{PB}(f){|}_{%}\ =\frac{100%}{\sqrt{1+(\frac{f}{{f}_{c}}{)}^{2}}}{\ }$

Considerando os valores para frequência $f$ :

| ${}$$f$ (Hz) | ${}$$|{H}_{PB}(f){|}_{%}$ (dB) |
| :---: | :---: |
| 100 | 99,99 (-0,0003) |
| 6000 | 89,4 (-1,0) |
| 8000 | 83,2 (-1,6) |
| ${f}_{c}$ | 70,7 (-3) |

Tabela 2

# Parte 1c – Especificação

## 1 Introdução

Está sessão formaliza os requisitos funcionais, não funcionais e restrições do sistema de Filtro Passa-Baixas Parametrizado. Cada um dos requisitos apresenta um identificador único e pode ser verificado com testes em bancada.

## 2 Estrutura do Sistema

O sistema deverá ser composto por uma unidade de processamento, uma IHM e um filtro passa-baixas externo, e se conectará a dois equipamentos: um gerador de sinais e um osciloscópio, conforme a Figura 3\.   
A unidade de processamento receberá o sinal analógico e devolverá um sinal PWM, a especificação que necessitamos que será detalhada a seguir pode ser observada na Figura 4\.  
Dentro dela, será necessário existir um módulo conversor analógico-digital que amostre o sinal da entrada e o converta em amostras digitais, um módulo de filtragem que será desenvolvido e que aplicará ou não a filtragem segundo a frequência de corte fornecida pelos sinais de entrada da IHM e que enviará informações para serem exibidas em uma tela da IHM e um módulo PWM que gerará na saída um sinal modulado em largura de pulso a partir das amostras filtradas.   
A IHM não faz nenhum tipo de processamento, ela apenas repassará para a unidade de processamento o informações de entrada e receberá sinais a serem exibidos na tela.   
O filtro passa-baixas externo será responsável por reconstituir o sinal analógico para o osciloscópio e será passivo de primeira ordem com frequência de corte de 12 kHz. Junto com o módulo PWM forma o conversor digital-analógico do sistema.   
O gerador de sinais e o osciloscópio não fazem parte do desenvolvimento do sistema, mas são essenciais para seu teste e funcionamento, permitindo aplicar um sinal ao sistema e observar a saída. 

![Figura3.png](Figura3.jpeg)
Figura 3

![Figura4.png](Figura4.jpeg)
Figura 4

## 3 Especificação Funcional

| ID | Descrição | Origem |
| :---: | :---: | :---: |
| RF-01 | O sistema deve disponibilizar continuamente um sinal analógico unipolar. | N-01, N-06 |
| RF-02 | O sistema deve disponibilizar dois tipos de modo de operação. | N-01, N-04 |
| RF-02.1 | Deve existir Modo Passa Baixas ativado. | N-01, N-04 |
| RF-02.2 | Deve existir Modo Passa Baixas desativado | N-01, N-04 |
| RF-03 | No modo desativado o sistema não deve aplicar filtragem no sinal. | N-01 |
| RF-04 | No modo Passa Baixas, o sistema deve processar o sinal utilizando uma técnica de filtragem digital. | N-01, N-04 |
| RF-05 | O sistema deve permitir ao usuário selecionar uma frequência de corte dentro da faixa do RNF-06 e seguindo RNF-07 e RNF-08. | N-02, N-04 |
| RF-06 | O sistema deve converter o sinal digital em um sinal analógico contínuo no tempo. | N-01, N-06 |
| RF-07 | O sistema deve aplicar a configuração escolhida pelo usuário, quando o botão de confirmar for pressionado, em tempo de execução sem travar o sistema especificado no RNF-11. | N-03, N-04 |
| RF-08 | O sistema deve limitar resultados matemáticos proveniente do processamento ao limite máximo e mínimo antes da conversão do sinal em formato analógico, impedindo que o resultado sofra um transbordamento numérico. | N-01, N-11 |
| RF-09 | O sistema deve inicializar no modo desativado e com a frequência de corte em 200 Hz. | N-03 |

Tabela 3

### 3.1 Especificação da Interface com o Usuário  

| ID | Descrição | Origem |
| :---: | ----- | :---: |
| RFUI-01 | A interface de usuário deve exibir se o filtro passa-baixas está ativado ou desativado. | N-03 |
| RFUI-02 | A interface de usuário deve exibir a frequência de corte atual e a faixa permitida. |  N-03 |
| RFUI-03 | A interface de usuário deve exibir as instruções de utilização. | N-03 |
| RFUI-04 | Deve haver um botão para fazer o usuário alternar entre o modo ativado e desativado. | N-01, N-03 |
| RFUI-05 | Deve haver um botão para o usuário confirmar a frequência de corte exibida no display e iniciar a filtragem. | N-03 |
| RFUI-06 | Deve haver um dispositivo/botões para o usuário conseguir alterar o valor numérico da frequência de corte sem digitá-lo.  | N-02, N-03 |

Tabela 4

## 4 Especificação Não Funcional

| ID | Descrição | Origem |
| :---: | :---: | :---: |
| RNF-01 | O sinal analógico deve operar na faixa de 0 a 3,3 V. | N-06 |
| RNF-02 | A taxa de amostragem do sinal deve operar numa taxa fixa de 32 kHz. | N-11 |
| RNF-03 | O estágio de conversão analógico-digital deve possuir uma resolução mínima de 12 bits.  | N-11 |
| RNF-04 | O estágio para a reconstrução do sinal analógico deve incorporar um filtro passa-baixas passivo de primeira ordem com frequência de corte de 12 kHz. | N-09 |
| RNF-05 |  O estágio de geração de saída deve possuir resolução equivalente mínima de 8 bits. | N-11 |
| RNF-06 | As frequências de corte devem operar em uma faixa de 200 Hz até 6000 Hz. | N-02 |
| RNF-07 | A frequência de corte deve ser aumentada ou diminuída em passos fixos de 100 Hz. | N-02, N-03 |
| RNF-08 | Se o usuário tentar ultrapassar o limite das frequências, a frequência deve permanecer inalterada no valor limite.  | N-02 |
| RNF-09 | Com o filtro ativado, sinais situados a uma oitava dentro da banda de rejeição  ($2*f\geq {f}_{c}$) devem sofrer atenuação mínima de 20 dB em relação a banda passante. | N-01, N-11 |
| RNF-10 | Com o filtro desativado, a relação de amplitude entre a entrada e a saída deve ser  ≤ 1 dB na faixa entre 200 Hz a 6000 Hz. | N-01, N-11 |
| RNF-11 | O tempo decorrido entre a ação do usuário com os dispositivos físicos e a resposta visual deve ser menor que 200ms. | N-04, N-06 |

Tabela 5

## 5 Restrições

As restrições são apresentadas na seguinte tabela.

| ID | Restrição | Origem |
| :---- | :---- | :---- |
| RC-01 | O sistema deve ser implementado com a placa Tiva TM4C1294NCPDTI, o kit BoosterPack disponibilizado e o ambiente de desenvolvimento Keil. | N-08, N-09 |
| RC-02 | O DAC deve ser implementado por um PWM \+ filtro passa-baixas externo passivo de primeira ordem com frequência de corte de 12 kHz. | N-09 |
| RC-03 | Prazos estipulados para a entrega das documentações solicitadas e do desenvolvimento do sistema devem ser cumpridos.  | N-09 |
| RC-04 | A conversão A/D deve usar o conversor interno da unidade de processamento.  | N-09 |
| RC-05 | A geração da saída deve usar o módulo PWM do microcontrolador.  | N-09 |

Tabela 6
