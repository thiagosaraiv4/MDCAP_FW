/**
 * @file patientArchive.c
 * @brief Lista de pacientes derivada dos exames (ver patientArchive.h).
 */

#include "app.h"
#include "patientArchive.h"

#include "lvgl.h"

static patientEntry_t list[PATIENT_MAX];
static uint32_t       count;

/** Comparacao sem diferenciar maiuscula, so para A-Z. Acentos ficam de fora de
 *  proposito: comparar "Joao" com "João" sem tabela Unicode daria falso
 *  negativo silencioso, e melhor nao prometer o que nao se cumpre. */
static bool contemSemCaso(const char * hay, const char * needle)
{
    if(!needle || needle[0] == '\0') return true;
    if(!hay) return false;

    for(uint32_t i = 0; hay[i]; i++) {
        uint32_t j = 0;
        while(needle[j]) {
            char a = hay[i + j], b = needle[j];
            if(a >= 'a' && a <= 'z') a = (char)(a - 'a' + 'A');
            if(b >= 'a' && b <= 'z') b = (char)(b - 'a' + 'A');
            if(a != b) break;
            j++;
        }
        if(needle[j] == '\0') return true;
    }
    return false;
}

/** Mesmo paciente? Nome e nascimento juntos.
 *
 *  So o nome agruparia dois "Maria Silva" diferentes no mesmo prontuario, que e
 *  o erro pior. So o nascimento juntaria irmaos gemeos. */
static bool mesmoPaciente(const patientEntry_t * e, const examHeader_t * h)
{
    return lv_strcmp(e->name, h->patientName) == 0
        && lv_strcmp(e->dob,  h->patientDob)  == 0;
}

uint32_t patientArchiveScan(const char * filtro)
{
    count = 0;

    uint32_t total = examStoreCount();
    if(total == 0) return 0;

    /* Varre do mais recente para o mais antigo, em paginas: examStoreList tem
     * teto por chamada, e o arquivo pode ter mais exames que isso. */
    for(uint32_t skip = 0; skip < total; skip += EXAM_PAGE_MAX) {
        examInfo_t info[EXAM_PAGE_MAX];
        uint32_t n = examStoreList(info, EXAM_PAGE_MAX, skip);
        if(n == 0) break;

        for(uint32_t i = 0; i < n; i++) {
            examHeader_t h;
            if(!examStoreReadHeader(info[i].id, &h)) continue;

            /* Exame sem nome nao vira paciente: seria um "nao identificado"
             * agregando gente diferente no mesmo prontuario. */
            if(h.patientName[0] == '\0') continue;
            if(!contemSemCaso(h.patientName, filtro)) continue;

            bool achou = false;
            for(uint32_t k = 0; k < count; k++) {
                if(mesmoPaciente(&list[k], &h)) {
                    list[k].exams++;
                    if(h.startEpoch > list[k].lastEpoch)
                        list[k].lastEpoch = h.startEpoch;
                    achou = true;
                    break;
                }
            }
            if(achou || count >= PATIENT_MAX) continue;

            patientEntry_t * e = &list[count++];
            lv_snprintf(e->name, sizeof(e->name), "%s", h.patientName);
            lv_snprintf(e->dob,  sizeof(e->dob),  "%s", h.patientDob);
            e->gender    = h.gender;
            e->exams     = 1;
            e->lastEpoch = h.startEpoch;
        }
    }
    return count;
}

uint32_t patientArchiveCount(void) { return count; }

const patientEntry_t * patientArchiveAt(uint32_t i)
{
    return (i < count) ? &list[i] : NULL;
}

bool patientArchiveSelect(uint32_t i)
{
    const patientEntry_t * e = patientArchiveAt(i);
    if(!e) return false;

    lv_snprintf(mdcap.patient.name, sizeof(mdcap.patient.name), "%s", e->name);
    lv_snprintf(mdcap.patient.dateOfBirth, sizeof(mdcap.patient.dateOfBirth),
                "%s", e->dob);
    mdcap.patient.gender = (patientGender_t)e->gender;

    /* Peso e altura NAO vem do arquivo, de proposito: mudam entre internacoes e
     * sao justamente o que o operador tem de conferir a cada exame. Trazer os
     * do exame anterior faria alguem medir com o peso de tres meses atras sem
     * perceber.
     *
     * ZERADOS, e nao apenas nao-preenchidos: desde que a tela de cadastro passou
     * a mostrar o modelo, deixar o valor anterior no lugar exibiria o peso do
     * PACIENTE ANTERIOR no campo do recem-escolhido — que e pior que trazer o
     * dele proprio de tres meses atras. Zero significa "nao informado" e a tela
     * mostra o campo em branco. */
    mdcap.patient.weightKg = 0;
    mdcap.patient.heightCm = 0;

    return true;
}
