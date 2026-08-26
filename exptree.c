/*
 * exptree.c
 *
 * Implementação do parser descendente recursivo descrito em
 * exptree.h. Ver o cabeçalho para a gramática e a explicação do
 * ajuste feito em RestOfAddition/RestOfMultiplication.
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

#include "exptree.h"

static ExpTree *new_node(NodeType type)
{
    ExpTree *node = malloc(sizeof(*node));
    if (!node)
    {
        fprintf(stderr, "Erro: sem memoria\n");
        exit(EXIT_FAILURE);
    }
    node->type = type;
    node->value = 0;
    node->name = NULL;
    node->left = NULL;
    node->right = NULL;
    return node;
}

void skip_spaces(const char *exp, int *position)
{
    while (isspace((unsigned char) exp[*position]))
        ++*position;
}

double extract_number(const char *exp, int *position)
{
    double value = 0.0;
    double fraction = 1.0;
    int has_digits = 0;

    while (isdigit((unsigned char) exp[*position]))
    {
        value = value * 10.0 + (exp[*position] - '0');
        ++*position;
        has_digits = 1;
    }

    if (exp[*position] == '.')
    {
        ++*position;
        while (isdigit((unsigned char) exp[*position]))
        {
            fraction /= 10.0;
            value += (exp[*position] - '0') * fraction;
            ++*position;
            has_digits = 1;
        }
    }

    (void) has_digits; /* Element() so chama aqui quando ja viu digito/'.' */
    return value;
}

char *extract_variable(const char *exp, int *position)
{
    int start = *position;
    int length;
    char *name;

    while (isalnum((unsigned char) exp[*position]) || exp[*position] == '_')
        ++*position;

    length = *position - start;
    name = malloc(length + 1);
    if (!name)
    {
        fprintf(stderr, "Erro: sem memoria\n");
        exit(EXIT_FAILURE);
    }
    memcpy(name, exp + start, length);
    name[length] = '\0';
    return name;
}

ExpTree *Element(const char *exp, int *position)
{
    ExpTree *node;

    skip_spaces(exp, position);

    if (exp[*position] == '(')
    {
        ++*position;
        node = Expression(exp, position);
        skip_spaces(exp, position);
        if (exp[*position] != ')')
        {
            fprintf(stderr, "Esperado ')' na posicao %d\n", *position);
            free_tree(node);
            return NULL;
        }
        ++*position;
        return node;
    }
    else if (exp[*position] == ')')
    {
        fprintf(stderr, "')' inesperado na posicao %d\n", *position);
        return NULL;
    }
    else if (isdigit((unsigned char) exp[*position]) ||
             (exp[*position] == '.' && isdigit((unsigned char) exp[*position + 1])))
    {
        node = new_node(NODE_NUMBER);
        node->value = extract_number(exp, position);
        return node;
    }
    else if (isalpha((unsigned char) exp[*position]) || exp[*position] == '_')
    {
        node = new_node(NODE_VARIABLE);
        node->name = extract_variable(exp, position);
        return node;
    }
    else if (exp[*position] == '\0')
    {
        fprintf(stderr, "Fim inesperado da expressao na posicao %d\n", *position);
        return NULL;
    }
    else
    {
        fprintf(stderr, "Aviso: caractere inesperado '%c' na posicao %d\n",
                exp[*position], *position);
        return NULL;
    }
}

ExpTree *RestOfMultiplication(const char *exp, int *position, ExpTree *left)
{
    ExpTree *node, *right;
    NodeType type;

    skip_spaces(exp, position);
    if (exp[*position] == '*' || exp[*position] == '/')
    {
        type = (exp[*position] == '*') ? NODE_MULTIPLICATION : NODE_DIVISION;
        ++*position;
        right = Element(exp, position);
        if (!right)
        {
            free_tree(left);
            return NULL;
        }
        node = new_node(type);
        node->left = left;
        node->right = right;
        return RestOfMultiplication(exp, position, node);
    }
    return left; /* producao vazia: devolve o acumulado ate aqui */
}

ExpTree *Multiplication(const char *exp, int *position)
{
    ExpTree *first = Element(exp, position);

    if (!first)
        return NULL;
    return RestOfMultiplication(exp, position, first);
}

ExpTree *RestOfAddition(const char *exp, int *position, ExpTree *left)
{
    ExpTree *node, *right;
    NodeType type;

    skip_spaces(exp, position);
    if (exp[*position] == '+' || exp[*position] == '-')
    {
        type = (exp[*position] == '+') ? NODE_ADDITION : NODE_SUBTRACTION;
        ++*position;
        right = Multiplication(exp, position);
        if (!right)
        {
            free_tree(left);
            return NULL;
        }
        node = new_node(type);
        node->left = left;
        node->right = right;
        return RestOfAddition(exp, position, node);
    }
    return left; /* producao vazia */
}

ExpTree *Addition(const char *exp, int *position)
{
    ExpTree *first = Multiplication(exp, position);

    if (!first)
        return NULL;
    return RestOfAddition(exp, position, first);
}

ExpTree *Expression(const char *exp, int *position)
{
    skip_spaces(exp, position);
    if (exp[*position] == '\0' || exp[*position] == ')')
        return new_node(NODE_LAMBDA);
    return Addition(exp, position);
}

ExpTree *parse_expression(const char *exp, int *position)
{
    ExpTree *tree = Expression(exp, position);

    skip_spaces(exp, position);
    if (tree && exp[*position] != '\0')
    {
        fprintf(stderr, "Caracteres sobrando a partir da posicao %d: \"%s\"\n",
                *position, exp + *position);
        free_tree(tree);
        return NULL;
    }
    return tree;
}

static void print_number(double value)
{
    /* %g evita ".000000" em valores inteiros, mas preserva casas
     * decimais quando existem (ate 10 digitos significativos). */
    printf("%.10g", value);
}

void print_infix(const ExpTree *node)
{
    if (!node || node->type == NODE_LAMBDA)
        return;

    switch (node->type)
    {
    case NODE_NUMBER:
        print_number(node->value);
        break;
    case NODE_VARIABLE:
        printf("%s", node->name);
        break;
    case NODE_ADDITION:
        printf("(");
        print_infix(node->left);
        printf("+");
        print_infix(node->right);
        printf(")");
        break;
    case NODE_SUBTRACTION:
        printf("(");
        print_infix(node->left);
        printf("-");
        print_infix(node->right);
        printf(")");
        break;
    case NODE_MULTIPLICATION:
        printf("(");
        print_infix(node->left);
        printf("*");
        print_infix(node->right);
        printf(")");
        break;
    case NODE_DIVISION:
        printf("(");
        print_infix(node->left);
        printf("/");
        print_infix(node->right);
        printf(")");
        break;
    default:
        break;
    }
}

static void print_tree_indented(const ExpTree *node, int depth)
{
    int i;

    if (!node)
        return;

    for (i = 0; i < depth; ++i)
        printf("  ");

    switch (node->type)
    {
    case NODE_LAMBDA:
        printf("(vazio)\n");
        return;
    case NODE_NUMBER:
        printf("NUMERO ");
        print_number(node->value);
        printf("\n");
        return;
    case NODE_VARIABLE:
        printf("VARIAVEL %s\n", node->name);
        return;
    case NODE_ADDITION:
        printf("+\n");
        break;
    case NODE_SUBTRACTION:
        printf("-\n");
        break;
    case NODE_MULTIPLICATION:
        printf("*\n");
        break;
    case NODE_DIVISION:
        printf("/\n");
        break;
    }
    print_tree_indented(node->left, depth + 1);
    print_tree_indented(node->right, depth + 1);
}

void print_tree(const ExpTree *node)
{
    print_tree_indented(node, 0);
}

void free_tree(ExpTree *node)
{
    if (!node)
        return;
    free_tree(node->left);
    free_tree(node->right);
    free(node->name);
    free(node);
}

double eval_tree(const ExpTree *node, const VarBinding *bindings, int nbindings, int *ok)
{
    int i;
    double left, right;

    if (!node)
    {
        *ok = 0;
        return 0;
    }

    switch (node->type)
    {
    case NODE_LAMBDA:
        return 0;

    case NODE_NUMBER:
        return node->value;

    case NODE_VARIABLE:
        for (i = 0; i < nbindings; ++i)
        {
            if (strcmp(bindings[i].name, node->name) == 0)
                return bindings[i].value;
        }
        fprintf(stderr, "Erro: variavel '%s' sem valor definido\n", node->name);
        *ok = 0;
        return 0;

    case NODE_ADDITION:
        left = eval_tree(node->left, bindings, nbindings, ok);
        right = eval_tree(node->right, bindings, nbindings, ok);
        return left + right;

    case NODE_SUBTRACTION:
        left = eval_tree(node->left, bindings, nbindings, ok);
        right = eval_tree(node->right, bindings, nbindings, ok);
        return left - right;

    case NODE_MULTIPLICATION:
        left = eval_tree(node->left, bindings, nbindings, ok);
        right = eval_tree(node->right, bindings, nbindings, ok);
        return left * right;

    case NODE_DIVISION:
        left = eval_tree(node->left, bindings, nbindings, ok);
        right = eval_tree(node->right, bindings, nbindings, ok);
        if (right == 0.0)
        {
            fprintf(stderr, "Erro: divisao por zero\n");
            *ok = 0;
            return 0;
        }
        return left / right;
    }
    *ok = 0;
    return 0;
}
