/*
 * usb_win.cpp -- as unidades removiveis do Windows.
 *
 * Arquivo proprio DE PROPOSITO: <windows.h> define macros (min, max, DELETE,
 * ERROR, ...) que colidem com o LVGL e com os cabecalhos da aplicacao. Isolado
 * aqui, nenhum outro fonte do simulador o inclui.
 */

#include <QStringList>

#ifdef Q_OS_WIN

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>

QStringList usbUnidadesRemoviveis()
{
    QStringList out;

    /* Leitor de cartao sem cartao tambem e DRIVE_REMOVABLE, e tocar nele faz o
     * Windows abrir a caixa "Nao ha disco na unidade" -- por cima da tela
     * cheia, num painel sem teclado. Este modo troca a caixa por um erro
     * silencioso, so enquanto a funcao roda. */
    DWORD antes = 0;
    SetThreadErrorMode(SEM_FAILCRITICALERRORS | SEM_NOOPENFILEERRORBOX, &antes);

    const DWORD mapa = GetLogicalDrives();
    for(int i = 2; i < 26; i++) {               /* A: e B: sao de disquete */
        if(!(mapa & (1ul << i))) continue;
        const wchar_t raiz[4] = { wchar_t(L'A' + i), L':', L'\\', 0 };

        /* So removivel. Um pendrive se declara assim; HD e SSD externos por
         * USB costumam se declarar FIXOS, e ficam de fora -- para eles existe
         * HM_BL_USB (ver exames_usb.h). Varrer toda unidade fixa listaria CSV
         * de qualquer lugar do PC. */
        if(GetDriveTypeW(raiz) != DRIVE_REMOVABLE) continue;

        /* Com midia? Sem ela a chamada falha, sem caixa (modo acima). */
        if(!GetVolumeInformationW(raiz, nullptr, 0, nullptr, nullptr,
                                  nullptr, nullptr, 0))
            continue;

        out << QString::fromWCharArray(raiz, 3);
    }

    SetThreadErrorMode(antes, nullptr);
    return out;
}

#else

QStringList usbUnidadesRemoviveis() { return QStringList(); }

#endif
