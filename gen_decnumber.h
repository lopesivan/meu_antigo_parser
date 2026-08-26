/*
 * gen_decnumber.h
 *
 * Gerador de "plano de execução" em decNumber a partir da ExpTree.
 *
 * Isto NÃO calcula nada: percorre a árvore em pós-ordem (a mesma
 * ordem que eval_tree usaria para calcular de verdade) e, em vez de
 * somar/multiplicar números, imprime a sequência de chamadas
 * decNumberFromString / decNumberAdd / decNumberMultiply que
 * precisariam ser feitas, na ordem certa, para chegar ao resultado.
 *
 * Serve como ponte entre o parser (que já temos) e uma biblioteca de
 * precisão arbitrária como a decNumber (ver quad_dec.c) — a árvore é
 * o "plano", e este gerador é um dos possíveis back-ends que sabem
 * ler esse plano. O outro back-end já existente é eval_tree(), que
 * calcula com double.
 *
 * Nesta versão só os operadores '+' e '*' são suportados (os mesmos
 * do texto original). Se a árvore contiver '-' ou '/', a função avisa
 * em stderr e devolve 0 sem imprimir um plano incompleto.
 */

#ifndef GEN_DECNUMBER_H
#define GEN_DECNUMBER_H

#include "exptree.h"

/* Imprime em stdout a sequência de declarações e chamadas decNumber
 * necessárias para computar 'tree'. Devolve 1 em caso de sucesso, 0
 * se a árvore usar um operador ainda não suportado por este gerador. */
int generate_decnumber_plan(const ExpTree *tree);

#endif /* GEN_DECNUMBER_H */
