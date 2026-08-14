/**
 * @file calStore_sim.cpp
 * @brief Backend de persistencia da calibracao no simulador: um arquivo.
 *
 * Fica ao lado dos exames e dos ajustes, em
 * %LOCALAPPDATA%/<app>/mdcap-exames/calibration.bin (ou em MDCAP_EXAMS).
 *
 * ARQUIVO SEPARADO do settings.bin de proposito, e nao por comodidade: os dois
 * blocos tem dono, cadencia e consequencia diferentes. Juntos, um bloco de
 * conforto corrompido derrubaria a calibracao junto — e a regra de recusa, que
 * e toda ela "recusa tudo em vez de aplicar metade", transformaria brilho
 * invalido em aparelho descalibrado. No MCU a separacao importa ainda mais: a
 * calibracao precisa de meio que sobreviva ao que o conforto nao precisa.
 *
 * Grava por temporario e renomeia, como o settings_sim: perder a calibracao
 * inteira por falta de energia no meio de uma escrita seria trocar um problema
 * reproduzivel por um que so acontece as vezes.
 */

#include <calStore.h>

#include <QDir>
#include <QFile>
#include <QStandardPaths>

static QString calPath()
{
    QString d = QString::fromLocal8Bit(qgetenv("MDCAP_EXAMS"));
    if(d.isEmpty())
        d = QStandardPaths::writableLocation(QStandardPaths::AppLocalDataLocation)
            + "/mdcap-exames";
    QDir().mkpath(d);
    return d + "/calibration.bin";
}

static bool simLoad(void * buf, uint32_t size)
{
    QFile f(calPath());
    if(!f.open(QIODevice::ReadOnly)) return false;

    /* Tamanho diferente e bloco de outra versao do formato. Recusar aqui
     * devolve "nao ha nada" ao calStore, e nao "havia e esta corrompido" —
     * mas o calStore ja trata os dois, e entregar meio bloco seria pior. */
    if(f.size() != (qint64)size) return false;

    return f.read(reinterpret_cast<char *>(buf), size) == (qint64)size;
}

static bool simSave(const void * buf, uint32_t size)
{
    const QString path = calPath();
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

static const calBackend_t simBackend = { simLoad, simSave };

void calStoreInstallSimBackend(void)
{
    calStoreInstall(&simBackend);
}
