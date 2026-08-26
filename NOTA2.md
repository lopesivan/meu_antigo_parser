## O problema mais simples possível: só somar

Esqueça multiplicação, parênteses, variáveis. Você quer reconhecer coisas como `1+2+3`. Só isso.

### Passo 1 — pensar em português antes de gramática

Uma soma é: **um número**, e depois, **opcionalmente, mais somas**.

É só isso. `1+2+3` é "1", seguido de "+2+3" (que também é uma soma, só que menor). É uma definição que se repete dentro dela mesma — por isso vamos usar recursão.

### Passo 2 — virar regra (gramática)

```
Addition -> numero RestOfAddition
RestOfAddition -> vazio | '+' Addition
```

Leia assim:
- **`Addition`** = "uma soma completa". Ela é: um `numero`, seguido de `RestOfAddition`.
- **`RestOfAddition`** = "o que vem depois do primeiro número". Duas possibilidades (`|` = "ou"): **`vazio`** (acabou, não tem mais nada) **ou** um `+` seguido de outra `Addition` inteira.

Repare: `RestOfAddition` chama `Addition` de novo. É a recursão — "o resto de uma soma é, ele mesmo, outra soma (ou nada)".

### Passo 3 — como o computador "decide" o que fazer

Em cada ponto, o programa olha **um único caractere** da entrada e pergunta: "isso bate com o quê?"

- Em `RestOfAddition`: olha o caractere atual.
  - Se for `+` → segue a alternativa `'+' Addition`.
  - Se não for `+` (acabou a string, por exemplo) → segue a alternativa `vazio`.

Não tem mistério nem adivinhação: o próximo caractere sempre diz qual caminho da regra seguir.

### Passo 4 — cada regra vira uma função

A tradução é mecânica: **um não-terminal da gramática = uma função em C**.

```c
Addition -> numero RestOfAddition
```

vira

```c
ExpTree *Addition(char *exp, int *pos)
{
    ExpTree *numero = Numero(exp, pos);        // "numero"
    ExpTree *resto  = RestOfAddition(exp, pos); // "RestOfAddition"
    // junta os dois num nó "soma"
    ...
}
```

Só isso: a regra dizia "primeiro um número, depois o resto" — a função faz literalmente isso, na mesma ordem: chama uma função pra ler o número, chama outra pra ler o resto.

```c
RestOfAddition -> vazio | '+' Addition
```

vira

```c
ExpTree *RestOfAddition(char *exp, int *pos)
{
    if (exp[*pos] == '+')          // essa é a alternativa "'+' Addition"
    {
        (*pos)++;                   // consome o '+' da entrada
        return Addition(exp, pos);  // e chama Addition de novo (recursão)
    }
    else
    {
        return no_vazio();          // essa é a alternativa "vazio"
    }
}
```

### Passo 5 — juntando: o `if/else` É o `|`

Essa é a peça-chave pra entender tudo o resto:

| Na gramática | No código |
|---|---|
| `X -> A \| B` | `if (...) { ...A... } else { ...B... }` |
| `X -> A B` (um depois do outro) | `A(); B();` — duas chamadas em sequência |
| `X -> vazio` | o `else` que não avança a posição, não consome nada |
| `X` chama `Y` na regra | a função `X()` chama a função `Y()` |

Não tem truque nenhum além disso. A gramática é o roteiro; o código simplesmente segue o roteiro à risca, uma função por conceito, um `if/else` por escolha.

