# Laboratório 1

**4. Verifique o funcionamento deste código. Entenda o que está sendo feito.**

Este é um programa para fazer os 4 LEDs da placa acenderem de dois modos diferentes.
Primeiramente, ele configura o timer interno da placa para 1ms, que nesse caso, serve para habilitar a função de Delay(). Depois, configura valores padrão para as variáveis de índice (idx), direção (dir) e botões (btns) e faz a inicialização dos LEDS e dos botões.

1. **Modo automático:** Quando nenhum botão é pressionado, o programa faz com que cada LED acenda por 200 ms e depois se apague mas em uma sequência bem definida, acendendo primeiro o da extrema esquerda (LED 0), depois o LED 1, o LED 2 e por último o LED 3 da extrema direita. Nesse momento, a ordem é invertida, fazendo com a sequência seja LED 3, LED 2, LED 1 e LED 0. Essa ordem de acendimento permanece até que algum botão seja pressionado.

2. **Botão pressionado:** No momento que um dos botões é pressionado, o programa irá acender todos os LEDs (um por um, no entanto de forma tão rápida que é imperceptível), mantê-los ligados por 200 ms e então apagá-los. No próximo ciclo do programa, se o botão for solto ele voltará no próximo LED considerado no modo 1.

**5.** Altere o projeto exemplo para incluir atribuir o valor destes símbolos pré definidos (predefined preprocessor symbols): `__cplusplus`, `__DATE__`, `__TIME__`, `__FILE__`, `__LINE__`, `__STDC__`, `__ARMCC_VERSION`, `__TARGET_ARCH_THUMB`, `__ARM_ARCH`, `__ARM_ARCH_PROFILE`, `__STDC_VERSION__`, `__GNUC__`, `__GNUC_MINOR__` à variáveis globais. Examine os valores atribuídos e interprete-os. (*dica: acesso o manual online do compilador ARM em uso para entender os valores de cada um destes símbolos; note que alguns deles podem não estar definidos, verifique.*) Que cuidados você precisará ter para que o compilador não descarte estes valores?

![](atributosnotused.png)

Como podemos notar, se não tivermos cuidado com as variáveis globais do nosso código, o compilador não irá carregar esses valores, porque eles ainda não estão sendo usados.

![](atributos.png)

Após adicionar a diretiva ‘volatile’ na declaração da variável global, avisamos ao compilador que aquela variável poderá mudar sem necessariamente passar pelo código do programa. Portanto o compilador não pode assumir que o valor irá se manter constante entre os acessos ao fazer otimizações e isso o força a ler o valor na memória RAM toda vez que é lido.

Além disso, o atributo `__attribute__((used))` informa ao compilador para manter o valor da váriavel no arquivo object, mesmo quando não há referência dela no código, assim conseguimos garantir a visualização das variáveis globais no código mesmo que não referenciadas.

Certifique-se que nas opções de configuração de projeto:
- Texas TM4C1294NCPDT com coprocessador numérico
- Depurador usado: Stellaris ICDI.

O código deve ser executado na placa Tiva, não use o simulador.

Isso pode ser verificado em ‘options for target’. Ao abrir ‘options for target’ e selecionar a aba ‘Target’, podemos definir e verificar o arquivo que carrega as configurações da placa escolhida, e na aba ‘Debug’ podemos definir e verificar o depurador.

### 7. Ao executar o programa:

**Como visualizar o valor dos símbolos pré-definidos?**

Como os símbolos foram atribuídos à variáveis globais, eles podem ser verificados da mesma forma que quaisquer variáveis do código. Primeiro iniciamos o modo de debug, selecionamos a opção ‘view’ no menu superior, então clicamos em ’watch windows’ e em ’watch 1 ou ‘watch 2’. Então podemos, na Watch Window que se encontra na parte inferior da tela, digitar o nome da variável e visualizar o valor atual de acordo com o estado em que o programa se encontra.

**Quais os valores dos símbolos pré-definidos que você apresentou?**

Os valores podem ser visualizado na imagem a seguir:

![](atributos.png)

**O que significam?**

*   **time** indica a hora em que o programa foi compilado.
*   **date** indica em que data o arquivo foi compilado.
*   **file** é o caminho relativo ao arquivo fonte compilado.
*   **line** é a linha que se encontra aquela variável.
*   **stdc** é uma flag para confirmar que o programa está compilado com o padrão C.
*   **armVersion** é o código numérico da versão do compilador da Arm, na imagem acima, indica a versão 6.24.
*   **targetArchThum** é uma flag que indica que o compilador está na arquitetura thumb, com a versão v6 do compilador arm, a macro agora é `__thumb__`.
*   **armArch** indica a versão da arquitetura do ARM, o número indica 7 que é referenta a arquitetura v7.
*   **armArchProfile** indica o perfil da arquitetura, nesse caso o perfil M.
*   **stdcVersion** indica a norma C que o projeto foi compilado, convertendo o valor da imagem em decimal, temos que 0x030CDD = 199901, que indica a norma C99.
*   **gnuc** indica a versão principal (major) do modo do GNU utilizado pelo compilador, que é 4.
*   **gnucminor** indica a versão secundária (minor) do modo GNU utilizado no compilador, que é 2.
*   **cpp** indicaria a versão do padrão do compilador do C++, nesse caso, como estamos compilando o projeto em C, ela não esta definida, sendo necessário atribuir um diretiva para atribuir um valor padrão, que nesse caso é -1.

**Qual a utilidade destes símbolos no desenvolvimento de SW embarcado?**

A utilidade desses símbolos é principalmente orientar a equipe que desenvolve a aplicação que roda no sistema embarcado. Por exemplo, a data e o tempo indicam quando o projeto foi compilado, o file indica o caminho do .c principal, o compilador com gnuc, gnucminor, cpp, stdc e stdcVersion indicam informações sobre o padrão e modo de compilação no qual o projeto foi feito, e esse conjunto de informações pode ser importante para questões compatibilidade e a documentação que são indispensáveis em projetos grandes. Além disso, as macros armVersion targetArchThum, armArch e armArchProfile indicam informações a respeito do compilador ARM e sobre a arquitetura alvo, para que os desenvolvedores se atentem sob quais condições o software foi compilado. Essas informações em certas circunstâncias também podem ajudar na depuração e na procura por erros e bugs.

## 8. IDE

**Quais os comandos referentes a controle de execução (passo-a-passo, step-over, step-out, breakpoints,...)?**

Esse comandos podem ser acessados na aba Debug quando iniciar uma sessão de Debug (comando Ctrl + F5) ou pelas seguintes combinações de teclas:
- Comando step : F11
- Comando step-over : F10
- Comando step-out : Ctrl+F11
- Comando run : F5
- Comando abrir janela de breakpoints : Ctrl + B
- Comando inserir/remover breakpoint : F9
- Comando habilitar/desabilitar breakpoint : Ctrl + F9

**Como visualizar os registradores da CPU?**

Para visualizar os registradores da CPU primeiro devemos iniciar a sessão de Debug, em seguida clicar em View no menu superior e em Register Window.

**Como visualizar registradores de periféricos integrados?**

Para visualizar os registradores de periféricos integrados devemos iniciar a sessão de Debug, em seguida clicar em Peripherals e em System Viewer e então escolher o periférico desejado.

**Como visualizar/modificar endereços específicos de memória?**

Para visualizar endereços de memória específicos devemos iniciar a sessão de Debug, em seguida abrir View no menu superior e clicar em Memory Windows e em Memory 1. A janela Memory 1 vai abrir na parte inferior da tela e devemos escrever o endereço desejado em address. Para modificar, é necessário apenas dar um duplo clique em cima do valor atual do endereço escolhido e inserir o valor desejado.

**Como visualizar o valor de variáveis ou de expressões?**

Para visualizar o valor de variáveis ou expressões devemos iniciar a sessão de Debug, em seguida abrir View no menu superior e clicar em Watch Windows e em Watch 1. A janela Watch 1 vai abrir na parte inferior da tela e dando duplo clique em `<Enter expression>` na coluna Name é possível adicionar o nome ou expressão desejada, que seu valor será exibido quando disponível na coluna Value.

**Porque nem todas as variáveis podem ter seu valor visualizado?**

Se não puder ser visualizado de forma temporária, é porque a variável desejada pode não estar dentro da função que está sendo executada no momento ou porque o código ainda não passou pela linha em que a variável é inicializada. Já se não puder ser visualizado de forma definitiva, é porque o compilador ou o linker removeu a variável porque ela aparentemente não era utilizada ou ela foi movida para outro lugar por conta de otimizações.

**Qual o papel dos comandos de:**

- **Options for Target :** Essa seção serve para definir os aspectos fundamentais do ambiente como qual placa será utilizada e suas configurações (Device), qual será o compilador e questões de leitura e escrita de memória (Target), criação do executável (Output), (Listing), comandos personalizados (User), linguagem, caminhos de include e otimização (C, C++), configurações para código Assembly (Asm), mais configurações de memória (Linker), as configurações do depuração (Debug) entre outras coisas (Utilities).
- **Manage Run-Time Environment :** É a interface que permite selecionar os componentes de software (como o CMSIS) que irão ser usados no projeto sem ter que procurar por eles individualmente em pastas separadas.
- **PackInstaller :** Contém os arquivos (packs) que devem ser instalados para que o software do Keil funcione corretamente com a placa que foi escolhida.

**O que acontece se retirar o elemento CMSIS (verde) dos itens do projeto?**

O CMSIS (Cortex Microcontroller Software Interface Standard) é uma interface que permite abstrair de detalhes do hardware de baixo nível para usar o processador e seus periféricos de forma mais simples, então se retirarmos esse elemento o projeto como está agora não funcionará mais e para fazer com que ele funcionasse novamente seria necessário fazer a ponte entre o microcontrolador e o código de forma manual.
