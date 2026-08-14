/**
 * @file alarmStore_sim.cpp
 * @brief Backend de persistencia dos limites de alarme no simulador.
 *
 * Terceiro arquivo ao lado dos exames: alarms.bin, junto de settings.bin e
 * calibration.bin. Separados pela mesma razao que os stores sao separados —
 * a regra de recusa e "recusa tudo em vez de aplicar metade", e num arquivo
 * unico um brilho invalido deixaria o aparelho sem os limites configurados.
 *
 * Grava por temporario e renomeia, como os outros dois.
 */

#include <alarmStore.h>

#include <QDir>
#include <QFile>
#include <QStandardPaths>

static QString alarmPath()
{
    QString d = QString::fromLocal8Bit(qgetenv("MDCAP_EXAMS"));
    if(d.isEmpty())
        d = QStandardPaths::writableLocation(QStandardPaths::AppLocalDataLocation)
            + "/mdcap-exames";
    QDir().mkpath(d);
    return d + "/alarms.bin";
}

static bool simLoad(void * buf, uint32_t size)
{
    QFile f(alarmPath());
    if(!f.open(QIODevice::ReadOnly)) return false;
    if(f.size() != (qint64)size) return false;
    return f.read(reinterpret_cast<char *>(buf), size) == (qint64)size;
}

static bool simSave(const void * buf, uint32_t size)
{
    const QString path = alarmPath();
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

static const alarmBackend_t simBackend = { simLoad, simSave };

void alarmStoreInstallSimBackend(void)
{
    alarmStoreInstall(&simBackend);
}
