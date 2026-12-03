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
 *
 * PESO E ALTURA (21/09/2026). Ate aqui escolher o paciente ZERAVA peso e
 * altura, de proposito: mudam entre internacoes, e trazer os de meses atras
 * podia passar sem conferencia. O efeito, relatado como defeito critico, era
 * que eles "nao persistiam": o paciente corrente so vive em RAM, e depois de
 * reiniciar a busca devolvia o nome e apagava o que o cabecalho do exame
 * guardava. Agora vem do exame mais recente — e a tela de cadastro pede para
 * conferir, com a data, antes de seguir. A intencao antiga continua; o dado
 * deixa de se perder.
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
    uint32_t lastEpoch;    /**< data do exame de id mais recente; 0 se ele nao tem hora */
    /** Peso e altura do exame MAIS RECENTE que os tinha (0 = nenhum tinha), e
     *  a data de cada um. Por campo: um exame sem altura nao apaga a altura
     *  que um exame anterior tinha. */
    uint16_t weightKg;
    uint16_t heightCm;
    uint32_t weightEpoch;
    uint32_t heightEpoch;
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

/** Copia o paciente `i` para hmbl.patient, INCLUSIVE peso e altura do exame
 *  mais recente dele. @return false se o indice nao existe — a tela nao pode
 *  carregar paciente nenhum e seguir como se tivesse. */
bool patientArchiveSelect(uint32_t i);

/**
 * O que o ultimo patientArchiveSelect() trouxe de exame anterior.
 *
 * A tela de cadastro usa isto para pedir CONFERENCIA: peso e altura trazidos
 * de outro exame precisam ser vistos antes de valerem para este. @return false
 * se nada foi trazido (ou se a conferencia ja aconteceu).
 *
 * @param epoch data do exame mais ANTIGO entre os que forneceram os dois
 *              valores — e a data que o aviso mostra, a mais conservadora.
 */
bool patientArchiveRestored(uint16_t * weightKg, uint16_t * heightCm, uint32_t * epoch);

/** Esquece o que foi trazido: o operador conferiu, ou comecou outro cadastro. */
void patientArchiveForgetRestored(void);

#ifdef __cplusplus
}
#endif

#endif /* APPLICATION_APP_PATIENTARCHIVE_H_ */
