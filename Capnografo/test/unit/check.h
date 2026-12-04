/* Testes de unidade dos modulos de perigo, em C puro e sem LVGL (PEN-065).
 *
 * CASE abre um caso com nome; CHECK e CHECK_NEAR contam e, se falharem,
 * dizem arquivo, linha, caso e a expressao. Cada suite e um executavel com o
 * proprio main(), que termina em CHECK_FIM(). O tools/unit.sh compila, roda e
 * compara a lista de casos com test/unit/referencia.txt: total verde nao
 * prova que os casos rodaram. */
#ifndef CHECK_H
#define CHECK_H
#include <stdio.h>
#include <math.h>

extern int g_checks, g_fails;
extern const char * g_case;

#define CHECK_GLOBAIS int g_checks, g_fails; const char * g_case = ""

#define CASE(nome) do { g_case = (nome); printf("CASO %s\n", g_case); } while(0)

#define CHECK(cond) do { g_checks++; if(!(cond)) { g_fails++; \
    printf("  FALHOU %s:%d [%s] %s\n", __FILE__, __LINE__, g_case, #cond); } } while(0)

#define CHECK_NEAR(a, b, tol) do { double _a = (a), _b = (b); g_checks++; \
    if(!(fabs(_a - _b) <= (tol))) { g_fails++; \
    printf("  FALHOU %s:%d [%s] %s = %.6g, esperado %.6g\n", __FILE__, __LINE__, g_case, #a, _a, _b); } } while(0)

#define CHECK_FIM() do { printf("TOTAL %d checagens, %d falhas\n", g_checks, g_fails); \
    return g_fails ? 1 : 0; } while(0)

#endif
