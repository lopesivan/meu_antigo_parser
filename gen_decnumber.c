/*
 * gen_decnumber.c
 *
 * Ver gen_decnumber.h para a explicação geral. Aqui: cada nó da
 * árvore recebe um nome de variável decNumber (n0, n1, n2, ...),
 * atribuído na ordem em que o nó seria avaliado (pós-ordem: filhos
 * antes do pai). Folhas (número ou variável) geram uma chamada
 * decNumberFromString; nós internos (+ ou *) geram uma chamada
 * decNumberAdd/decNumberMultiply usando os nomes já atribuídos aos
 * filhos.
 */

#include <stdio.h>
#include <stddef.h>

#include "gen_decnumber.h"

#define MAX_DECNUMBER_NODES 256
#define VARNAME_LEN 8

static void format_number(double value, char *buf, size_t bufsz)
{
    snprintf(buf, bufsz, "%.10g", value);
}

/* Emite (imprime) o que for necessário para computar 'node' e
 * devolve o indice da variavel decNumber que guarda o resultado
 * desse no, ou -1 se nao for possivel (operador nao suportado). */
static int gen_node(const ExpTree *node, int *counter, char names[][VARNAME_LEN])
{
    int id, left_id, right_id;
    char buf[64];
    const char *op_name;
    char op_symbol;

    if (!node || node->type == NODE_LAMBDA)
        return -1;

    if (node->type == NODE_NUMBER)
    {
        id = (*counter)++;
        snprintf(names[id], VARNAME_LEN, "n%d", id);
        format_number(node->value, buf, sizeof(buf));
        printf("    decNumber %s;\n", names[id]);
        printf("    decNumberFromString(&%s, \"%s\", &set);  /* literal %s */\n",
               names[id], buf, buf);
        return id;
    }

    if (node->type == NODE_VARIABLE)
    {
        id = (*counter)++;
        snprintf(names[id], VARNAME_LEN, "n%d", id);
        printf("    decNumber %s;\n", names[id]);
        printf("    decNumberFromString(&%s, /* valor de \"%s\" */, &set);  /* variavel %s */\n",
               names[id], node->name, node->name);
        return id;
    }

    if (node->type == NODE_ADDITION || node->type == NODE_MULTIPLICATION)
    {
        left_id = gen_node(node->left, counter, names);
        right_id = gen_node(node->right, counter, names);
        if (left_id < 0 || right_id < 0)
            return -1;

        id = (*counter)++;
        snprintf(names[id], VARNAME_LEN, "n%d", id);
        if (node->type == NODE_ADDITION)
        {
            op_name = "decNumberAdd";
            op_symbol = '+';
        }
        else
        {
            op_name = "decNumberMultiply";
            op_symbol = '*';
        }
        printf("    decNumber %s;\n", names[id]);
        printf("    %s(&%s, &%s, &%s, &set);  /* %s = %s %c %s */\n",
               op_name, names[id], names[left_id], names[right_id],
               names[id], names[left_id], op_symbol, names[right_id]);
        return id;
    }

    /* NODE_SUBTRACTION / NODE_DIVISION: fora do escopo desta versao */
    fprintf(stderr,
            "gerador decNumber: operador '%c' ainda nao suportado (somente + e * nesta versao)\n",
            node->type == NODE_SUBTRACTION ? '-' : '/');
    return -1;
}

int generate_decnumber_plan(const ExpTree *tree)
{
    int counter = 0;
    char names[MAX_DECNUMBER_NODES][VARNAME_LEN];
    int result_id;

    printf("/* ---- plano de chamadas decNumber (nada foi calculado ainda) ---- */\n");
    printf("decContext set;\n");
    printf("decContextDefault(&set, DEC_INIT_BASE);\n");
    printf("set.digits = DECNUMDIGITS;\n\n");

    result_id = gen_node(tree, &counter, names);
    if (result_id < 0)
    {
        printf("/* plano incompleto: veja a mensagem de erro acima */\n");
        return 0;
    }

    printf("\n/* resultado final fica em: %s */\n", names[result_id]);
    return 1;
}
