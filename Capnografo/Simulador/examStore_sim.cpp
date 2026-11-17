/*
 * examStore_sim.cpp
 *
 * Backend de armazenamento do simulador: cada exame e um arquivo em
 * %LOCALAPPDATA%/hmbl-exames (ou HM_BL_EXAMS, se definida).
 *
 * Existe para que FW04 (armazenamento) e FW05 (exportacao CSV) possam ser
 * desenvolvidos e validados por inteiro antes de existir placa — formato do
 * registro, colunas do CSV, telas de listagem e exportacao. No equipamento,
 * entra outro backend sobre FatFS e nada acima de examBackend_t muda.
 */

#include <examStore.h>

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QStandardPaths>
#include <QStringList>
#include <QDebug>

static QString examDir()
{
    QString d = QString::fromLocal8Bit(qgetenv("HM_BL_EXAMS"));
    if(d.isEmpty())
        d = QStandardPaths::writableLocation(QStandardPaths::AppLocalDataLocation)
            + "/hmbl-exames";
    QDir().mkpath(d);
    return d;
}

static QString examPath(uint32_t id)
{
    return examDir() + QString("/exame-%1.bin").arg(id, 6, 10, QChar('0'));
}

static QFile g_export;

static bool simInit(void)
{
    examDir();
    return true;
}

/* Injecao de falha de escrita, so para teste.
 *
 * Sem isto os caminhos de erro do armazenamento nao tem como ser exercitados:
 * eram tres retornos de falha que ninguem lia, e "ninguem le" so se prova
 * fazendo a falha acontecer. Encher o disco de verdade nao serve como teste
 * automatico. */
static bool g_failWrites = false;

void examStoreSimFailWrites(bool on) { g_failWrites = on; }

/* Mais tres ganchos de teste (R16-20 e R16-29, 17/10/2026): falhar a ESCRITA
 * sem falhar a criacao do arquivo, que e como o cabecalho de um exame novo
 * falha depois de o arquivo existir; contar as tentativas de escrita, para ver
 * se o fechamento no teto e tentado a cada volta do laco; e contar os arquivos
 * de exame, para ver se sobra arquivo vazio. */
static bool g_failOnlyWrites  = false;
static int  g_tentativasEscrita = 0;

void examStoreSimFailWritesKeepCreate(bool on) { g_failOnlyWrites = on; }
int  examStoreSimWriteAttempts(void)          { return g_tentativasEscrita; }

/* Falha NO MEIO da exportacao, so para teste (R16-08, 16/10/2026).
 *
 * A escrita de numero `n` da exportacao em diante falha, contando a partir da
 * abertura do arquivo, como num pendrive que enche no meio; -1 desliga. E a
 * leitura do arquivo do exame `id` a partir de `offset` bytes falha, como um
 * setor ruim; id 0 desliga. Sem as duas o "Exportado" sobre um CSV cortado nao
 * tinha como ser visto. */
static int      g_exportFalhaEm  = -1;
static int      g_exportEscritas = 0;
static uint32_t g_leituraFalhaId = 0;
static uint32_t g_leituraFalhaDe = 0;
static uint32_t g_leituraFalhaAte = 0xFFFFFFFFu;

void examStoreSimFailExportAt(int n) { g_exportFalhaEm = n; g_exportEscritas = 0; }
void examStoreSimFailReadsFrom(uint32_t id, uint32_t offset)
{
    g_leituraFalhaId  = id;
    g_leituraFalhaDe  = offset;
    g_leituraFalhaAte = 0xFFFFFFFFu;
}

/* O setor ruim num trecho so (AUD-CORE-APP-031): as notas moram antes das
 * amostras, e "daqui em diante" derrubaria as amostras junto. */
void examStoreSimFailReadsBetween(uint32_t id, uint32_t de, uint32_t ate)
{
    g_leituraFalhaId  = id;
    g_leituraFalhaDe  = de;
    g_leituraFalhaAte = ate;
}

/* Caminho do arquivo de um exame, para o TESTE.
 *
 * Existe por causa da compatibilidade de formato: para provar que um exame
 * gravado na versao 1 continua legivel, o teste precisa FORJAR um, e forjar
 * exige escrever bytes crus num arquivo. Repetir a convencao de nome do lado
 * do teste seria pior — no dia em que ela mudasse, o teste passaria olhando
 * para um arquivo que ninguem mais grava. */
QString examStoreSimPath(uint32_t id) { return examPath(id); }

int examStoreSimFileCount(void)
{
    return QDir(examDir()).entryList(QStringList() << "exame-*.bin", QDir::Files).size();
}

/** Id sequencial a partir do maior existente: sobrevive a reinicios sem manter
 *  contador em lugar nenhum.
 *
 *  E a partir do maior JA CRIADO nesta execucao (achado D6, 17/11/2026): so o
 *  maior existente devolvia ao exame seguinte o id do mais novo, quando ele
 *  era apagado ou descartado. Entre reinicios do simulador a repeticao ainda e
 *  possivel; o contrato em examStore.h pede o contador gravado ao backend do
 *  produto. */
static uint32_t s_maiorIdCriado = 0;

static uint32_t simCreate(void)
{
    if(g_failWrites) return 0;

    QDir d(examDir());
    uint32_t maxId = s_maiorIdCriado;
    for(const QString & f : d.entryList(QStringList() << "exame-*.bin", QDir::Files)) {
        uint32_t id = f.mid(6, 6).toUInt();
        if(id > maxId) maxId = id;
    }

    uint32_t id = maxId + 1;
    s_maiorIdCriado = id;
    QFile file(examPath(id));
    if(!file.open(QIODevice::WriteOnly)) return 0;
    file.close();
    return id;
}

static bool simWrite(uint32_t id, uint32_t offset, const void * data, uint32_t len)
{
    g_tentativasEscrita++;
    if(g_failWrites || g_failOnlyWrites) return false;

    QFile file(examPath(id));
    /* ReadWrite e nao Append: o cabecalho e reescrito no fim do exame, quando a
     * contagem de amostras passa a ser conhecida. */
    if(!file.open(QIODevice::ReadWrite)) return false;
    if(!file.seek(offset)) return false;
    bool ok = (file.write((const char *)data, len) == (qint64)len);
    file.close();
    return ok;
}

static bool simRead(uint32_t id, uint32_t offset, void * data, uint32_t len)
{
    if(g_leituraFalhaId != 0u && id == g_leituraFalhaId &&
       offset >= g_leituraFalhaDe && offset < g_leituraFalhaAte)
        return false;

    QFile file(examPath(id));
    if(!file.open(QIODevice::ReadOnly)) return false;
    if(!file.seek(offset)) { file.close(); return false; }
    bool ok = (file.read((char *)data, len) == (qint64)len);
    file.close();
    return ok;
}

static uint32_t simSize(uint32_t id)
{
    return (uint32_t)QFileInfo(examPath(id)).size();
}

static uint32_t simList(uint32_t * ids, uint32_t max, uint32_t skip)
{
    QDir d(examDir());
    /* Mais recente primeiro, que e a ordem util na tela de listagem. */
    QStringList files = d.entryList(QStringList() << "exame-*.bin", QDir::Files, QDir::Name);
    uint32_t n = 0;
    int i = files.size() - 1 - (int)skip;
    for(; i >= 0 && n < max; i--)
        ids[n++] = files[i].mid(6, 6).toUInt();
    return n;
}

static uint32_t simCount(void)
{
    QDir d(examDir());
    return (uint32_t)d.entryList(QStringList() << "exame-*.bin", QDir::Files).size();
}

static bool g_failRemove = false;

void examStoreSimFailRemove(bool on) { g_failRemove = on; }

static bool simRemove(uint32_t id)
{
    if(g_failRemove) return false;
    return QFile::remove(examPath(id));
}

/**
 * Traduz o caminho do equipamento para um caminho do PC.
 *
 * A aplicacao exporta para "/exame-000001.csv" — no aparelho isso e a raiz do
 * pendrive. No Windows resolve para "C:\exame-000001.csv", e escrever na raiz
 * do disco exige privilegio de administrador, entao a exportacao falhava
 * sempre com "verifique o pendrive".
 *
 * A traducao fica aqui e nao na aplicacao: o backend e justamente a peca que
 * sabe onde os arquivos moram, e o codigo de produto deve continuar falando em
 * caminhos do dispositivo.
 */
static QString exportDir()
{
    QString d = QString::fromLocal8Bit(qgetenv("HM_BL_EXPORT"));
    if(d.isEmpty()) d = examDir() + "/export";
    QDir().mkpath(d);
    return d;
}

static bool simExportOpen(const char * path)
{
    if(g_export.isOpen()) g_export.close();

    QString p = QString::fromUtf8(path);
    if(p.startsWith('/') || p.startsWith('\\'))
        p = exportDir() + "/" + QFileInfo(p).fileName();

    g_export.setFileName(p);
    QDir().mkpath(QFileInfo(g_export.fileName()).absolutePath());

    bool ok = g_export.open(QIODevice::WriteOnly | QIODevice::Truncate);
    qDebug() << "export" << p << (ok ? "ok" : "FALHOU");
    g_exportEscritas = 0;
    return ok;
}

static bool simExportWrite(const char * text, uint32_t len)
{
    if(!g_export.isOpen()) return false;
    if(g_exportFalhaEm >= 0 && g_exportEscritas++ >= g_exportFalhaEm) return false;
    return g_export.write(text, len) == (qint64)len;
}

static bool simExportClose(void)
{
    if(!g_export.isOpen()) return false;
    g_export.close();
    return true;
}

static const examBackend_t simBackend = {
    simInit, simCreate, simWrite, simRead, simSize,
    simList, simCount, simRemove, simExportOpen, simExportWrite, simExportClose,
};

void examStoreInstallSimBackend(void)
{
    examStoreSetBackend(&simBackend);
    examStoreInit();
}

QString examStoreSimDir(void)
{
    return examDir();
}
