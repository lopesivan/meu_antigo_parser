/*
 * main.c
 *
 * Uso:
 *   ./parser "EXPRESSAO" [var=valor ...]
 *   ./parser --decnumber "EXPRESSAO"
 *
 * Exemplo:
 *   ./parser "(1+(3*4+x)*y)+1" x=5 y=2
 *   ./parser --decnumber "(1+(3*4+x)*y)+1"
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "exptree.h"
#include "gen_decnumber.h"

#define MAX_BINDINGS 64

int main(int argc, char **argv)
{
    int position = 0;
    ExpTree *tree;
    VarBinding bindings[MAX_BINDINGS];
    int nbindings = 0;
    int i, ok;
    double result;
    const char *expr_arg;
    int decnumber_mode = 0;

    if (argc >= 2 && strcmp(argv[1], "--decnumber") == 0)
    {
        decnumber_mode = 1;
        if (argc < 3)
        {
            fprintf(stderr, "Uso: %s --decnumber \"EXPRESSAO\"\n", argv[0]);
            return EXIT_FAILURE;
        }
        expr_arg = argv[2];
    }
    else if (argc >= 2)
    {
        expr_arg = argv[1];
    }
    else
    {
        fprintf(stderr, "Uso: %s \"EXPRESSAO\" [var=valor ...]\n", argv[0]);
        fprintf(stderr, "     %s --decnumber \"EXPRESSAO\"\n", argv[0]);
        return EXIT_FAILURE;
    }

    if (!decnumber_mode)
    {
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
    }

    tree = parse_expression(expr_arg, &position);
    if (!tree)
    {
        fprintf(stderr, "Falha ao interpretar a expressao.\n");
        return EXIT_FAILURE;
    }

    if (decnumber_mode)
    {
        printf("Arvore:\n");
        print_tree(tree);
        printf("\n");

        ok = generate_decnumber_plan(tree);

        free_tree(tree);
        return ok ? EXIT_SUCCESS : EXIT_FAILURE;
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
