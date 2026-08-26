## A gramática em si

É uma gramática livre de contexto escrita em BNF simplificado. Cada linha é uma **regra de produção**:

```
NãoTerminal -> alternativa1 | alternativa2 | ...
```

- **Não-terminal** (esquerda da seta): um "conceito" da linguagem — `Expression`, `Addition`, etc. Não aparece na entrada final, só existe na gramática.
- **Terminal**: o que aparece de fato no texto — `+`, `*`, `(`, `)`, `numero`, `variavel`.
- **`|`**: alternativa ("ou isso, ou aquilo").
- **Justaposição** (símbolos lado a lado, ex: `Multiplication RestOfAddition`): concatenação — primeiro reconhece um, depois o outro, em sequência.
- **`vazio`**: produção épsilon — "não consome nada da entrada".

## Por que essa forma específica (e não a óbvia)

A forma mais natural de descrever soma seria recursão à esquerda:

```
Addition -> Addition '+' Multiplication | Multiplication
```

Isso é **proibido** em descida recursiva: `Addition()` chamaria `Addition()` de novo antes de consumir qualquer caractere → recursão infinita, estoura a pilha. Por isso a gramática usa **recursão à direita** via `RestOfAddition`, que só recursa *depois* de ter consumido um `+` e algo à direita dele. Isso também é o que te deixa decidir qual alternativa seguir olhando só o próximo caractere (**LL(1)**: 1 token de lookahead basta).

## O empilhamento de camadas = precedência

`Expression → Addition → Multiplication → Element` não é arbitrário: é assim que a gramática força `*` a "prender" mais forte que `+`, sem precisar de tabela de precedência nenhuma. Repare que dentro de `Multiplication` você só acha `Element`, nunca `Addition` direto — pra ter um `+` "dentro" de uma multiplicação, ele *precisa* passar por `Element → '(' Expression ')'`, ou seja, precisa de parênteses. É a hierarquia da gramática que codifica a precedência.

## Mapeamento para código

| Construção da gramática | Construção em C |
|---|---|
| Não-terminal | Uma função `ExpTree *NomeDoNaoTerminal(exp, position)` |
| `\|` (alternativa) | `if/else` decidindo pelo caractere corrente (`exp[*position]`), sem consumi-lo ainda |
| Justaposição (sequência) | Chamadas de função em sequência, cada uma avança `*position` |
| `vazio` | O `else`/branch final que devolve sem tocar em `*position` |
| Recursão da regra | Chamada recursiva da função |

No código (`exptree.c`), cada linha da gramática virou exatamente uma função:

```c
ExpTree *Expression(...)           /* Expression -> Addition | vazio        */
ExpTree *Addition(...)             /* Addition -> Multiplication RestOfAddition */
ExpTree *RestOfAddition(...)       /* RestOfAddition -> vazio | '+' ...     */
ExpTree *Multiplication(...)
ExpTree *RestOfMultiplication(...)
ExpTree *Element(...)              /* numero | variavel | '(' Expression ')' */
```

Exemplo concreto, `Expression -> Addition | vazio`:

```c
ExpTree *Expression(const char *exp, int *position)
{
    skip_spaces(exp, position);
    if (exp[*position] == '\0' || exp[*position] == ')')
        return new_node(NODE_LAMBDA);   /* alternativa "vazio" */
    return Addition(exp, position);      /* alternativa "Addition" */
}
```

`RestOfAddition -> vazio | '+' Multiplication RestOfAddition` (na versão corrigida, que acumula o nó da esquerda):

```c
ExpTree *RestOfAddition(const char *exp, int *position, ExpTree *left)
{
    if (exp[*position] == '+')          /* escolhe a alternativa '+' ...  */
    {
        ++*position;                     /* consome o '+'                 */
        right = Multiplication(exp, position); /* ... Multiplication ...  */
        node = new_node(NODE_ADDITION);
        node->left = left; node->right = right;
        return RestOfAddition(exp, position, node); /* ... RestOfAddition (recursão) */
    }
    return left;                         /* alternativa "vazio"           */
}
```

Cada `if` testando `exp[*position]` é exatamente a decisão de qual alternativa da regra `|` seguir — e como a gramática foi escrita para ser LL(1), um único caractere sempre basta pra saber qual caminho tomar, sem *backtracking*.
