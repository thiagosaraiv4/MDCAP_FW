/**
 * @file settingsStore_sim.cpp
 * @brief Backend de persistencia do simulador: um arquivo unico no disco do PC.
 *
 * Fica ao lado dos exames, em %LOCALAPPDATA%/<app>/hmbl-exames/settings.bin
 * (ou em HM_BL_EXAMS, se definida). No equipamento entra outro backend — flash
 * ou FRAM — e nada acima de settingsBackend_t muda.
 *
 * Grava por QSaveFile: escreve ao lado e troca o arquivo num passo so (ate
 * 24/11/2026 era "temporario, apaga, renomeia", que deixava uma janela sem
 * arquivo nenhum: revisao B-4). Escrever por cima do original e
 * perder a configuracao inteira se faltar energia no meio da escrita, e trocar
 * "volta ao padrao no reboot" por "volta ao padrao as vezes" seria piorar: o
 * segundo nao se reproduz.
 */

#include <settingsStore.h>

#include <QDir>
#include <QFile>
#include <QSaveFile>
#include <QStandardPaths>

static QString settingsPath()
{
    QString d = QString::fromLocal8Bit(qgetenv("HM_BL_EXAMS"));
    if(d.isEmpty())
        d = QStandardPaths::writableLocation(QStandardPaths::AppLocalDataLocation)
            + "/hmbl-exames";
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

static const settingsBackend_t simBackend = { simLoad, simSave };

void settingsStoreInstallSimBackend(void)
{
    settingsStoreInstall(&simBackend);
}
