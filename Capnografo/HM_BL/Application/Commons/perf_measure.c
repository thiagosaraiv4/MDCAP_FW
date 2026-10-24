/**
 * @file perf_measure.c
 * @brief Performance metrics storage.
 */

#include "perf_measure.h"

perf_metrics_t g_perf = {0};

/* tools/bancada-desempenho.py le esta struct pela placa de 4 em 4 bytes, com
 * os deslocamentos tirados do .elf. Campo de outro tamanho abriria buraco de
 * alinhamento, e a leitura sairia plausivel e errada: o build para aqui. */
_Static_assert(sizeof(perf_metrics_t) == PERF_METRICS_WORDS * sizeof(uint32_t),
               "perf_metrics_t tem de ser so de uint32_t, sem buraco");
