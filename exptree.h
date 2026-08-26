/*
 * exptree.h
 *
 * Estrutura de dados da árvore de expressão (ExpTree) e protótipos
 * do parser descendente recursivo.
 *
 * Gramática reconhecida (a do texto original, estendida com '-' e '/'):
 *
 *   Expression         -> Addition | vazio
 *   Addition            -> Multiplication RestOfAddition
 *   RestOfAddition      -> vazio
 *                        | '+' Multiplication RestOfAddition
 *                        | '-' Multiplication RestOfAddition
 *   Multiplication      -> Element RestOfMultiplication
 *   RestOfMultiplication-> vazio
 *                        | '*' Element RestOfMultiplication
 *                        | '/' Element RestOfMultiplication
 *   Element             -> numero | variavel | '(' Expression ')'
 *
 * Observação sobre RestOfAddition/RestOfMultiplication:
 * no texto original essas duas funções eram escritas como
 *
 *     RestOfAddition -> vazio | '+' Addition
 *
 * ou seja, recursivas "à direita". Isso faz o parser aceitar a
 * gramática, mas monta a árvore associando a soma para a direita
 * (1+2)+3 vira 1+(2+3) na árvore). Para + e * isso é inofensivo
 * (são associativos), mas para '-' e '/' muda o resultado
 * ((1-2)-3 != 1-(2-3)), então a associatividade à esquerda deixou
 * de ser só "mais elegante" e passou a ser necessária.
 *
 * Aqui a função Addition/Multiplication acumula o nó da esquerda e
 * passa para RestOfAddition/RestOfMultiplication, que decide se
 * consome mais um '+'/'*' ou devolve o acumulado. O resultado é uma
 * árvore associada à esquerda ((1+2)+3), que é a forma natural para
 * implementar subtração/divisão no futuro sem reescrever o parser.
 */

#ifndef EXPTREE_H
#define EXPTREE_H

typedef enum
{
    NODE_LAMBDA,       /* nó vazio (produção "null" da gramática)      */
    NODE_NUMBER,       /* folha: número (inteiro ou com ponto decimal) */
    NODE_VARIABLE,     /* folha: nome de variável                      */
    NODE_ADDITION,     /* nó interno: left + right                     */
    NODE_SUBTRACTION,  /* nó interno: left - right                     */
    NODE_MULTIPLICATION,/* nó interno: left * right                    */
    NODE_DIVISION      /* nó interno: left / right                     */
} NodeType;

typedef struct ExpTree
{
    NodeType type;
    double value;           /* usado quando type == NODE_NUMBER        */
    char *name;             /* usado quando type == NODE_VARIABLE      */
    struct ExpTree *left;
    struct ExpTree *right;
} ExpTree;

/* Ponto de entrada do parser: exp é a string da expressão, position
 * é a posição corrente de leitura (começa em 0). Devolve a raiz da
 * árvore, ou NULL se houver erro de sintaxe. */
ExpTree *parse_expression(const char *exp, int *position);

/* Funções por não-terminal da gramática, na mesma ordem do texto
 * original. Todas seguem a convenção (exp, position). */
ExpTree *Expression(const char *exp, int *position);
ExpTree *Addition(const char *exp, int *position);
ExpTree *RestOfAddition(const char *exp, int *position, ExpTree *left);
ExpTree *Multiplication(const char *exp, int *position);
ExpTree *RestOfMultiplication(const char *exp, int *position, ExpTree *left);
ExpTree *Element(const char *exp, int *position);

/* Utilitários de tokenização usados por Element(). extract_number
 * aceita tanto inteiros ("42") quanto números com ponto decimal
 * ("3.14", ".5", "2."). */
double extract_number(const char *exp, int *position);
char *extract_variable(const char *exp, int *position);
void skip_spaces(const char *exp, int *position);

/* Impressão, avaliação e liberação de memória da árvore. */
void print_tree(const ExpTree *node);
void print_infix(const ExpTree *node);
void free_tree(ExpTree *node);

/* Tabela simples de variáveis (nome -> valor) usada por eval_tree(). */
typedef struct
{
    char *name;
    double value;
} VarBinding;

/* Avalia a árvore. Se encontrar uma variável ausente de bindings,
 * escreve mensagem de erro em stderr e devolve 0 através de *ok. */
double eval_tree(const ExpTree *node, const VarBinding *bindings, int nbindings, int *ok);

#endif /* EXPTREE_H */
