/*
 * main.c
 *
 * Uso:
 *   ./parser "EXPRESSAO" [var=valor ...]
 *
 * Exemplo:
 *   ./parser "(1+(3*4+x)*y)+1" x=5 y=2
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "exptree.h"

#define MAX_BINDINGS 64

int main(int argc, char **argv)
{
    int position = 0;
    ExpTree *tree;
    VarBinding bindings[MAX_BINDINGS];
    int nbindings = 0;
    int i, ok;
    double result;

    if (argc < 2)
    {
        fprintf(stderr, "Uso: %s \"EXPRESSAO\" [var=valor ...]\n", argv[0]);
        return EXIT_FAILURE;
    }

    for (i = 2; i < argc && nbindings < MAX_BINDINGS; ++i)
    {
        char *eq = strchr(argv[i], '=');
        if (!eq)
        {
            fprintf(stderr, "Ignorando argumento invalido '%s' (esperado var=valor)\n", argv[i]);
            continue;
        }
        *eq = '\0';
        bindings[nbindings].name = argv[i];
        bindings[nbindings].value = atof(eq + 1);
        ++nbindings;
    }

    tree = parse_expression(argv[1], &position);
    if (!tree)
    {
        fprintf(stderr, "Falha ao interpretar a expressao.\n");
        return EXIT_FAILURE;
    }

    printf("Arvore:\n");
    print_tree(tree);

    printf("Forma infixa: ");
    print_infix(tree);
    printf("\n");

    ok = 1;
    result = eval_tree(tree, bindings, nbindings, &ok);
    if (ok)
        printf("Resultado: %.10g\n", result);
    else
        printf("Nao foi possivel avaliar a expressao (ver mensagem de erro acima).\n");

    free_tree(tree);
    return ok ? EXIT_SUCCESS : EXIT_FAILURE;
}
