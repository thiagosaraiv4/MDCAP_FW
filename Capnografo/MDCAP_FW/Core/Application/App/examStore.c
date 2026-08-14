/**
 * @file examStore.c
 * @brief Armazenamento de exames e exportacao CSV (FW04, FW05).
 */

#include "app.h"
#include "examStore.h"

#include <string.h>
#include <stdio.h>

static const examBackend_t * be;

static examHeader_t curHeader;
static uint32_t     curId;
static bool         recording;

void examStoreSetBackend(const examBackend_t * backend)
{
    be = backend;
}

/* CRC-32 (polinomio IEEE refletido), calculado bit a bit.
 *
 * Sem tabela de propósito: 1 KB de flash para checar um cabecalho de ~100
 * bytes algumas vezes por exame nao se paga. Se um dia o CRC passar a cobrir
 * o arquivo inteiro, ai vale a tabela. */
static uint32_t crc32(const void * data, uint32_t len)
{
    const uint8_t * p = (const uint8_t *)data;
    uint32_t crc = 0xFFFFFFFFu;

    for(uint32_t i = 0; i < len; i++) {
        crc ^= p[i];
        for(int b = 0; b < 8; b++)
            crc = (crc >> 1) ^ (0xEDB88320u & (uint32_t)(-(int32_t)(crc & 1)));
    }
    return ~crc;
}

static uint32_t headerCrc(const examHeader_t * h)
{
    /* Tudo menos o proprio campo crc, que e o ultimo da struct. */
    return crc32(h, (uint32_t)(sizeof(examHeader_t) - sizeof(uint32_t)));
}

bool examStoreInit(void)
{
    recording = false;
    curId = 0;
    return (be && be->init) ? be->init() : false;
}

bool examStoreIsRecording(void)
{
    return recording;
}

bool examStoreBegin(uint32_t startEpoch, uint32_t sampleIntervalMs)
{
    if(!be || recording) return false;

    curId = be->create();
    if(curId == 0) return false;

    memset(&curHeader, 0, sizeof(curHeader));
    curHeader.magic            = EXAM_MAGIC;
    curHeader.formatVersion    = EXAM_FORMAT_VERSION;
    curHeader.headerSize       = (uint16_t)sizeof(examHeader_t);
    curHeader.startEpoch       = startEpoch;
    curHeader.sampleIntervalMs = sampleIntervalMs;
    curHeader.sampleCount      = 0;
    curHeader.gender           = (uint8_t)mdcap.patient.gender;
    curHeader.testMode         = (uint8_t)mdcap.monitor.testMode;
    curHeader.weightKg         = mdcap.patient.weightKg;
    curHeader.heightCm         = mdcap.patient.heightCm;

    /* strncpy sem terminador garantido e uma armadilha classica; os campos sao
     * zerados acima e copiamos no maximo len-1. */
    strncpy(curHeader.patientName, mdcap.patient.name, EXAM_NAME_LEN - 1);
    strncpy(curHeader.patientDob,  mdcap.patient.dateOfBirth, EXAM_DOB_LEN - 1);

    curHeader.crc = headerCrc(&curHeader);

    if(!be->write(curId, 0, &curHeader, sizeof(curHeader))) return false;

    recording = true;
    return true;
}

bool examStoreAppend(const examSample_t * sample)
{
    if(!recording || !sample) return false;

    uint32_t offset = (uint32_t)sizeof(examHeader_t)
                    + curHeader.sampleCount * (uint32_t)sizeof(examSample_t);

    if(!be->write(curId, offset, sample, sizeof(*sample))) return false;

    curHeader.sampleCount++;
    return true;
}

bool examStoreEnd(void)
{
    if(!recording) return false;

    /* A contagem so e conhecida no fim, entao o cabecalho e reescrito aqui.
     * Se faltar energia no meio do exame, o arquivo fica com sampleCount = 0 e
     * as amostras gravadas; a recuperacao (deduzir a contagem pelo tamanho do
     * arquivo) e trabalho para quando houver energia de reserva definida. */
    curHeader.crc = headerCrc(&curHeader);
    bool ok = be->write(curId, 0, &curHeader, sizeof(curHeader));

    /* So encerra se de fato gravou. Antes zerava sempre, e ai a segunda
     * tentativa caia no if(!recording) acima e devolvia false para sempre:
     * quem falhasse ao salvar nao tinha como tentar de novo, e o exame ficava
     * com sampleCount = 0 no arquivo, ilegivel. Continuando "gravando", as
     * amostras seguem sendo acrescentadas e o operador pode repetir o
     * Finalizar quando a causa passar. */
    if(ok) recording = false;
    return ok;
}

void examStoreAbort(void)
{
    if(!recording) return;
    recording = false;
    if(be && be->remove) be->remove(curId);
    curId = 0;
}

static bool readHeader(uint32_t id, examHeader_t * h)
{
    if(!be->read(id, 0, h, sizeof(*h)))      return false;
    if(h->magic != EXAM_MAGIC)               return false;
    if(h->formatVersion > EXAM_FORMAT_VERSION) return false;  /* gravado por firmware mais novo */
    if(h->crc != headerCrc(h))               return false;
    return true;
}

bool examStoreReadHeader(uint32_t id, examHeader_t * out)
{
    return (be && out) ? readHeader(id, out) : false;
}

uint32_t examStoreSampleCount(uint32_t id)
{
    examHeader_t h;
    return examStoreReadHeader(id, &h) ? h.sampleCount : 0;
}

bool examStoreReadSample(uint32_t id, uint32_t i, examSample_t * out)
{
    if(!be || !out) return false;

    /* Confere contra o cabecalho antes de ler: indice alem do fim leria lixo do
     * arquivo e devolveria true, o que e pior que devolver false. */
    if(i >= examStoreSampleCount(id)) return false;

    uint32_t off = (uint32_t)sizeof(examHeader_t) + i * (uint32_t)sizeof(examSample_t);
    return be->read(id, off, out, sizeof(*out));
}

uint32_t examStoreCount(void)
{
    return (be && be->count) ? be->count() : 0;
}

uint32_t examStoreList(examInfo_t * out, uint32_t max, uint32_t skip)
{
    if(!be || !out || max == 0) return 0;

    /* O buffer local nao limita mais o alcance: ele so precisa comportar uma
     * pagina. Antes eram 64 fixos a partir do mais recente, e o que caisse
     * alem disso nao existia para a tela. */
    uint32_t ids[EXAM_PAGE_MAX];
    if(max > EXAM_PAGE_MAX) max = EXAM_PAGE_MAX;

    uint32_t n = be->list(ids, max, skip);
    uint32_t k = 0;

    for(uint32_t i = 0; i < n && k < max; i++) {
        examHeader_t h;
        if(!readHeader(ids[i], &h)) continue;   /* corrompido ou incompativel: pula */

        out[k].id               = ids[i];
        out[k].startEpoch       = h.startEpoch;
        out[k].sampleCount      = h.sampleCount;
        out[k].sampleIntervalMs = h.sampleIntervalMs;
        out[k].testMode         = h.testMode;
        memcpy(out[k].patientName, h.patientName, EXAM_NAME_LEN);
        k++;
    }
    return k;
}

uint32_t examStoreRecordingId(void)
{
    return recording ? curId : 0;
}

bool examStoreDelete(uint32_t id)
{
    /* Apagar o exame em gravacao arrancaria o arquivo por baixo das escritas
     * seguintes: examStoreAppend continuaria mirando curId, agora inexistente,
     * e cada amostra viraria falha de escrita. Recusa e deixa a tela explicar,
     * que e melhor do que aceitar e quebrar depois. */
    if(recording && id == curId) return false;

    return (be && be->remove) ? be->remove(id) : false;
}

/* ---------------------------------------------------------------------------
 * Exportacao CSV
 * ------------------------------------------------------------------------- */

/** Float em convencao pt-BR: virgula decimal, sem separador de milhar (numero
 *  para planilha nao leva ponto de milhar, senao vira texto). */
static int fmtBR(char * buf, size_t n, float v, int decimals)
{
    int32_t mult = 1;
    for(int i = 0; i < decimals; i++) mult *= 10;

    bool neg = (v < 0);
    if(neg) v = -v;

    uint32_t scaled = (uint32_t)(v * mult + 0.5f);
    uint32_t ip = scaled / mult;
    uint32_t fp = scaled % mult;

    if(decimals == 0) return snprintf(buf, n, "%s%u", neg ? "-" : "", (unsigned)ip);
    if(decimals == 1) return snprintf(buf, n, "%s%u,%01u", neg ? "-" : "", (unsigned)ip, (unsigned)fp);
    return snprintf(buf, n, "%s%u,%02u", neg ? "-" : "", (unsigned)ip, (unsigned)fp);
}

static bool emit(const char * s)
{
    return be->exportWrite(s, (uint32_t)strlen(s));
}

bool examStoreExportCsv(uint32_t id, const char * destPath,
                        const examCsvSummary_t * sum)
{
    if(!be || !be->exportOpen) return false;

    examHeader_t h;
    if(!readHeader(id, &h)) return false;
    if(!be->exportOpen(destPath)) return false;

    char line[320];
    char f[8][24];

    /* Cabecalho do exame como linhas de metadado antes da tabela. O medico abre
     * um arquivo so e ve de quem e o exame, sem depender do nome do arquivo.
     *
     * OS ROTULOS DO CSV FICAM EM PORTUGUES FIXO, DE PROPOSITO. Nao passam pelo
     * i18n e nao devem passar: o CSV nao e tela, e formato de arquivo. Se ele
     * mudasse com o idioma do aparelho, a mesma planilha ou script que le
     * "Paciente" pararia de funcionar ao trocar o idioma, e dois exames do
     * mesmo servico sairiam com esquemas diferentes.
     *
     * Isto foi decidido em 14/08/2026, depois de a varredura de traducao
     * encontrar estes rotulos. Nao e esquecimento: se voce veio ate aqui para
     * "corrigir", leia "Binario para guardar, CSV para exportar" na secao 4 do
     * ESTADO_DO_PROJETO.md antes. */
    snprintf(line, sizeof(line), "Paciente;%s\r\n", h.patientName);            emit(line);
    snprintf(line, sizeof(line), "Nascimento;%s\r\n", h.patientDob);           emit(line);
    snprintf(line, sizeof(line), "Sexo;%s\r\n",
             h.gender == 1 ? "Masculino" : (h.gender == 2 ? "Feminino" : "Nao informado")); emit(line);
    /* Zero significa "nao informado" e nao "pesa zero". Escrever o numero cru
     * poe no arquivo um valor que parece medido; quem abrir a planilha depois
     * nao tem como distinguir. */
    if(h.weightKg) snprintf(line, sizeof(line), "Peso (kg);%u\r\n", (unsigned)h.weightKg);
    else           snprintf(line, sizeof(line), "Peso (kg);nao informado\r\n");
    emit(line);

    if(h.heightCm) snprintf(line, sizeof(line), "Altura (cm);%u\r\n", (unsigned)h.heightCm);
    else           snprintf(line, sizeof(line), "Altura (cm);nao informado\r\n");
    emit(line);
    snprintf(line, sizeof(line), "Modo;%s\r\n",
             h.testMode == 0 ? "Ventilador" : "Espontaneo");                   emit(line);
    snprintf(line, sizeof(line), "Amostras;%u\r\n", (unsigned)h.sampleCount);  emit(line);
    snprintf(line, sizeof(line), "Intervalo (s);%u\r\n",
             (unsigned)(h.sampleIntervalMs / 1000u));                          emit(line);

    /* Bloco do intervalo de media, quando ha um escolhido.
     *
     * Vem ANTES da tabela e depois dos dados do paciente, porque e o que o
     * medico procura primeiro: o resto do arquivo e a evidencia de onde este
     * numero saiu. Os dois coeficientes de variacao entram junto — media sem
     * dispersao nao diz se o trecho era estavel. */
    if(sum) {
        char v[8][24];
        emit("\r\n");
        snprintf(line, sizeof(line), "Intervalo de media;%02u:%02u - %02u:%02u\r\n",
                 (unsigned)(sum->startSec / 60), (unsigned)(sum->startSec % 60),
                 (unsigned)(sum->endSec / 60),   (unsigned)(sum->endSec % 60));  emit(line);
        snprintf(line, sizeof(line), "Amostras na media;%u\r\n",
                 (unsigned)sum->samples);                                        emit(line);

        fmtBR(v[0], sizeof(v[0]), sum->REE,  0);
        fmtBR(v[1], sizeof(v[1]), sum->RQ,   2);
        fmtBR(v[2], sizeof(v[2]), sum->VO2,  0);
        fmtBR(v[3], sizeof(v[3]), sum->VCO2, 0);
        fmtBR(v[4], sizeof(v[4]), sum->cvVO2,  1);
        fmtBR(v[5], sizeof(v[5]), sum->cvVCO2, 1);

        snprintf(line, sizeof(line), "REE medio (kcal/dia);%s\r\n", v[0]);     emit(line);
        snprintf(line, sizeof(line), "RQ medio;%s\r\n",             v[1]);     emit(line);
        snprintf(line, sizeof(line), "VO2 medio (mL/min);%s\r\n",   v[2]);     emit(line);
        snprintf(line, sizeof(line), "VCO2 medio (mL/min);%s\r\n",  v[3]);     emit(line);
        snprintf(line, sizeof(line), "CV VO2 (%%);%s\r\n",          v[4]);     emit(line);
        snprintf(line, sizeof(line), "CV VCO2 (%%);%s\r\n",         v[5]);     emit(line);
        /* Amostra suspeita e a gravada com o sinal comprometido. Uma que seja
         * no intervalo ja muda a leitura do resultado, entao o numero vai para
         * o arquivo mesmo quando e zero. */
        snprintf(line, sizeof(line), "Amostras suspeitas na media;%u\r\n",
                 (unsigned)sum->suspect);                                        emit(line);
    }

    emit("\r\n");

    /* Ponto e virgula como separador: com virgula decimal, virgula separadora
     * quebraria as colunas no Excel em portugues, que e onde este arquivo vai
     * ser aberto. CRLF pelo mesmo motivo. */
    emit("Tempo (s);REE (kcal/dia);RQ;VO2 (mL/min);VCO2 (mL/min);"
         "FiO2 (%);FeO2 (%);FeCO2 (%);VT (mL);VE (L/min);FR (irpm);"
         "Estavel;Marcador\r\n");

    uint32_t off = sizeof(examHeader_t);
    for(uint32_t i = 0; i < h.sampleCount; i++) {
        examSample_t s;
        if(!be->read(id, off, &s, sizeof(s))) break;
        off += (uint32_t)sizeof(s);

        fmtBR(f[0], sizeof(f[0]), s.REE,   0);
        fmtBR(f[1], sizeof(f[1]), s.RQ,    2);
        fmtBR(f[2], sizeof(f[2]), s.VO2,   0);
        fmtBR(f[3], sizeof(f[3]), s.VCO2,  0);
        fmtBR(f[4], sizeof(f[4]), s.FiO2,  1);
        fmtBR(f[5], sizeof(f[5]), s.FeO2,  1);
        fmtBR(f[6], sizeof(f[6]), s.FeCO2, 1);
        fmtBR(f[7], sizeof(f[7]), s.VE,    1);

        snprintf(line, sizeof(line),
                 "%u;%s;%s;%s;%s;%s;%s;%s;%u;%s;%u;%s;%s\r\n",
                 (unsigned)s.t_s, f[0], f[1], f[2], f[3], f[4], f[5], f[6],
                 (unsigned)s.VT, f[7], (unsigned)s.FR,
                 (s.flags & EXAM_FLAG_STEADY) ? "sim" : "nao",
                 (s.flags & EXAM_FLAG_MARKER) ? "sim" : "");
        emit(line);
    }

    return be->exportClose();
}
