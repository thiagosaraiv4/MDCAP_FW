/*
 * examStore_sim.cpp
 *
 * Backend de armazenamento do simulador: cada exame e um arquivo em
 * %LOCALAPPDATA%/mdcap-exames (ou MDCAP_EXAMS, se definida).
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

static QString examDir()
{
    QString d = QString::fromLocal8Bit(qgetenv("MDCAP_EXAMS"));
    if(d.isEmpty())
        d = QStandardPaths::writableLocation(QStandardPaths::AppLocalDataLocation)
            + "/mdcap-exames";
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

/** Id sequencial a partir do maior existente: sobrevive a reinicios sem manter
 *  contador em lugar nenhum. */
static uint32_t simCreate(void)
{
    QDir d(examDir());
    uint32_t maxId = 0;
    for(const QString & f : d.entryList(QStringList() << "exame-*.bin", QDir::Files)) {
        uint32_t id = f.mid(6, 6).toUInt();
        if(id > maxId) maxId = id;
    }

    uint32_t id = maxId + 1;
    QFile file(examPath(id));
    if(!file.open(QIODevice::WriteOnly)) return 0;
    file.close();
    return id;
}

static bool simWrite(uint32_t id, uint32_t offset, const void * data, uint32_t len)
{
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

static uint32_t simList(uint32_t * ids, uint32_t max)
{
    QDir d(examDir());
    /* Mais recente primeiro, que e a ordem util na tela de listagem. */
    QStringList files = d.entryList(QStringList() << "exame-*.bin", QDir::Files, QDir::Name);
    uint32_t n = 0;
    for(int i = files.size() - 1; i >= 0 && n < max; i--)
        ids[n++] = files[i].mid(6, 6).toUInt();
    return n;
}

static bool simRemove(uint32_t id)
{
    return QFile::remove(examPath(id));
}

static bool simExportOpen(const char * path)
{
    if(g_export.isOpen()) g_export.close();
    g_export.setFileName(QString::fromUtf8(path));
    QDir().mkpath(QFileInfo(g_export.fileName()).absolutePath());
    return g_export.open(QIODevice::WriteOnly | QIODevice::Truncate);
}

static bool simExportWrite(const char * text, uint32_t len)
{
    if(!g_export.isOpen()) return false;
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
    simList, simRemove, simExportOpen, simExportWrite, simExportClose,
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
