/**
 * @file crc32.h
 * @brief CRC-32 (polinomio 0xEDB88320), usado para validar o que vai a disco.
 *
 * Estava static dentro do examStore.c. Saiu de la quando a persistencia de
 * configuracao passou a precisar do mesmo calculo: duas implementacoes de CRC
 * no mesmo firmware divergem no dia em que alguem corrige uma delas, e o
 * sintoma seria arquivo bom recusado como corrompido.
 */

#ifndef APP_CRC32_H_
#define APP_CRC32_H_

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/**
 * Sem tabela de proposito: 1 KB de flash para checar blocos de ~100 bytes
 * algumas vezes por exame nao se paga. Se um dia o CRC passar a cobrir o
 * arquivo inteiro, ai vale a tabela.
 */
uint32_t crc32(const void * data, uint32_t len);

#ifdef __cplusplus
}
#endif

#endif /* APP_CRC32_H_ */
