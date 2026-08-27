# Laboratório 1

## Verifique o funcionamento deste código. Entenda o que está sendo feito.

Este é  um programa simples para fazer os led's da placa acenderem de dois modos diferentes. Primeiramente ele configura o timer interno da placa para 1ms, que nesse caso serve para controlar o tempo que os leds ficam acesso e apagado, além disso, configura alguns valores padrões para os leds começarem a acender da esquerda para a direita e faz a inicialização das configurações para usar os botões e acender os leds.

1. Quando não tem nenhum botão acionado, programa faz que os leds acendam em sequência, indo uma após o outros, ele funciona indo da esquerda para a direita até o ultimo led. Após isso, ele inverte a ordem e começar a acender os led's no sentido contrário, começando pelo ultimo e indo até o começo
2. Caso algum botão esteja pressionado, o programa ira acender todos os leds ao mesmo tempo e apalgos logo em seguida, no próximo ciclo do programa, ele voltará no próximo led considerado no modo 1

