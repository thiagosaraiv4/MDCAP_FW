/**
 * @file examStore.c
 * @brief Armazenamento de exames e exportacao CSV (FW04, FW05).
 */

#include "app.h"
#include "examStore.h"
#include "calibration.h"   /* calFactorsIsMeasurable: o predicado de nao-finito do projeto */
#include "crc32.h"
#include "substrates.h"

#include <string.h>
#include <stdio.h>

static const examBackend_t * be;

static examHeader_t curHeader;
static uint32_t     curId;
static bool         recording;

/* Quantas notas o exame em curso ja tem. O TEXTO nao mora aqui: desde a versao
 * 2 do formato cada nota vai direto para o disco, na area reservada. O buffer
 * de RAM que existia (32 x 64 B) sumiu junto com o defeito dele — numa
 * internacao de dias, a falta de energia zerava horas de anotacao. */
static uint16_t     curNoteCount;

/* De quantas em quantas amostras o cabecalho e reescrito.
 *
 * O cabecalho carrega a contagem, e ate 18/08/2026 ele so era gravado no
 * fechamento: um exame interrompido ficava com sampleCount = 0 e ilegivel, com
 * todas as amostras la dentro. Em exame de 40 minutos isso era azar; numa
 * internacao de quatro dias e o caso esperado.
 *
 * 60 amostras = 10 min a 10 s, 1 h a 60 s. Nao precisa ser menor porque a
 * recuperacao pelo TAMANHO do arquivo (ver readHeader) ja devolve a contagem
 * exata; o cabecalho fresco e o caminho normal, nao o de emergencia. */
#define EXAM_FLUSH_SAMPLES 60u

void examStoreSetBackend(const examBackend_t * backend)
{
    be = backend;
}

/* ----- deslocamentos, que dependem da versao do formato -----
 *
 * Ver o comentario de EXAM_FORMAT_VERSION em examStore.h para os tres layouts.
 * Estas tres funcoes sao o UNICO lugar que sabe a diferenca; qualquer conta de
 * posicao feita fora delas volta a quebrar a leitura dos exames antigos. */
/** Bytes do cabecalho NO ARQUIVO: 108 desde a v3, 104 antes (D-20). Nunca
 *  sizeof(examHeader_t), que e o da versao mais nova. */
static uint32_t examHeaderBytes(const examHeader_t * h)
{
    return (EXAM_VERSION_OF(h->formatVersion) >= 3u) ? EXAM_HEADER_BYTES_V3
                                                     : EXAM_HEADER_BYTES_V2;
}

static uint32_t samplesOffset(const examHeader_t * h)
{
    if(EXAM_VERSION_OF(h->formatVersion) < 2u) return examHeaderBytes(h);
    return examHeaderBytes(h)
         + (uint32_t)EXAM_NOTE_MAX * (uint32_t)sizeof(examNote_t);
}

static uint32_t noteOffset(const examHeader_t * h, uint16_t i)
{
    /* Na v1 as notas vinham depois das amostras, entao a posicao delas depende
     * da contagem — que e justamente o que se perde numa interrupcao. E por
     * isso que arquivo v1 interrompido nao tem conserto. */
    if(EXAM_VERSION_OF(h->formatVersion) < 2u)
        return examHeaderBytes(h)
             + h->sampleCount * (uint32_t)sizeof(examSample_t)
             + (uint32_t)i * (uint32_t)sizeof(examNote_t);

    return examHeaderBytes(h)
         + (uint32_t)i * (uint32_t)sizeof(examNote_t);
}

static uint32_t headerCrc(const examHeader_t * h)
{
    /* Tudo menos o proprio campo crc, que e o ultimo da struct. */
    return crc32(h, (uint32_t)(sizeof(examHeader_t) - sizeof(uint32_t)));
}

/** Reescreve o cabecalho com a contagem corrente. */
static bool flushHeader(void)
{
    curHeader.crc = headerCrc(&curHeader);
    return be->write(curId, 0, &curHeader, sizeof(curHeader));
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
    curNoteCount = 0;
    curHeader.magic            = EXAM_MAGIC;
    /* ABERTO ate o fechamento (R16-07, decisao D-14): se o aparelho reiniciar
     * antes de examStoreEnd, o arquivo fica dizendo que a gravacao nao acabou.
     * Ver EXAM_VERSION_OPEN. */
    curHeader.formatVersion    = (uint16_t)(EXAM_FORMAT_VERSION | EXAM_VERSION_OPEN);
    curHeader.headerSize       = (uint16_t)sizeof(examHeader_t);
    curHeader.startEpoch       = startEpoch;
    curHeader.sampleIntervalMs = sampleIntervalMs;
    curHeader.sampleCount      = 0;
    curHeader.gender           = (uint8_t)hmbl.patient.gender;
    curHeader.testMode         = (uint8_t)hmbl.monitor.testMode;
    curHeader.examType         = (uint16_t)hmbl.monitor.examType;
    curHeader.weightKg         = hmbl.patient.weightKg;
    curHeader.heightCm         = hmbl.patient.heightCm;
    /* O nitrogenio digitado ANTES de gravar, em "Pronto" (D-20). Depois do
     * inicio ele entra por examStoreSetUrineN. */
    curHeader.urineN_dg        = hmbl.monitor.urineN_dg;

    /* strncpy sem terminador garantido e uma armadilha classica; os campos sao
     * zerados acima e copiamos no maximo len-1. */
    strncpy(curHeader.patientName, hmbl.patient.name, EXAM_NAME_LEN - 1);
    strncpy(curHeader.patientDob,  hmbl.patient.dateOfBirth, EXAM_DOB_LEN - 1);

    curHeader.crc = headerCrc(&curHeader);

    if(!be->write(curId, 0, &curHeader, sizeof(curHeader))) {
        /* Sem cabecalho, o arquivo recem-criado nao serve para nada (R16-29,
         * revisao de 16/10/2026): ficava vazio no disco, um a cada tentativa
         * de comecar a gravar com a memoria recusando. */
        if(be->remove) (void)be->remove(curId);
        curId = 0;
        return false;
    }

    recording = true;
    return true;
}

bool examStoreAppend(const examSample_t * sample)
{
    if(!recording || !sample) return false;

    uint32_t offset = samplesOffset(&curHeader)
                    + curHeader.sampleCount * (uint32_t)sizeof(examSample_t);

    if(!be->write(curId, offset, sample, sizeof(*sample))) return false;

    curHeader.sampleCount++;

    /* Cabecalho fresco de tempos em tempos. Falhar aqui NAO derruba a amostra,
     * que ja esta no arquivo: perder a contagem e recuperavel pelo tamanho,
     * perder a medida nao. */
    if((curHeader.sampleCount % EXAM_FLUSH_SAMPLES) == 0u) flushHeader();

    return true;
}

bool examStoreNote(uint32_t t_s, const char * text)
{
    if(!recording || !text || text[0] == '\0') return false;
    if(curNoteCount >= EXAM_NOTE_MAX) return false;

    examNote_t n;
    memset(&n, 0, sizeof(n));
    n.t_s = t_s;
    /* Zerado acima e copiando no maximo len-1: o terminador esta garantido. */
    strncpy(n.text, text, EXAM_NOTE_LEN - 1);

    /* Ponto e virgula separa as colunas do CSV: um deles dentro da nota
     * quebraria a linha em duas colunas no Excel, e o texto do operador
     * deslocaria as medidas para a direita. Vira virgula, que le igual.
     * CR e LF pelo mesmo motivo, com mais gravidade: partiriam a LINHA. */
    for(uint32_t i = 0; i < EXAM_NOTE_LEN; i++) {
        char c = n.text[i];
        if(c == ';') n.text[i] = ',';
        else if(c == '\r' || c == '\n') n.text[i] = ' ';
    }

    /* DISCO AGORA, e nao no fechamento.
     *
     * Numa internacao de dias, guardar as notas em RAM ate o fim significa
     * perder todas na primeira falta de energia — inclusive as do primeiro
     * dia, escritas 90 horas antes. A area reservada na frente do arquivo
     * existe justamente para esta escrita ter para onde ir. */
    if(!be->write(curId, noteOffset(&curHeader, curNoteCount), &n, sizeof(n)))
        return false;

    curNoteCount++;
    curHeader.noteCount = curNoteCount;

    /* Cabecalho na sequencia: sem ele o arquivo teria a nota gravada e o
     * cabecalho dizendo que ela nao existe, e ninguem a leria. Nota e rara,
     * entao gravar o cabecalho a cada uma nao pesa. */
    /* E O RETORNO DELE E O DA NOTA (PEN-115, revisao de 01/12/2026). Era
     * descartado, e a nota dava true com o cabecalho no disco dizendo que ela
     * nao existe. Falhando, a contagem VOLTA, como no nitrogenio: falso quer
     * dizer "nada mudou". Ficando, o proximo flush ou o fechamento levaria ao
     * disco uma nota que a tela disse que nao gravou. O texto que ja foi para a
     * vaga fica la sem contar, e a proxima nota escreve por cima dele. */
    if(!flushHeader()) {
        curNoteCount--;
        curHeader.noteCount = curNoteCount;
        return false;
    }
    return true;
}

uint16_t examStoreNoteCount(void)
{
    return curNoteCount;
}

bool examStoreNoteAt(uint16_t i, examNote_t * out)
{
    if(!out || !recording || i >= curNoteCount) return false;
    if(!be->read(curId, noteOffset(&curHeader, i), out, sizeof(*out))) return false;
    out->text[EXAM_NOTE_LEN - 1] = 0;
    return true;
}

bool examStoreEnd(void)
{
    if(!recording) return false;

    /* Fechar virou o CASO NORMAL e nao a unica chance.
     *
     * Ate a versao 1 do formato esta era a unica escrita do cabecalho, e as
     * notas so aqui iam para o disco. Agora as notas ja estao gravadas desde o
     * instante em que foram escritas, e a contagem de amostras vem sendo
     * atualizada a cada EXAM_FLUSH_SAMPLES — o que sobra para o fechamento e
     * carimbar a contagem final. Um exame que nunca chega aqui, porque acabou
     * a energia no terceiro dia, continua legivel. */
    /* E e esta escrita que FECHA o arquivo (R16-07): o cabecalho final vai sem
     * o bit de aberto. Numa copia, e nao em curHeader: se a escrita falhar, a
     * gravacao continua, e os flushes seguintes nao podem dar por fechado um
     * exame que ainda grava. */
    examHeader_t fim = curHeader;
    fim.formatVersion = (uint16_t)EXAM_FORMAT_VERSION;
    fim.crc = headerCrc(&fim);
    bool ok = be->write(curId, 0, &fim, sizeof(fim));
    if(ok) curHeader = fim;

    /* So encerra se de fato gravou. Antes zerava sempre, e ai a segunda
     * tentativa caia no if(!recording) acima e devolvia false para sempre:
     * quem falhasse ao salvar nao tinha como tentar de novo, e o exame ficava
     * com sampleCount = 0 no arquivo, ilegivel. Continuando "gravando", as
     * amostras seguem sendo acrescentadas e o operador pode repetir o
     * Finalizar quando a causa passar. */
    if(ok) recording = false;
    return ok;
}

bool examStoreAbort(void)
{
    if(!recording) return false;
    recording = false;
    /* O RETORNO DO REMOVER SAI DAQUI (PEN-115, revisao de 01/12/2026). Era
     * descartado: a remocao que falhava deixava no disco o arquivo do exame
     * descartado, ainda com o bit de aberto, e ele voltava na lista e no aviso
     * do arranque como "interrompido por reinicio". A gravacao acaba do mesmo
     * jeito (nao ha exame a continuar); o falso diz que o arquivo ficou. O
     * examFlow guarda o id dele (examFlowDescarteQueFicou); o que mostrar ao
     * operador e a decisao 61 da folha de 03/12. */
    bool removeu = (be && be->remove) ? be->remove(curId) : false;
    /* UMA SEGUNDA TENTATIVA (segunda revisao de 03/12/2026): falha passageira
     * de E/S nao deve deixar para tras um exame que o operador descartou. */
    if(!removeu && be && be->remove) removeu = be->remove(curId);
    curId = 0;
    return removeu;
}

/* Contagem que o cabecalho trazia antes do recorte pelo tamanho, do ultimo
 * readHeader que se leu (PEN-111). Maior que a contagem devolvida = arquivo
 * cortado. So o laco usa o examStore, e cada leitor a consulta logo depois. */
static uint32_t s_contagemDoCabecalho;

static bool readHeader(uint32_t id, examHeader_t * h)
{
    /* O CABECALHO TEM DOIS TAMANHOS (D-20): 104 bytes ate a v2, 108 desde a
     * v3. Os 104 primeiros existem em qualquer versao, e os 100 primeiros
     * sao os mesmos campos: le-se 104, e a versao diz o resto. Ler 108 de
     * um v2 poria 4 bytes da area de notas no lugar do crc, e todo exame
     * antigo seria recusado. */
    uint8_t bruto[EXAM_HEADER_BYTES_V2];
    if(!be->read(id, 0, bruto, EXAM_HEADER_BYTES_V2)) return false;
    memset(h, 0, sizeof(*h));
    memcpy(h, bruto, EXAM_HEADER_BYTES_V2 - 4u);
    if(h->magic != EXAM_MAGIC)               return false;
    /* Sem o bit de aberto (R16-07): ele diz se a gravacao acabou, e nao de
     * que versao e o arquivo. */
    if(EXAM_VERSION_OF(h->formatVersion) > EXAM_FORMAT_VERSION) return false;  /* gravado por firmware mais novo */
    if(EXAM_VERSION_OF(h->formatVersion) >= 3u) {
        if(!be->read(id, 0, h, sizeof(*h)))  return false;
        if(h->crc != headerCrc(h))           return false;
    }
    else {
        /* v1 e v2: o crc e o dos 100 bytes, e o nitrogenio fica 0, "nao
         * informado", que e a verdade sobre eles. */
        uint32_t crc;
        memcpy(&crc, bruto + EXAM_HEADER_BYTES_V2 - 4u, sizeof(crc));
        if(crc != crc32(bruto, EXAM_HEADER_BYTES_V2 - 4u)) return false;
        h->crc = crc;
    }

    /* Arquivo vindo de disco nao merece confianca (R16-28, revisao de
     * 16/10/2026). O CRC confere o que foi gravado, e nao que quem gravou
     * terminou as strings: sem terminador, a lista, o resultado e o CSV
     * varreriam memoria atras do nome. E sexo fora dos valores conhecidos vira
     * "nao informado", como o cadastro trata. */
    h->patientName[EXAM_NAME_LEN - 1] = '\0';
    h->patientDob[EXAM_DOB_LEN - 1]   = '\0';
    if(h->gender != (uint8_t)MALE && h->gender != (uint8_t)FEMALE) h->gender = (uint8_t)UNKNOW;

    /* RECUPERACAO PELO TAMANHO DO ARQUIVO.
     *
     * O cabecalho e reescrito a cada EXAM_FLUSH_SAMPLES, entao a contagem dele
     * pode estar ate 59 amostras atrasada — e, se a energia faltou antes do
     * primeiro flush, em zero. As amostras, essas, estao no disco. Como desde
     * a versao 2 elas comecam num deslocamento CONHECIDO, o tamanho do arquivo
     * diz quantas sao.
     *
     * Divisao inteira descarta de proposito um registro pela metade, que e o
     * que a queda de energia deixa para tras.
     *
     * So vale da v2 em diante (a v3 inclusive): no layout v1 as notas vinham DEPOIS das amostras, e o
     * tamanho do arquivo mistura as duas coisas — deduzir dali daria uma
     * contagem inflada pelas notas. Arquivo v1 interrompido nao tem conserto,
     * e e melhor le-lo como esta do que inventar amostras.
     *
     * E SO O EXAME ABERTO (revisao de 24/11/2026, B-3). O encerrado teve a
     * contagem escrita no fechamento, e ela e a verdade: um backend com
     * vaga pre-alocada, ou que devolve tamanho maior que o gravado, somava
     * amostras de lixo a um exame completo. Ver o contrato em examStore.h. */
    if(EXAM_VERSION_OF(h->formatVersion) >= 2u && be->size &&
       (h->formatVersion & EXAM_VERSION_OPEN) != 0u) {
        uint32_t tam   = be->size(id);
        uint32_t inicio = samplesOffset(h);
        if(tam > inicio) {
            uint32_t n = (tam - inicio) / (uint32_t)sizeof(examSample_t);
            if(n > h->sampleCount) h->sampleCount = n;
        }
    }

    /* ARQUIVO MENOR QUE O CABECALHO DIZ (PEN-111, AUD-CORE-APP-015). Um
     * backend cujo cabecalho chegou ao disco antes das amostras deixa a
     * contagem apontando para amostras que nao existem: a lista mostrava a
     * duracao inteira, a leitura em bloco que passava do fim devolvia 0 e o
     * grafico perdia as legiveis, e o CSV falhava inteiro. Aqui a contagem
     * desce ao que o tamanho sustenta, aberto ou encerrado: descer so tira o
     * que nao se le, ao contrario de subir (B-3). Tamanho menor que o proprio
     * cabecalho e erro do backend, e nao arquivo cortado: fica como esta.
     *
     * NAO VALE PARA O EXAME QUE ESTA GRAVANDO (segunda revisao de 03/12/2026).
     * Esse arquivo esta aberto para escrita: a contagem e a do ultimo cabecalho
     * gravado (ate um flush atrasada), so corrigida para CIMA pelo bloco
     * acima. Um backend que devolva o tamanho so do ultimo sync (FatFS sem
     * f_sync) faria o grafico ao vivo e o CSV perderem amostras que existem. */
    s_contagemDoCabecalho = h->sampleCount;
    if(EXAM_VERSION_OF(h->formatVersion) >= 2u && be->size &&
       !(recording && id == curId)) {
        uint32_t tam    = be->size(id);
        uint32_t inicio = samplesOffset(h);
        if(tam >= examHeaderBytes(h)) {
            uint32_t n = (tam > inicio)
                       ? (tam - inicio) / (uint32_t)sizeof(examSample_t) : 0u;
            if(n < h->sampleCount) h->sampleCount = n;
        }
    }
    return true;
}

bool examStoreReadHeader(uint32_t id, examHeader_t * out)
{
    return (be && out) ? readHeader(id, out) : false;
}

bool examStoreSetUrineN(uint32_t id, uint16_t dg)
{
    if(!be || id == 0u) return false;

    /* O QUE ESTA GRAVANDO: o cabecalho da RAM e reescrito ja, com o bit de
     * aberto (R16-07). Se a escrita falhar, o valor de antes VOLTA para o
     * curHeader: ficando, iria para o arquivo no proximo flush ou no
     * fechamento, com a tela dizendo que nao gravou e os arcos no valor
     * velho. Falso quer dizer "nada mudou". */
    if(recording && id == curId) {
        const uint16_t antes = curHeader.urineN_dg;
        curHeader.urineN_dg = dg;
        if(flushHeader()) return true;
        curHeader.urineN_dg = antes;
        return false;
    }

    /* JA FECHADO: le o cabecalho como esta no disco, e nao pelo readHeader,
     * que corrige a contagem pelo tamanho do arquivo: aqui so muda o
     * nitrogenio. O bit de aberto de um exame interrompido fica como esta. */
    examHeader_t h;
    if(!be->read(id, 0, &h, EXAM_HEADER_BYTES_V2)) return false;
    if(h.magic != EXAM_MAGIC) return false;
    const uint16_t v = EXAM_VERSION_OF(h.formatVersion);
    if(v < 3u || v > EXAM_FORMAT_VERSION) return false;   /* sem o campo: ver EXAM_FORMAT_VERSION */
    if(!be->read(id, 0, &h, sizeof(h))) return false;
    if(h.crc != headerCrc(&h)) return false;
    h.urineN_dg = dg;
    h.crc = headerCrc(&h);
    return be->write(id, 0, &h, sizeof(h));
}

bool examStoreHasUrineN(uint32_t id)
{
    if(recording && id == curId) return true;
    examHeader_t h;
    return be && id != 0u && readHeader(id, &h) && EXAM_VERSION_OF(h.formatVersion) >= 3u;
}

uint32_t examStoreSampleCount(uint32_t id)
{
    examHeader_t h;
    return examStoreReadHeader(id, &h) ? h.sampleCount : 0;
}

uint32_t examStoreSamplesCut(uint32_t id)
{
    examHeader_t h;
    if(!be || !readHeader(id, &h)) return 0u;
    return (s_contagemDoCabecalho > h.sampleCount)
         ? s_contagemDoCabecalho - h.sampleCount : 0u;
}

bool examStoreReadSample(uint32_t id, uint32_t i, examSample_t * out)
{
    if(!be || !out) return false;

    /* Le o cabecalho AQUI em vez de chamar examStoreSampleCount: sao a mesma
     * leitura, e daqui sai tambem a versao do formato, de que o deslocamento
     * depende.
     *
     * ABRE O ARQUIVO UMA VEZ POR AMOSTRA. Para ler uma, tudo bem; para encher
     * uma janela de grafico, nao — use examStoreReadSamples. */
    examHeader_t h;
    if(!readHeader(id, &h)) return false;

    /* Confere contra o cabecalho antes de ler: indice alem do fim leria lixo do
     * arquivo e devolveria true, o que e pior que devolver false. */
    if(i >= h.sampleCount) return false;

    uint32_t off = samplesOffset(&h) + i * (uint32_t)sizeof(examSample_t);
    return be->read(id, off, out, sizeof(*out));
}

uint32_t examStoreReadSamples(uint32_t id, uint32_t first, uint32_t n,
                              examSample_t * out)
{
    if(!be || !out || n == 0u) return 0u;

    examHeader_t h;
    if(!readHeader(id, &h)) return 0u;
    if(first >= h.sampleCount) return 0u;

    /* Trunca no fim em vez de recusar: quem arrasta o grafico ate a borda pede
     * uma janela que passa do fim do exame, e devolver zero ali apagaria a tela
     * inteira em vez de mostrar o pedaco que existe. */
    uint32_t resta = h.sampleCount - first;
    if(n > resta) n = resta;

    uint32_t off = samplesOffset(&h) + first * (uint32_t)sizeof(examSample_t);
    if(!be->read(id, off, out, n * (uint32_t)sizeof(examSample_t))) return 0u;
    return n;
}

uint32_t examStoreCount(void)
{
    return (be && be->count) ? be->count() : 0;
}

/* POR QUE o cabecalho nao se le (revisao de 24/11/2026, B-2). Magico certo e
 * versao maior que a deste firmware e exame de firmware mais novo, integro,
 * que este nao sabe ler (depois de um downgrade). Qualquer outra recusa e dano:
 * CRC, magico, leitura que falha. */
static uint8_t unreadableWhy(uint32_t id)
{
    uint8_t  b[offsetof(examHeader_t, formatVersion) + sizeof(uint16_t)];
    uint32_t magic;
    uint16_t ver;
    if(be->read(id, 0, b, sizeof(b))) {
        memcpy(&magic, b + offsetof(examHeader_t, magic), sizeof(magic));
        memcpy(&ver,   b + offsetof(examHeader_t, formatVersion), sizeof(ver));
        if(magic == EXAM_MAGIC && EXAM_VERSION_OF(ver) > EXAM_FORMAT_VERSION)
            return (uint8_t)EXAM_UNREADABLE_NEWER;
    }
    return (uint8_t)EXAM_UNREADABLE_DAMAGED;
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
        if(!readHeader(ids[i], &h)) {
            /* Corrompido ou incompativel. Ate 24/11/2026 era pulado (B-1 e B-2
             * da revisao daquele dia): contava no total e na paginacao, mas
             * nao aparecia nem se apagava, e o cabecalho rasgado por uma queda
             * no meio da reescrita escondia horas de amostras intactas. Agora
             * vem com o motivo e o resto zerado; a lista o mostra para apagar,
             * e quem abre exame (resultado, arquivo de pacientes) rele o
             * cabecalho e o pula. */
            memset(&out[k], 0, sizeof(out[k]));
            out[k].id         = ids[i];
            out[k].unreadable = unreadableWhy(ids[i]);
            k++;
            continue;
        }

        out[k].id               = ids[i];
        out[k].startEpoch       = h.startEpoch;
        out[k].sampleCount      = h.sampleCount;
        out[k].sampleIntervalMs = h.sampleIntervalMs;
        out[k].testMode         = h.testMode;
        out[k].examType         = h.examType;
        /* Zerado AQUI tambem: quem chama reusa o vetor (a lista o tem
         * estatico), e o legivel herdava o "ilegivel" da listagem anterior. */
        out[k].unreadable       = 0u;
        out[k].interrupted      = (uint8_t)(((h.formatVersion & EXAM_VERSION_OPEN) != 0u) &&
                                            !(recording && ids[i] == curId));
        memcpy(out[k].patientName, h.patientName, EXAM_NAME_LEN);
        k++;
    }
    return k;
}

uint32_t examStoreRecordingId(void)
{
    return recording ? curId : 0;
}

bool examStoreIsInterrupted(uint32_t id)
{
    examHeader_t h;
    if(!be || !readHeader(id, &h)) return false;
    /* Aberto no disco e nao e o que esta gravando: o aparelho reiniciou com
     * ele aberto (R16-07). O que esta gravando tem o bit de proposito. */
    return ((h.formatVersion & EXAM_VERSION_OPEN) != 0u) && !(recording && id == curId);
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

bool examSampleMeasurable(const examSample_t * s)
{
    return calFactorsIsMeasurable(s->REE)   && calFactorsIsMeasurable(s->RQ)    &&
           calFactorsIsMeasurable(s->VO2)   && calFactorsIsMeasurable(s->VCO2)  &&
           calFactorsIsMeasurable(s->FiO2)  && calFactorsIsMeasurable(s->FeO2)  &&
           calFactorsIsMeasurable(s->FeCO2) && calFactorsIsMeasurable(s->VE);
}

/** Float em convencao pt-BR: virgula decimal, sem separador de milhar (numero
 *  para planilha nao leva ponto de milhar, senao vira texto).
 *
 *  O que nao e medida sai VAZIO (AUD-CORE-APP-013): NaN para inteiro e
 *  comportamento indefinido, e saia zero, ou 3000000000, com cara de medido. */
static int fmtBR(char * buf, size_t n, float v, int decimals)
{
    if(!calFactorsIsMeasurable(v)) {
        if(n != 0u) buf[0] = 0;
        return 0;
    }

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

/** Le a i-esima nota do bloco que segue as amostras. */
static bool readNote(uint32_t id, const examHeader_t * h, uint16_t i, examNote_t * out)
{
    if(i >= h->noteCount) return false;
    if(!be->read(id, noteOffset(h, i), out, sizeof(*out))) return false;
    /* Arquivo vindo de disco nao merece confianca: sem isto, um bloco truncado
     * ou corrompido faria o snprintf do CSV varrer memoria atras do
     * terminador. */
    out->text[EXAM_NOTE_LEN - 1] = 0;
    return true;
}

/**
 * Texto do operador para uma celula do CSV (R16-25, revisao de 16/10/2026).
 *
 * O nome do paciente saia cru: um ";" nele partia a linha em duas colunas. E nem
 * o nome nem a nota tratavam aspas ou o comeco de formula: a planilha executa
 * como formula a celula que comeca com "=", "+", "-" ou "@" (injecao de CSV).
 * - O comeco de formula ganha um apostrofo na frente, que a planilha mostra e
 *   nao executa.
 * - ";" vira "," e quebra de linha vira espaco, como a nota ja fazia ao gravar.
 * - O campo com aspas sai entre aspas, com as de dentro dobradas, como o CSV
 *   manda.
 *
 * Na EXPORTACAO, e nao na gravacao: assim vale tambem para os exames ja
 * gravados. `n` tem de caber 2 x o texto + 4 (aspas dobradas, o apostrofo e as
 * aspas de fora); quem chama usa o dobro do campo.
 */
static void csvTexto(char * out, size_t n, const char * in)
{
    size_t o = 0;
    if(n == 0u) return;
    if(in == NULL) in = "";
    const bool aspas = (strchr(in, '"') != NULL);
    if(aspas && o + 1u < n) out[o++] = '"';
    if((in[0] == '=' || in[0] == '+' || in[0] == '-' || in[0] == '@' || in[0] == '\t') &&
       o + 1u < n)
        out[o++] = '\'';
    for(const char * p = in; *p != '\0'; p++) {
        char c = *p;
        if(c == ';')                    c = ',';
        else if(c == '\r' || c == '\n') c = ' ';
        if(c == '"') {
            if(o + 2u >= n) break;      /* sem meia aspa no fim */
            out[o++] = '"';
        }
        if(o + 1u >= n) break;
        out[o++] = c;
    }
    if(aspas && o + 1u < n) out[o++] = '"';
    out[o] = '\0';
}

/**
 * Motivo da invalidez em texto, para a coluna do CSV.
 *
 * Em PORTUGUES FIXO, como todo o resto do arquivo: CSV e formato, nao tela, e
 * um esquema que muda com o idioma do aparelho quebra a planilha de quem abre
 * dois exames do mesmo servico.
 *
 * Concatena quando ha mais de um: uma desconexao durante FiO2 alta e as duas
 * coisas, e escolher uma esconderia a outra de quem for auditar o exame.
 */
/* So para o texto da exportacao, e nunca gravado: a amostra relida que nao e
 * medida (examSampleMeasurable) nao tem bit no arquivo. */
#define WHY_ILEGIVEL (1u << 15)

static void whyText(char * buf, size_t n, uint16_t why)
{
    buf[0] = 0;
    if(why == 0u) return;

    struct { uint16_t bit; const char * txt; } tab[] = {
        { EXAM_WHY_SENSOR,      "sensor" },
        { EXAM_WHY_NO_FLOW,     "sem ventilacao" },
        { EXAM_WHY_FIO2_HIGH,   "FiO2 alta" },
        { EXAM_WHY_IMPLAUSIBLE, "valor implausivel" },
        { EXAM_WHY_CALIB,       "calibracao vencida" },
        { WHY_ILEGIVEL,         "valor ilegivel" },
    };

    size_t used = 0;
    for(uint32_t i = 0; i < sizeof(tab) / sizeof(tab[0]); i++) {
        if(!(why & tab[i].bit)) continue;
        int w = snprintf(buf + used, n - used, "%s%s",
                         used ? " + " : "", tab[i].txt);
        if(w <= 0 || (size_t)w >= n - used) break;
        used += (size_t)w;
    }
}

/* A exportacao em curso ainda vale? (R16-08, 16/10/2026)
 *
 * O retorno de emit() e o de be->read() eram descartados em todas as chamadas:
 * uma escrita que falhasse no meio (o pendrive cheio, ou arrancado) deixava um
 * CSV cortado no lugar, e a tela dizia "Exportado". Agora a primeira falha fica
 * aqui, as escritas seguintes nem sao tentadas, e examStoreExportCsv() devolve
 * false, que a lista de exames mostra como falha. */
static bool exportOk;

static bool emit(const char * s)
{
    if(exportOk && !be->exportWrite(s, (uint32_t)strlen(s))) exportOk = false;
    return exportOk;
}

/* Uma amostra para a exportacao, pelos dois lacos (a lista de eventos e a
 * tabela). A leitura que falha vira falha da exportacao: a lista sairia sem os
 * eventos depois do ponto, e a tabela, cortada, com cara de inteira. */
static bool leAmostraExport(uint32_t id, uint32_t off, examSample_t * s)
{
    if(exportOk && !be->read(id, off, s, sizeof(*s))) exportOk = false;
    return exportOk;
}

/* A proxima nota da exportacao. O fim das notas e falso e nao e falha; a leitura
 * que falha e as duas coisas (AUD-CORE-APP-031): sem isto, um setor ruim saia
 * como "Exportado", sem as notas daquele ponto em diante. */
static bool leNotaExport(uint32_t id, const examHeader_t * h, uint16_t i, examNote_t * out)
{
    if(i >= h->noteCount) return false;
    if(!exportOk) return false;
    if(!readNote(id, h, i, out)) exportOk = false;
    return exportOk;
}

/* Anda o cursor ate a nota do instante `t_s`, deixando para tras a que nao tem
 * amostra (AUD-CORE-APP-030). O cursor so andava ao casar: a nota de uma amostra
 * recusada segurava todas as seguintes fora do CSV. Vale tambem para os arquivos
 * ja gravados, e por isso aqui, e nao so na gravacao. */
static bool notaAte(uint32_t id, const examHeader_t * h, uint16_t * i, examNote_t * nt,
                    bool tem, uint32_t t_s)
{
    while(tem && nt->t_s < t_s) {
        (*i)++;
        tem = leNotaExport(id, h, *i, nt);
    }
    return tem;
}

bool examStoreExportCsv(uint32_t id, const char * destPath,
                        const examCsvSummary_t * sum)
{
    if(!be || !be->exportOpen) return false;

    examHeader_t h;
    if(!readHeader(id, &h)) return false;
    if(!be->exportOpen(destPath)) return false;
    exportOk = true;

    /* 512 e nao 320: a linha de amostra ganhou as colunas Nota e Motivo, e o
     * pior caso passou a nao caber. Somando os campos — 10 do tempo, sete
     * formatados de ate 23, VT, VE, FR, "estavel", "marcador", 59 de nota, 63 de
     * motivo e 16 de separadores — dao 348 bytes.
     *
     * Nao era estouro: o snprintf e limitado e apenas TRUNCA. Mas linha truncada
     * no meio de um campo, sem o CRLF do fim, desloca tudo o que vier depois na
     * planilha de quem abrir — e some calada, porque ninguem le o retorno. */
    char line[512];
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
    /* O nome passa pelo tratamento de texto do operador (R16-25). */
    char nomeCsv[2u * EXAM_NAME_LEN + 4u];
    csvTexto(nomeCsv, sizeof(nomeCsv), h.patientName);
    snprintf(line, sizeof(line), "Paciente;%s\r\n", nomeCsv);                  emit(line);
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
    /* O nitrogenio urinario (D-20), com a mesma regra do peso: zero e "nao
     * informado", e exame v1 ou v2 le zero. */
    if(h.urineN_dg) {
        fmtBR(f[0], sizeof(f[0]), (float)h.urineN_dg / 10.0f, 1);
        snprintf(line, sizeof(line), "Nitrogenio urinario (g/24h);%s\r\n", f[0]);
    }
    else snprintf(line, sizeof(line), "Nitrogenio urinario (g/24h);nao informado\r\n");
    emit(line);
    snprintf(line, sizeof(line), "Modo;%s\r\n",
             h.testMode == 0 ? "Ventilador" : "Espontaneo");                   emit(line);

    /* O tipo vai junto do modo: sao as duas coisas que decidem como o
     * arquivo deve ser lido. Sem ele, um CSV de quatro dias e um de meia
     * hora chegam identicos a quem for analisar. */
    snprintf(line, sizeof(line), "Tipo;%s\r\n",
             h.examType == (uint16_t)EXAM_CONTINUOUS ? "Continuo"
                                                     : "Pontual");    emit(line);

    /* QUANDO (R16-10, 16/10/2026). O inicio esta no cabecalho desde sempre e
     * nao saia no arquivo, que se chama exame-NNNNNN.csv: um laudo sem data nao
     * diz de que dia e. Hora LOCAL, como a tela mostra, em 24 h fixo: o CSV e
     * formato de arquivo, e nao muda com o ajuste da tela. */
    {
        struct tm tmv;
        if(appLocalTimeFromEpoch(h.startEpoch, &tmv))
            snprintf(line, sizeof(line), "Inicio;%02d/%02d/%04d %02d:%02d:%02d\r\n",
                     tmv.tm_mday, tmv.tm_mon + 1, tmv.tm_year + 1900,
                     tmv.tm_hour, tmv.tm_min, tmv.tm_sec);
        else
            snprintf(line, sizeof(line), "Inicio;nao registrado\r\n");
        emit(line);
    }
    /* COMO A GRAVACAO ACABOU (R16-07, decisao D-14 de 16/10/2026): o arquivo
     * de um exame que o reinicio interrompeu era igual ao de um completo. */
    {
        const bool aberto = (h.formatVersion & EXAM_VERSION_OPEN) != 0u;
        const bool emCurso = aberto && recording && id == curId;
        snprintf(line, sizeof(line), "Gravacao;%s\r\n",
                 emCurso ? "em curso" : aberto ? "interrompida por reinicio" : "encerrada");
        emit(line);
    }
    const uint32_t cortadas = (s_contagemDoCabecalho > h.sampleCount)
                            ? s_contagemDoCabecalho - h.sampleCount : 0u;
    snprintf(line, sizeof(line), "Amostras;%u\r\n", (unsigned)h.sampleCount);  emit(line);
    /* O CORTE DITO NO ARQUIVO (PEN-111): sem esta linha, o CSV de um exame
     * cortado seria igual ao de um que terminou ali. So aparece com corte. */
    if(cortadas) {
        snprintf(line, sizeof(line), "Amostras perdidas no fim do arquivo;%u\r\n",
                 (unsigned)cortadas);
        emit(line);
    }
    snprintf(line, sizeof(line), "Intervalo (s);%u\r\n",
             (unsigned)(h.sampleIntervalMs / 1000u));                          emit(line);
    /* A versao de QUEM EXPORTA (R16-10). A que gravou nao esta no cabecalho, e
     * escreve-la exigiria mudar o formato do arquivo; o rotulo diz qual das
     * duas e, para ninguem ler uma pela outra. */
    snprintf(line, sizeof(line), "Exportado pela versao;%s\r\n", HM_BL_VERSION); emit(line);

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

        /* Sem amostra valida na media, os quatro saem VAZIOS (R16-12,
         * 16/10/2026), pela mesma razao do CV logo abaixo: a media de nada e
         * zero, e "REE medio;0" e um numero que parece medido. */
        if(sum->samples == 0u) {
            v[0][0] = v[1][0] = v[2][0] = v[3][0] = '\0';
        }
        else {
            fmtBR(v[0], sizeof(v[0]), sum->REE,  0);
            fmtBR(v[1], sizeof(v[1]), sum->RQ,   2);
            fmtBR(v[2], sizeof(v[2]), sum->VO2,  0);
            fmtBR(v[3], sizeof(v[3]), sum->VCO2, 0);
        }
        /* Sem dado, o campo sai VAZIO (R-5): "0,0" no laudo diria estado
         * estacionario perfeito sobre um trecho sem amostra valida. */
        if(sum->cvVO2 < 0.0f)  v[4][0] = '\0';
        else                   fmtBR(v[4], sizeof(v[4]), sum->cvVO2,  1);
        if(sum->cvVCO2 < 0.0f) v[5][0] = '\0';
        else                   fmtBR(v[5], sizeof(v[5]), sum->cvVCO2, 1);

        snprintf(line, sizeof(line), "REE medio (kcal/dia);%s\r\n", v[0]);     emit(line);
        snprintf(line, sizeof(line), "RQ medio;%s\r\n",             v[1]);     emit(line);
        snprintf(line, sizeof(line), "VO2 medio (mL/min);%s\r\n",   v[2]);     emit(line);
        snprintf(line, sizeof(line), "VCO2 medio (mL/min);%s\r\n",  v[3]);     emit(line);
        /* De onde veio a energia, pela media do intervalo (D-19 e D-20). Sem
         * amostra valida, ou sem composicao possivel, os tres saem VAZIOS;
         * sem nitrogenio, a proteina sai vazia e gordura e carboidrato somam
         * 100, como na tela. */
        {
            const substrates_t c = (sum->samples == 0u)
                ? substratesCompute(0.0f, 0.0f, 0.0f, 0u)
                : substratesCompute(sum->RQ, sum->VO2, sum->VCO2, h.urineN_dg);
            if(c.ok) {
                snprintf(v[6], sizeof(v[6]), "%d", c.fat);
                snprintf(v[7], sizeof(v[7]), "%d", c.cho);
            }
            else v[6][0] = v[7][0] = '\0';
            snprintf(line, sizeof(line), "Gordura (%% da energia);%s\r\n",     v[6]); emit(line);
            snprintf(line, sizeof(line), "Carboidrato (%% da energia);%s\r\n", v[7]); emit(line);
            if(c.ok && c.hasProt) snprintf(v[6], sizeof(v[6]), "%d", c.prot);
            else                  v[6][0] = '\0';
            snprintf(line, sizeof(line), "Proteina (%% da energia);%s\r\n",    v[6]); emit(line);
        }
        snprintf(line, sizeof(line), "CV VO2 (%%);%s\r\n",          v[4]);     emit(line);
        snprintf(line, sizeof(line), "CV VCO2 (%%);%s\r\n",         v[5]);     emit(line);
        /* Amostra suspeita e a gravada com o sinal comprometido. Uma que seja
         * no intervalo ja muda a leitura do resultado, entao o numero vai para
         * o arquivo mesmo quando e zero. */
        /* "Descartadas" e nao "suspeitas": desde 18/08/2026 elas NAO entram na
         * media, e chamar de suspeita o que foi excluido faria pensar que o
         * numero acima ainda as contem. */
        snprintf(line, sizeof(line), "Amostras descartadas da media;%u\r\n",
                 (unsigned)sum->suspect);                                        emit(line);
    }

    /* ----- lista de eventos marcados -----
     *
     * A mesma informacao ja esta na coluna "Marcador" de cada linha, e mesmo
     * assim esta lista existe: um exame de uma hora a 10 s tem 360 linhas, e
     * achar as tres marcadas exige rolar ou filtrar. Quem abre o arquivo para
     * saber o que aconteceu quer isso em cima, nao espalhado.
     *
     * Sai mesmo quando nao houve marcador nenhum, dizendo isso. Bloco ausente
     * e ambiguo: nao da para distinguir "ninguem marcou" de "a versao que
     * gravou nao tinha esta lista".
     *
     * Custa uma segunda passada pelas amostras. E leitura sequencial de um
     * arquivo ja aberto, na exportacao, fora do caminho quente da aquisicao. */
    emit("\r\nEVENTOS MARCADOS\r\n");
    {
        uint32_t offEv = samplesOffset(&h);
        uint16_t ni    = 0;   /* proxima nota ainda nao consumida */
        uint32_t nEv   = 0;   /* marcadores encontrados ate aqui */
        examNote_t nt;
        bool temNota = leNotaExport(id, &h, ni, &nt);

        emit("Numero;Tempo (s);Tempo (h:mm:ss);Nota\r\n");

        for(uint32_t i = 0; i < h.sampleCount; i++) {
            examSample_t sv;
            if(!leAmostraExport(id, offEv, &sv)) break;
            offEv += (uint32_t)sizeof(sv);
            if(!(sv.flags & EXAM_FLAG_MARKER)) continue;

            nEv++;
            /* A nota casa pelo tempo. Marcador sem nota deixa a coluna vazia e
             * NAO consome a nota seguinte, senao um marcador sem texto rouba a
             * anotacao do proximo.
             *
             * O cursor so avanca DEPOIS de emitir. `texto` aponta para dentro
             * de `nt`, entao ler a proxima nota antes do snprintf sobrescreve
             * o texto que se ia imprimir — e cada linha sai com a nota da
             * linha seguinte. Foi assim que este laco nasceu, e o CSV saiu com
             * a mesma nota repetida em dois eventos. */
            const char * texto = "";
            char notaCsv[2u * EXAM_NOTE_LEN + 4u];
            temNota = notaAte(id, &h, &ni, &nt, temNota, sv.t_s);
            bool consumir = (temNota && nt.t_s == sv.t_s);
            if(consumir) {
                csvTexto(notaCsv, sizeof(notaCsv), nt.text);   /* R16-25 */
                texto = notaCsv;
            }

            unsigned t = (unsigned)sv.t_s;
            snprintf(line, sizeof(line), "%u;%u;%u:%02u:%02u;%s\r\n",
                     (unsigned)nEv, t, t / 3600u, (t / 60u) % 60u, t % 60u, texto);
            emit(line);

            if(consumir) {
                ni++;
                temNota = leNotaExport(id, &h, ni, &nt);
            }
        }

        if(nEv == 0) emit("Nenhum evento marcado neste exame\r\n");
    }

    emit("\r\n");

    /* Ponto e virgula como separador: com virgula decimal, virgula separadora
     * quebraria as colunas no Excel em portugues, que e onde este arquivo vai
     * ser aberto. CRLF pelo mesmo motivo. */
    emit("Tempo (s);REE (kcal/dia);RQ;VO2 (mL/min);VCO2 (mL/min);"
         "FiO2 (%);FeO2 (%);FeCO2 (%);VT (mL);VE (L/min);FR (irpm);"
         "Estavel;Marcador;Nota;Motivo\r\n");

    /* Segundo cursor de notas, independente do da lista de eventos acima: as
     * duas passadas percorrem o mesmo bloco e nao podem compartilhar posicao. */
    uint16_t   nrow = 0;
    examNote_t ntrow;
    bool       temNotaRow = leNotaExport(id, &h, nrow, &ntrow);

    uint32_t off = samplesOffset(&h);
    for(uint32_t i = 0; i < h.sampleCount; i++) {
        examSample_t s;
        if(!leAmostraExport(id, off, &s)) break;
        off += (uint32_t)sizeof(s);

        /* Mesmo cuidado da lista acima: avancar o cursor antes do snprintf
         * sobrescreveria o texto apontado por notaRow. */
        char motivo[64];
        whyText(motivo, sizeof(motivo),
                examSampleMeasurable(&s) ? s.invalidWhy
                                         : (uint16_t)(s.invalidWhy | WHY_ILEGIVEL));

        const char * notaRow = "";
        char notaRowCsv[2u * EXAM_NOTE_LEN + 4u];
        if(s.flags & EXAM_FLAG_MARKER)
            temNotaRow = notaAte(id, &h, &nrow, &ntrow, temNotaRow, s.t_s);
        bool consumirRow = (s.flags & EXAM_FLAG_MARKER) && temNotaRow
                        && ntrow.t_s == s.t_s;
        if(consumirRow) {
            csvTexto(notaRowCsv, sizeof(notaRowCsv), ntrow.text);   /* R16-25 */
            notaRow = notaRowCsv;
        }

        fmtBR(f[0], sizeof(f[0]), s.REE,   0);
        fmtBR(f[1], sizeof(f[1]), s.RQ,    2);
        fmtBR(f[2], sizeof(f[2]), s.VO2,   0);
        fmtBR(f[3], sizeof(f[3]), s.VCO2,  0);
        fmtBR(f[4], sizeof(f[4]), s.FiO2,  1);
        fmtBR(f[5], sizeof(f[5]), s.FeO2,  1);
        fmtBR(f[6], sizeof(f[6]), s.FeCO2, 1);
        fmtBR(f[7], sizeof(f[7]), s.VE,    1);

        snprintf(line, sizeof(line),
                 "%u;%s;%s;%s;%s;%s;%s;%s;%u;%s;%u;%s;%s;%s;%s\r\n",
                 (unsigned)s.t_s, f[0], f[1], f[2], f[3], f[4], f[5], f[6],
                 (unsigned)s.VT, f[7], (unsigned)s.FR,
                 (s.flags & EXAM_FLAG_STEADY) ? "sim" : "nao",
                 (s.flags & EXAM_FLAG_MARKER) ? "sim" : "",
                 notaRow, motivo);
        emit(line);

        if(consumirRow) {
            nrow++;
            temNotaRow = leNotaExport(id, &h, nrow, &ntrow);
        }
    }

    /* Fecha SEMPRE, inclusive depois de uma falha: o arquivo aberto prenderia o
     * pendrive. O resultado e o das duas coisas. */
    const bool fechou = be->exportClose();
    return exportOk && fechou;
}
