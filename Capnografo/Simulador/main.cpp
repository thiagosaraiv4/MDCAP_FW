#include "mainwindow.h"

#include <QApplication>

int main(int argc, char *argv[])
{
    QApplication a(argc, argv);

    /* Nome da aplicacao FIXO, e nao herdado do nome do arquivo .exe.
     *
     * QStandardPaths::AppLocalDataLocation — que decide onde ficam os exames,
     * o CSV exportado e os blocos de configuracao — usa o applicationName, e
     * sem esta linha o Qt o deriva do nome do executavel. O binario de
     * desenvolvimento chama-se QtLvgl.exe e o pacote entregue chama-se
     * MetabolixM1.exe, entao os dois gravavam em pastas DIFERENTES.
     *
     * Isso ja custou caro duas vezes: os exames gravados pelo pacote de
     * 10/08/2026 ficaram inacessiveis pela interface do binario de
     * desenvolvimento, e o LEIA-ME entregue apontava o caminho errado para o
     * CSV — quem recebeu o zip procurou o arquivo numa pasta que o programa
     * dele nunca criou. */
    QCoreApplication::setApplicationName("MetabolixM1");
    MainWindow w;
    w.show();
    return a.exec();
}
