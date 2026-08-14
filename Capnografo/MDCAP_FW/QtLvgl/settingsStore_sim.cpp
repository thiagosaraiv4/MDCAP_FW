/**
 * @file settingsStore_sim.cpp
 * @brief Backend de persistencia do simulador: um arquivo unico no disco do PC.
 *
 * Fica ao lado dos exames, em %LOCALAPPDATA%/<app>/mdcap-exames/settings.bin
 * (ou em MDCAP_EXAMS, se definida). No equipamento entra outro backend — flash
 * ou FRAM — e nada acima de settingsBackend_t muda.
 *
 * Grava por arquivo temporario e renomeia. Escrever por cima do original e
 * perder a configuracao inteira se faltar energia no meio da escrita, e trocar
 * "volta ao padrao no reboot" por "volta ao padrao as vezes" seria piorar: o
 * segundo nao se reproduz.
 */

#include <settingsStore.h>

#include <QDir>
#include <QFile>
#include <QStandardPaths>

static QString settingsPath()
{
    QString d = QString::fromLocal8Bit(qgetenv("MDCAP_EXAMS"));
    if(d.isEmpty())
        d = QStandardPaths::writableLocation(QStandardPaths::AppLocalDataLocation)
            + "/mdcap-exames";
    QDir().mkpath(d);
    return d + "/settings.bin";
}

static bool simLoad(void * buf, uint32_t size)
{
    QFile f(settingsPath());
    if(!f.open(QIODevice::ReadOnly)) return false;

    /* Tamanho diferente e bloco de outra versao do formato: recusa aqui em vez
     * de entregar meio bloco para o settingsStore validar. */
    if(f.size() != (qint64)size) return false;

    return f.read(reinterpret_cast<char *>(buf), size) == (qint64)size;
}

static bool simSave(const void * buf, uint32_t size)
{
    const QString path = settingsPath();
    const QString tmp  = path + ".tmp";

    {
        QFile f(tmp);
        if(!f.open(QIODevice::WriteOnly | QIODevice::Truncate)) return false;
        if(f.write(reinterpret_cast<const char *>(buf), size) != (qint64)size) return false;
        f.flush();
    }

    QFile::remove(path);            /* QFile::rename nao sobrescreve no Windows */
    return QFile::rename(tmp, path);
}

static const settingsBackend_t simBackend = { simLoad, simSave };

void settingsStoreInstallSimBackend(void)
{
    settingsStoreInstall(&simBackend);
}
