/*
 * usb_win.cpp -- as unidades USB do Windows onde procurar exames.
 *
 * Arquivo proprio DE PROPOSITO: <windows.h> define macros (min, max, DELETE,
 * ERROR, ...) que colidem com o LVGL e com os cabecalhos da aplicacao. Isolado
 * aqui, nenhum outro fonte do simulador o inclui.
 */

#include <QDebug>
#include <QStringList>

#ifdef Q_OS_WIN

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <winioctl.h>
#include <cstddef>

/**
 * O barramento do disco por tras da letra (STORAGE_BUS_TYPE), ou -1 se nao
 * deu para perguntar.
 *
 * Pergunta ao disco e nao a letra porque "removivel" nao e o mesmo que "USB".
 * Ate 17/09/2026 so entrava DRIVE_REMOVABLE, e ficava de fora todo HD e SSD
 * externo e parte dos pendrives maiores, que se declaram disco FIXO. O pedido
 * era "espetar em qualquer USB e ele acha sozinho".
 *
 * Abre o volume com acesso ZERO: basta para a consulta de propriedade e nao
 * exige administrador.
 */
static int barramento(wchar_t letra)
{
    wchar_t dev[] = L"\\\\.\\?:";
    dev[4] = letra;
    HANDLE h = CreateFileW(dev, 0, FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr,
                           OPEN_EXISTING, 0, nullptr);
    if(h == INVALID_HANDLE_VALUE) return -1;

    STORAGE_PROPERTY_QUERY q{};
    q.PropertyId = StorageDeviceProperty;
    q.QueryType  = PropertyStandardQuery;
    BYTE  buf[1024] = {};
    DWORD n = 0;
    const BOOL ok = DeviceIoControl(h, IOCTL_STORAGE_QUERY_PROPERTY, &q, sizeof(q),
                                    buf, sizeof(buf), &n, nullptr);
    CloseHandle(h);

    if(!ok || n < offsetof(STORAGE_DEVICE_DESCRIPTOR, BusType) + sizeof(STORAGE_BUS_TYPE))
        return -1;
    return (int)((STORAGE_DEVICE_DESCRIPTOR *)buf)->BusType;
}

static const char * nomeTipo(UINT t)
{
    switch(t) {
        case DRIVE_REMOVABLE: return "removivel";
        case DRIVE_FIXED:     return "fixo";
        case DRIVE_REMOTE:    return "rede";
        case DRIVE_CDROM:     return "cd";
        case DRIVE_RAMDISK:   return "ram";
        default:              return "outro";
    }
}

QStringList usbUnidadesExternas()
{
    QStringList out;
    QStringList diag;

    /* Leitor de cartao sem cartao tambem e DRIVE_REMOVABLE, e tocar nele faz o
     * Windows abrir a caixa "Nao ha disco na unidade" -- por cima da tela
     * cheia, num painel sem teclado. Este modo troca a caixa por um erro
     * silencioso, so enquanto a funcao roda. */
    DWORD antes = 0;
    SetThreadErrorMode(SEM_FAILCRITICALERRORS | SEM_NOOPENFILEERRORBOX, &antes);

    /* A unidade do Windows NUNCA: nem se ela mesma estiver num disco USB. */
    wchar_t win[MAX_PATH] = {};
    const wchar_t letraWin = GetWindowsDirectoryW(win, MAX_PATH) ? win[0] : 0;

    const DWORD mapa = GetLogicalDrives();
    for(int i = 2; i < 26; i++) {               /* A: e B: sao de disquete */
        if(!(mapa & (1ul << i))) continue;
        const wchar_t letra = wchar_t(L'A' + i);
        const wchar_t raiz[4] = { letra, L':', L'\\', 0 };
        const UINT tipo = GetDriveTypeW(raiz);

        /* REMOVIVEL entra sempre (pendrive, cartao SD). FIXO entra so se o
         * disco estiver no barramento USB -- HD/SSD externo e pendrive que se
         * declara fixo. Os internos (SATA, NVMe) ficam de fora: varre-los
         * listaria CSV de qualquer lugar do PC. Rede e CD, nunca. */
        const int bus = (tipo == DRIVE_FIXED) ? barramento(letra) : -1;
        bool entra = false;
        if(letra == letraWin)              entra = false;
        else if(tipo == DRIVE_REMOVABLE)   entra = true;
        else if(tipo == DRIVE_FIXED)       entra = (bus == BusTypeUsb);

        /* Com midia? Sem ela a chamada falha, sem caixa (modo acima). */
        if(entra && !GetVolumeInformationW(raiz, nullptr, 0, nullptr, nullptr,
                                           nullptr, nullptr, 0))
            entra = false;

        diag << QStringLiteral("%1 %2%3%4 -> %5")
                    .arg(QString::fromWCharArray(raiz, 3))
                    .arg(QLatin1String(nomeTipo(tipo)))
                    .arg(bus >= 0 ? QStringLiteral(" barramento %1").arg(bus) : QString())
                    .arg(letra == letraWin ? QStringLiteral(" (Windows)") : QString())
                    .arg(entra ? QStringLiteral("procura") : QStringLiteral("fora"));
        if(entra) out << QString::fromWCharArray(raiz, 3);
    }

    SetThreadErrorMode(antes, nullptr);

    /* No log so quando MUDA: roda a cada 2 s, e repetir a mesma lista
     * esconderia a unica linha que interessa -- a do pendrive que entrou ou
     * ficou de fora. */
    static QStringList ultimo;
    if(diag != ultimo) {
        ultimo = diag;
        for(const QString & d : diag) qDebug().noquote() << "usb: unidade" << d;
    }
    return out;
}

#else

QStringList usbUnidadesExternas() { return QStringList(); }

#endif
