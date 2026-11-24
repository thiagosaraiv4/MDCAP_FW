/**
 * @file calStore_sim.cpp
 * @brief Backend de persistencia da calibracao no simulador: um arquivo.
 *
 * Fica ao lado dos exames e dos ajustes, em
 * %LOCALAPPDATA%/<app>/hmbl-exames/calibration.bin (ou em HM_BL_EXAMS).
 *
 * ARQUIVO SEPARADO do settings.bin de proposito, e nao por comodidade: os dois
 * blocos tem dono, cadencia e consequencia diferentes. Juntos, um bloco de
 * conforto corrompido derrubaria a calibracao junto — e a regra de recusa, que
 * e toda ela "recusa tudo em vez de aplicar metade", transformaria brilho
 * invalido em aparelho descalibrado. No MCU a separacao importa ainda mais: a
 * calibracao precisa de meio que sobreviva ao que o conforto nao precisa.
 *
 * Grava por QSaveFile, como o settings_sim (troca num passo so desde
 * 24/11/2026, revisao B-4): perder a calibracao
 * inteira por falta de energia no meio de uma escrita seria trocar um problema
 * reproduzivel por um que so acontece as vezes.
 */

#include <calStore.h>

#include <QDir>
#include <QFile>
#include <QSaveFile>
#include <QStandardPaths>

static QString calPath()
{
    QString d = QString::fromLocal8Bit(qgetenv("HM_BL_EXAMS"));
    if(d.isEmpty())
        d = QStandardPaths::writableLocation(QStandardPaths::AppLocalDataLocation)
            + "/hmbl-exames";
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

    /* TROCA NUM PASSO SO (revisao de 24/11/2026, B-4). Ate esta data: escrevia
     * um .tmp, APAGAVA o bloco e so entao renomeava. Uma queda entre os dois
     * passos, ou o renomear que falha, deixava bloco nenhum, e o arranque
     * seguinte lia "nunca gravado" em vez de "perdido". O QSaveFile escreve
     * ao lado e, no commit(), substitui o arquivo de uma vez (MoveFileEx no
     * Windows): ou fica o bloco velho inteiro, ou o novo. */
    QSaveFile f(path);
    if(!f.open(QIODevice::WriteOnly)) return false;
    if(f.write(reinterpret_cast<const char *>(buf), size) != (qint64)size) {
        f.cancelWriting();
        return false;
    }
    return f.commit();
}

static const calBackend_t simBackend = { simLoad, simSave };

void calStoreInstallSimBackend(void)
{
    calStoreInstall(&simBackend);
}
