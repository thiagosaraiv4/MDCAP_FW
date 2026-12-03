/**
 * @file patientArchive.c
 * @brief Lista de pacientes derivada dos exames (ver patientArchive.h).
 */

#include "app.h"
#include "patientArchive.h"

#include "lvgl.h"

static patientEntry_t list[PATIENT_MAX];
static uint32_t       count;

/* O que o ultimo select trouxe de exame anterior, para a tela pedir conferencia. */
static uint16_t s_restW, s_restH;
static uint32_t s_restEpoch;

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
                    /* lastEpoch fica com o do exame mais novo (o primeiro da
                     * varredura), mesmo sem hora (0, "sem data"): pegar o
                     * maior epoch mostrava a data de um exame mais antigo
                     * quando o ultimo tinha sido gravado sem relogio (PEN-123). */
                    /* A varredura vem do mais recente para o mais antigo: so
                     * preenche o que o exame mais novo nao tinha. */
                    if(list[k].weightKg == 0 && h.weightKg != 0) {
                        list[k].weightKg    = h.weightKg;
                        list[k].weightEpoch = h.startEpoch;
                    }
                    if(list[k].heightCm == 0 && h.heightCm != 0) {
                        list[k].heightCm    = h.heightCm;
                        list[k].heightEpoch = h.startEpoch;
                    }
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
            e->weightKg    = h.weightKg;
            e->heightCm    = h.heightCm;
            e->weightEpoch = h.weightKg ? h.startEpoch : 0;
            e->heightEpoch = h.heightCm ? h.startEpoch : 0;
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

    lv_snprintf(hmbl.patient.name, sizeof(hmbl.patient.name), "%s", e->name);
    lv_snprintf(hmbl.patient.dateOfBirth, sizeof(hmbl.patient.dateOfBirth),
                "%s", e->dob);
    hmbl.patient.gender = (patientGender_t)e->gender;

    /* PESO E ALTURA VEM DO EXAME MAIS RECENTE DELE (21/09/2026).
     *
     * Ate esta data eram ZERADOS aqui, de proposito — mudam entre internacoes,
     * e trazer os de meses atras podia passar sem conferencia. O custo era o
     * defeito relatado: depois de reiniciar, o operador buscava o paciente e o
     * peso e a altura gravados no exame sumiam, e com eles o predito de REE.
     *
     * A intencao continua de pe por outro meio: a tela de cadastro pergunta,
     * com a data, antes de seguir (patientArchiveRestored). E o que era o
     * segundo motivo para zerar tambem continua coberto — o valor e SEMPRE o do
     * paciente escolhido, nunca o do anterior: sem exame com peso, fica zero. */
    hmbl.patient.weightKg = e->weightKg;
    hmbl.patient.heightCm = e->heightCm;

    s_restW = e->weightKg;
    s_restH = e->heightCm;
    s_restEpoch = 0;
    if(e->weightEpoch) s_restEpoch = e->weightEpoch;
    if(e->heightEpoch && (s_restEpoch == 0 || e->heightEpoch < s_restEpoch))
        s_restEpoch = e->heightEpoch;

    return true;
}

bool patientArchiveRestored(uint16_t * weightKg, uint16_t * heightCm, uint32_t * epoch)
{
    if(s_restW == 0 && s_restH == 0) return false;
    if(weightKg) *weightKg = s_restW;
    if(heightCm) *heightCm = s_restH;
    if(epoch)    *epoch    = s_restEpoch;
    return true;
}

void patientArchiveForgetRestored(void)
{
    s_restW = 0;
    s_restH = 0;
    s_restEpoch = 0;
}
