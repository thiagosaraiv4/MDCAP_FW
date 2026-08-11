/**
 * @file patientArchive.h
 * @brief Lista de pacientes, derivada dos exames gravados.
 *
 * O equipamento de referencia (COSMED Q-NRG) tem "New Patient" e "Search
 * Patient": o paciente e uma entidade que persiste e os exames pertencem a ele.
 * Aqui o nome ficava dentro do exame e mais nada — dois exames do mesmo
 * paciente nao se conheciam, e nao havia como listar "todos os exames do
 * Sr. X". Redigitar nome e nascimento a cada exame tambem e como um paciente
 * vira dois, por um acento ou um espaco.
 *
 * DERIVADO, E NAO ARMAZENADO
 * --------------------------
 * O cabecalho do exame ja guarda nome, nascimento e sexo. A lista de pacientes
 * e a varredura desses cabecalhos, agrupando por (nome, nascimento). A
 * alternativa seria um arquivo proprio de pacientes, o que exigiria migrar o
 * formato e manter dois arquivos em sincronia — e desincronizar um cadastro de
 * paciente com os exames dele e o tipo de defeito que so aparece meses depois.
 *
 * O preco esta claro: **paciente sem exame nao existe**. Nao da para
 * pre-cadastrar alguem hoje e medir amanha. Se isso for necessario, ai sim
 * entra um armazenamento proprio de pacientes — e este arquivo vira a leitura
 * dele, sem que as telas mudem.
 */

#ifndef APPLICATION_APP_PATIENTARCHIVE_H_
#define APPLICATION_APP_PATIENTARCHIVE_H_

#ifdef __cplusplus
extern "C" {
#endif

#include <stdbool.h>
#include <stdint.h>

#include "examStore.h"

/** Quantos pacientes distintos a lista comporta. Acima disto, os mais antigos
 *  ficam de fora — como na listagem de exames, e pelo mesmo motivo de RAM. */
#define PATIENT_MAX 32

typedef struct {
    char     name[EXAM_NAME_LEN];
    char     dob[EXAM_DOB_LEN];
    uint8_t  gender;
    uint16_t exams;        /**< quantos exames tem */
    uint32_t lastEpoch;    /**< data do mais recente */
} patientEntry_t;

/**
 * Refaz a lista a partir dos exames.
 *
 * @param filtro texto que o nome precisa conter, sem diferenciar maiuscula.
 *               NULL ou vazio traz todos.
 * @return quantos pacientes entraram.
 */
uint32_t patientArchiveScan(const char * filtro);

uint32_t patientArchiveCount(void);
const patientEntry_t * patientArchiveAt(uint32_t i);

/** Copia o paciente `i` para mdcap.patient. @return false se o indice nao
 *  existe — a tela nao pode carregar paciente nenhum e seguir como se tivesse. */
bool patientArchiveSelect(uint32_t i);

#ifdef __cplusplus
}
#endif

#endif /* APPLICATION_APP_PATIENTARCHIVE_H_ */
