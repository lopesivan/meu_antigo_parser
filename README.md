# Parser de expressões por descida recursiva

Implementação em C de um parser (analisador sintático) para expressões
aritméticas simples, envolvendo `+`, `*`, parênteses, números inteiros e
variáveis. Baseado num texto antigo sobre como construir um parser "na
mão" a partir de uma gramática, sem usar geradores como yacc/bison.

## A ideia geral

A forma mais simples de escrever seu próprio parser é definir a
expressão que você quer reconhecer como uma **gramática**, e depois
escrever **uma função em C para cada não-terminal da gramática**. Cada
função recebe a string de entrada e a posição atual de leitura, e
devolve a árvore sintática correspondente ao pedaço que ela conseguiu
reconhecer, avançando a posição.

Para expressões como `(1+(3*4+x)*y)+1`, a gramática usada é (já
estendida com `-` e `/`):

```
Expression          -> Addition | vazio
Addition             -> Multiplication RestOfAddition
RestOfAddition        -> vazio
                        | '+' Multiplication RestOfAddition
                        | '-' Multiplication RestOfAddition
Multiplication        -> Element RestOfMultiplication
RestOfMultiplication  -> vazio
                        | '*' Element RestOfMultiplication
                        | '/' Element RestOfMultiplication
Element               -> numero | variavel | '(' Expression ')'
```

`numero` aceita inteiros (`42`) e decimais (`3.14`, `.5`, `2.`).
Internamente todo número é guardado como `double`, então `10/4`
resulta em `2.5` em vez de truncar para `2`.

Cada linha vira uma função: `Expression()`, `Addition()`,
`RestOfAddition()`, `Multiplication()`, `RestOfMultiplication()` e
`Element()`. `Element()` também usa duas funções auxiliares,
`extract_int()` e `extract_variable()`, que consomem caracteres
enquanto formam um número ou um identificador, e devolvem o valor já
convertido.

## Diferença em relação ao texto original

O texto original descreve `RestOfAddition` assim:

```
RestOfAddition -> vazio | '+' Addition
```

ou seja, ao encontrar um `+`, ele chama `Addition` de novo
recursivamente e devolve uma árvore nova, inteira, para o resto da
expressão — sem receber o nó já montado do lado esquerdo. Isso
funciona para reconhecer a gramática, mas tem dois problemas:

1. É preciso "encaixar" esse resultado à direita de um nó de adição
   que precisa ser criado em outro lugar (no pseudocódigo do texto
   original isso fica implícito/incompleto).
2. A árvore resultante fica associada à direita: `1+2+3` vira
   `1+(2+3)`. Para `+` e `*` isso não muda o resultado numérico (são
   associativos), mas não generalizaria bem para `-` ou `/`.

Nesta implementação, `RestOfAddition` e `RestOfMultiplication` recebem
como parâmetro o nó já construído do lado esquerdo (`left`). Ao
encontrar mais um `+`/`-` (ou `*`/`/`), criam o nó combinado com o
tipo certo e chamam a si mesmas de novo passando esse nó como novo
`left`; ao não encontrar mais nada, simplesmente devolvem o
acumulado. O resultado é uma árvore associada à esquerda
(`(10-3)-2`, não `10-(3-2)`), o que é obrigatório agora que `-` e `/`
fazem parte da gramática (eles não são associativos).

## Arquivos

- `exptree.h` — definição da árvore (`ExpTree`), tipos de nó e
  protótipos de todas as funções do parser.
- `exptree.c` — implementação do parser, impressão da árvore
  (indentada e em infixa), avaliação numérica e liberação de memória.
- `gen_decnumber.h` / `gen_decnumber.c` — back-end alternativo que,
  em vez de calcular, imprime a sequência de chamadas
  `decNumberFromString`/`decNumberAdd`/`decNumberMultiply` que a
  biblioteca [decNumber](https://speleotrove.com/decimal/decnumber.html)
  precisaria executar para chegar ao resultado (ver seção abaixo).
- `main.c` — programa de linha de comando.
- `Makefile` — compilação com saída colorida.

## Compilando

```sh
make          # gera o binário "parser"
make test     # compila e roda um exemplo
make clean
```

## Usando

```sh
./parser "EXPRESSAO" [var=valor ...]
```

Exemplo:

```sh
./parser "(1+(3*4+x)*y)+1" x=5 y=2
```

Saída:

```
Arvore:
+
  +
    INTEIRO 1
    *
      +
        *
          INTEIRO 3
          INTEIRO 4
        VARIAVEL x
      VARIAVEL y
  INTEIRO 1
Forma infixa: ((1+(((3*4)+x)*y))+1)
Resultado: 36
```

Se alguma variável usada na expressão não for passada como
`var=valor`, o programa avisa e não avalia:

```sh
./parser "1+2*x"
```

```
Erro: variavel 'x' sem valor definido
...
Nao foi possivel avaliar a expressao (ver mensagem de erro acima).
```

Erros de sintaxe (parênteses não fechados, caractere inesperado, etc.)
são reportados com a posição onde ocorreram, e o programa termina com
código de saída diferente de zero.

## Gerando um plano de chamadas decNumber (sem calcular)

A mesma árvore que `eval_tree()` usa para calcular com `double` pode
alimentar um back-end diferente: em vez de somar/multiplicar de
verdade, `generate_decnumber_plan()` percorre a árvore na mesma
ordem (pós-ordem: filhos antes do pai) e imprime a sequência de
chamadas que a biblioteca decNumber (ver `quad_dec.c`) precisaria
fazer para chegar ao resultado — sem nunca calcular nada em C. É o
mesmo princípio de um compilador: uma AST única, múltiplos back-ends
(aqui, "calcular com double" e "gerar chamadas decNumber").

```sh
./parser --decnumber "(1+(3*4+x)*y)+1"
```

Cada nó recebe uma variável `nN` (na ordem em que seria avaliado);
números viram `decNumberFromString(&nN, "valor", &set)`; `+`/`*`
viram `decNumberAdd`/`decNumberMultiply` usando os nomes já
atribuídos aos filhos. Variáveis (`x`, `y`, ...) geram um
`decNumberFromString` com um comentário indicando que o valor real
precisa ser preenchido por quem for de fato executar o plano.

Nesta versão o gerador só entende `+` e `*` (os mesmos operadores do
texto original). Se a expressão usar `-` ou `/`, ele avisa em stderr
e devolve código de saída diferente de zero, sem imprimir um plano
incompleto/errado.

## Limitações conhecidas

- Reconhece `+`, `-`, `*` e `/` — sem potência, sem `-` unário (não dá
  para escrever `-5`, só `0-5`), sem módulo `%`.
- Divisão por zero é tratada como erro de avaliação (a árvore é
  montada normalmente, o erro só aparece ao avaliar).
- Números são `double`; a impressão usa `%.10g`, que corta zeros à
  direita mas pode mostrar notação científica para valores muito
  grandes/pequenos.
- Não há precedência configurável além da que já vem da gramática
  (multiplicação "mais presa" que adição, por construção da própria
  gramática).
- Sem otimizações de constant folding — a árvore é sempre construída
  por completo antes de avaliar.
