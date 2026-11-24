/**
 * @file alarmStore_sim.cpp
 * @brief Backend de persistencia dos limites de alarme no simulador.
 *
 * Terceiro arquivo ao lado dos exames: alarms.bin, junto de settings.bin e
 * calibration.bin. Separados pela mesma razao que os stores sao separados —
 * a regra de recusa e "recusa tudo em vez de aplicar metade", e num arquivo
 * unico um brilho invalido deixaria o aparelho sem os limites configurados.
 *
 * Grava por QSaveFile, como os outros dois: a troca do arquivo e um passo so
 * (revisao de 24/11/2026, B-4).
 */

#include <alarmStore.h>

#include <QDir>
#include <QFile>
#include <QSaveFile>
#include <QStandardPaths>

static QString alarmPath()
{
    QString d = QString::fromLocal8Bit(qgetenv("HM_BL_EXAMS"));
    if(d.isEmpty())
        d = QStandardPaths::writableLocation(QStandardPaths::AppLocalDataLocation)
            + "/hmbl-exames";
    QDir().mkpath(d);
    return d + "/alarms.bin";
}

/* Para a bateria: o caminho do bloco, e a troca que falha depois de o bloco
 * novo estar escrito ao lado -- a queda no pior instante do jeito antigo. */
static bool g_falhaTroca = false;
void alarmStoreSimFailSwap(bool on) { g_falhaTroca = on; }
QString alarmStoreSimPath(void) { return alarmPath(); }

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
    if(g_falhaTroca) {
        f.cancelWriting();
        return false;
    }
    return f.commit();
}

static const alarmBackend_t simBackend = { simLoad, simSave };

void alarmStoreInstallSimBackend(void)
{
    alarmStoreInstall(&simBackend);
}
