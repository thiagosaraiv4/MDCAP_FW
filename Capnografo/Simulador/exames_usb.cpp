/*
 * exames_usb.cpp -- ler exames em CSV de um pendrive e escolher qual o
 * simulador reproduz. Ver exames_usb.h para o formato e para o porque de isto
 * ser so do simulador.
 */

#include "exames_usb.h"

#include <QDebug>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QtGlobal>
#include <algorithm>
#include <cmath>

#include <app.h>
#include <examFlow.h>
#include <gui/calorimeter.h>
#include <gui/mdiTheme.h>

extern QStringList usbUnidadesExternas();     /* usb_win.cpp */

/* ===========================================================================
 * Leitura
 * ======================================================================== */

namespace {

/* Ar ambiente, os mesmos valores da planilha de origem do exame embutido. */
constexpr float FIO2_AMBIENTE  = 20.93f;
constexpr float FICO2_AMBIENTE = 0.04f;

ExameCsv falha(ExameCsv e, const QString & motivo)
{
    e.ok = false;
    e.erro = motivo;
    e.linhas.clear();
    return e;
}

/** Campo -> numero. `virgula`: o separador de campo e ";", entao "," so pode
 *  ser decimal. Aspas em volta (Excel as poe as vezes) sao aceitas. */
bool numero(QString s, bool virgula, float * out)
{
    s = s.trimmed();
    if(s.size() >= 2 && s.startsWith(QLatin1Char('"')) && s.endsWith(QLatin1Char('"')))
        s = s.mid(1, s.size() - 2).trimmed();
    if(virgula) s.replace(QLatin1Char(','), QLatin1Char('.'));
    bool ok = false;
    /* QString::toDouble nao depende de locale: sempre ponto decimal. */
    const double v = s.toDouble(&ok);
    if(!ok || !std::isfinite(v)) return false;
    *out = (float)v;
    return true;
}

QStringList campos(const QString & linha, QChar sep)
{
    QStringList c = linha.split(sep);
    for(QString & x : c) x = x.trimmed();
    return c;
}

/** Passo em ms, arredondado ao quadro de 500 ms e dentro de 0,5 s .. 1 h. */
uint32_t passoValido(double segundos)
{
    double ms = std::round(segundos * 2.0) * 500.0;
    if(ms < 500.0)     ms = 500.0;
    if(ms > 3600000.0) ms = 3600000.0;
    return (uint32_t)ms;
}

/** FeO2 e FeCO2 por Haldane, com as MESMAS formulas da planilha de origem
 *  (balanco de N2; VE e VO2/VCO2 na mesma base de volume). */
void haldane(ExameLinha * r, float fico2)
{
    const float vi = r->VE + (r->VO2 - r->VCO2) / 1000.0f;
    r->FeO2  = (vi * r->FiO2 / 100.0f - r->VO2 / 1000.0f) / r->VE * 100.0f;
    r->FeCO2 = (r->VCO2 / 1000.0f + vi * fico2 / 100.0f) / r->VE * 100.0f;
}

struct Col { const char * nome; int idx; };

} // namespace

ExameCsv exameCsvLer(const QByteArray & bytes, const QString & nome)
{
    ExameCsv e;
    e.nome = nome;

    QString texto = QString::fromUtf8(bytes);
    if(texto.startsWith(QChar(0xFEFF))) texto.remove(0, 1);   /* BOM do Excel */

    /* Numero de linha do ARQUIVO guardado junto: e ele que vai na mensagem,
     * e e ele que a pessoa procura no editor. */
    const QStringList brutas = texto.split(QLatin1Char('\n'));
    if(brutas.size() > EXAME_CSV_LINHAS_MAX + 200)
        return falha(e, QStringLiteral("tem mais de %1 linhas").arg(EXAME_CSV_LINHAS_MAX));

    /* ---- qual formato: a tabela do aparelho, ou o cabecalho do loop ---- */
    int cab = -1;
    for(int i = 0; i < brutas.size(); i++) {
        const QString t = brutas[i].trimmed();
        if(t.startsWith(QLatin1String("Tempo (s);"))) { cab = i; e.formato = QStringLiteral("exportacao"); break; }
    }
    if(cab < 0) {
        for(int i = 0; i < brutas.size(); i++) {
            const QString t = brutas[i].trimmed();
            if(t.isEmpty()) continue;
            if(t.contains(QLatin1String("VO2_mLmin"))) { cab = i; e.formato = QStringLiteral("loop"); }
            break;
        }
    }
    if(cab < 0)
        return falha(e, QStringLiteral("formato n\u00E3o reconhecido: falta o cabe\u00E7alho "
                                       "com VO2_mLmin, ou a tabela \"Tempo (s)\" do aparelho"));

    const bool exportacao = (e.formato == QLatin1String("exportacao"));
    const QString cabecalho = brutas[cab].trimmed();
    const QChar sep = cabecalho.contains(QLatin1Char(';')) ? QLatin1Char(';') : QLatin1Char(',');
    const bool virgula = (sep == QLatin1Char(';'));
    const QStringList nomes = campos(cabecalho, sep);

    /* ---- colunas pelo NOME ---- */
    Col req[4], opt[5];
    if(exportacao) {
        req[0] = {"FR (irpm)", -1};    req[1] = {"VE (L/min)", -1};
        req[2] = {"VO2 (mL/min)", -1}; req[3] = {"VCO2 (mL/min)", -1};
        opt[0] = {"FiO2 (%)", -1};     opt[1] = {"", -1};
        opt[2] = {"FeO2 (%)", -1};     opt[3] = {"FeCO2 (%)", -1};
        opt[4] = {"Tempo (s)", -1};
    }
    else {
        req[0] = {"FR_rpm", -1};       req[1] = {"VE_Lmin", -1};
        req[2] = {"VO2_mLmin", -1};    req[3] = {"VCO2_mLmin", -1};
        opt[0] = {"FiO2_pct", -1};     opt[1] = {"FiCO2_pct", -1};
        opt[2] = {"FeO2_pct", -1};     opt[3] = {"FeCO2_pct", -1};
        opt[4] = {"t_s", -1};
    }
    for(Col & c : req) {
        c.idx = (int)nomes.indexOf(QLatin1String(c.nome));
        if(c.idx < 0)
            return falha(e, QStringLiteral("linha %1: falta a coluna %2")
                                .arg(cab + 1).arg(QLatin1String(c.nome)));
    }
    for(Col & c : opt)
        c.idx = (c.nome[0] != '\0') ? (int)nomes.indexOf(QLatin1String(c.nome)) : -1;

    /* Frações expiradas: as duas ou nenhuma. Com uma so, qual calcular e qual
     * confiar ficaria ambiguo -- e melhor recusar e dizer. */
    const bool temFe = (opt[2].idx >= 0 && opt[3].idx >= 0);
    if((opt[2].idx >= 0) != (opt[3].idx >= 0))
        return falha(e, QStringLiteral("linha %1: tem s\u00F3 uma das colunas FeO2/FeCO2; "
                                       "ponha as duas, ou nenhuma").arg(cab + 1));
    e.calculouFe = !temFe;

    int maxIdx = 0;
    for(const Col & c : req) maxIdx = std::max(maxIdx, c.idx);
    for(const Col & c : opt) maxIdx = std::max(maxIdx, c.idx);

    /* ---- passo: "Intervalo (s)" no bloco do aparelho ---- */
    double passoCab = -1.0;
    if(exportacao) {
        for(int i = 0; i < cab; i++) {
            const QStringList c = campos(brutas[i], QLatin1Char(';'));
            if(c.size() >= 2 && c[0] == QLatin1String("Intervalo (s)")) {
                float v = 0.0f;
                if(numero(c[1], true, &v) && v > 0.0f) passoCab = v;
            }
        }
    }

    /* ---- amostras ---- */
    QVector<double> tempos;
    for(int i = cab + 1; i < brutas.size(); i++) {
        const QString t = brutas[i].trimmed();
        if(t.isEmpty()) {
            if(exportacao) break;       /* a tabela do aparelho e a ultima coisa */
            continue;
        }
        const int n = i + 1;
        const QStringList c = campos(t, sep);
        if(c.size() <= maxIdx)
            return falha(e, QStringLiteral("linha %1: %2 campos, faltam colunas")
                                .arg(n).arg(c.size()));

        float v[4];
        for(int k = 0; k < 4; k++) {
            if(!numero(c[req[k].idx], virgula, &v[k]) || v[k] < 0.0f)
                return falha(e, QStringLiteral("linha %1: %2 inv\u00E1lido (\"%3\")")
                                    .arg(n).arg(QLatin1String(req[k].nome)).arg(c[req[k].idx]));
        }
        ExameLinha r{};
        r.FR = v[0]; r.VE = v[1]; r.VO2 = v[2]; r.VCO2 = v[3];

        r.FiO2 = FIO2_AMBIENTE;
        if(opt[0].idx >= 0 && !numero(c[opt[0].idx], virgula, &r.FiO2))
            return falha(e, QStringLiteral("linha %1: FiO2 inv\u00E1lido").arg(n));
        if(r.FiO2 <= 0.0f || r.FiO2 > 100.0f)
            return falha(e, QStringLiteral("linha %1: FiO2 fora de 0-100%").arg(n));

        float fico2 = FICO2_AMBIENTE;
        if(opt[1].idx >= 0 && !numero(c[opt[1].idx], virgula, &fico2))
            return falha(e, QStringLiteral("linha %1: FiCO2 inv\u00E1lido").arg(n));

        if(temFe) {
            if(!numero(c[opt[2].idx], virgula, &r.FeO2) || r.FeO2 < 0.0f ||
               !numero(c[opt[3].idx], virgula, &r.FeCO2) || r.FeCO2 < 0.0f)
                return falha(e, QStringLiteral("linha %1: FeO2 ou FeCO2 inv\u00E1lido").arg(n));
        }
        else {
            if(r.VE <= 0.0f)
                return falha(e, QStringLiteral("linha %1: VE zero, e sem FeO2/FeCO2 "
                                               "n\u00E3o d\u00E1 para calcular as fra\u00E7\u00F5es").arg(n));
            haldane(&r, fico2);
        }

        if(opt[4].idx >= 0) {
            float ts = 0.0f;
            if(numero(c[opt[4].idx], virgula, &ts)) tempos.append(ts);
        }

        e.linhas.append(r);
        if(e.linhas.size() > EXAME_CSV_LINHAS_MAX)
            return falha(e, QStringLiteral("tem mais de %1 amostras").arg(EXAME_CSV_LINHAS_MAX));
    }

    if(e.linhas.size() < 2)
        return falha(e, QStringLiteral("menos de duas amostras"));

    /* ---- passo da reproducao ---- */
    if(passoCab > 0.0) {
        e.passoMs = passoValido(passoCab);
    }
    else if(tempos.size() >= 2) {
        /* MEDIANA dos passos, e nao media: o exame embutido tem um passo de
         * 11 s entre 105 de 10 s, e uma pausa longa no meio de um exame nao
         * pode esticar todas as amostras. */
        QVector<double> d;
        for(int i = 1; i < tempos.size(); i++)
            if(tempos[i] > tempos[i - 1]) d.append(tempos[i] - tempos[i - 1]);
        if(!d.isEmpty()) {
            std::sort(d.begin(), d.end());
            e.passoMs = passoValido(d[d.size() / 2]);
        }
    }

    e.ok = true;
    return e;
}

ExameCsv exameCsvAbrir(const QString & caminho)
{
    const QFileInfo fi(caminho);
    ExameCsv e;
    e.nome = fi.fileName();
    e.origem = fi.absoluteFilePath();

    if(fi.size() > EXAME_CSV_BYTES_MAX)
        return falha(e, QStringLiteral("arquivo grande demais (mais de %1 MB)")
                            .arg(EXAME_CSV_BYTES_MAX / (1024 * 1024)));

    QFile f(caminho);
    if(!f.open(QIODevice::ReadOnly))
        return falha(e, QStringLiteral("n\u00E3o foi poss\u00EDvel abrir"));

    ExameCsv lido = exameCsvLer(f.read(EXAME_CSV_BYTES_MAX + 1), e.nome);
    lido.origem = e.origem;
    return lido;
}

/* ===========================================================================
 * Onde procurar
 * ======================================================================== */

QStringList exameUsbRaizes()
{
    QStringList r = usbUnidadesExternas();
    const QString extra = QString::fromLocal8Bit(qgetenv("HM_BL_USB"));
    for(const QString & p : extra.split(QLatin1Char(';'), Qt::SkipEmptyParts)) {
        const QString d = QDir::cleanPath(p.trimmed());
        if(QFileInfo(d).isDir() && !r.contains(d)) r << d;
    }
    return r;
}

QStringList exameUsbListar(const QString & raiz)
{
    QStringList out;
    QDir base(raiz);
    QStringList pastas{ base.absolutePath() };

    /* A pasta METABOLIX em qualquer caixa: o Windows nao diferencia, mas o
     * QDir compara texto. */
    for(const QFileInfo & fi : base.entryInfoList(QDir::Dirs | QDir::NoDotAndDotDot))
        if(fi.fileName().compare(QLatin1String("METABOLIX"), Qt::CaseInsensitive) == 0)
            pastas << fi.absoluteFilePath();

    for(const QString & p : pastas) {
        const QFileInfoList l = QDir(p).entryInfoList(QDir::Files, QDir::Name | QDir::IgnoreCase);
        for(const QFileInfo & fi : l) {
            if(fi.suffix().compare(QLatin1String("csv"), Qt::CaseInsensitive) != 0) continue;
            out << fi.absoluteFilePath();
            if(out.size() >= EXAME_USB_ARQS_MAX) return out;
        }
    }
    return out;
}

/* ===========================================================================
 * O seletor
 * ======================================================================== */

namespace {

lv_obj_t *            s_fundo = nullptr;
lv_obj_t *            s_msg   = nullptr;
QVector<lv_obj_t *>   s_linhas;
QVector<ExameCsv>     s_cand;        /* s_linhas[i+1] <-> s_cand[i]; a 0 e o embutido */

lv_obj_t *            s_aviso = nullptr;
lv_timer_t *          s_avisoTimer = nullptr;

QString duracao(const ExameCsv & e)
{
    const quint64 s = (quint64)e.linhas.size() * e.passoMs / 1000u;
    QString d = (s >= 3600u)
        ? QStringLiteral("%1 h %2 min").arg(s / 3600u).arg((s / 60u) % 60u, 2, 10, QLatin1Char('0'))
        : QStringLiteral("%1 min %2 s").arg(s / 60u).arg(s % 60u, 2, 10, QLatin1Char('0'));
    QString passo = (e.passoMs % 1000u)
        ? QString::number(e.passoMs / 1000.0, 'f', 1).replace(QLatin1Char('.'), QLatin1Char(','))
        : QString::number(e.passoMs / 1000u);
    return QStringLiteral("%1 amostras de %2 s, %3").arg(e.linhas.size()).arg(passo).arg(d);
}

lv_obj_t * rotulo(lv_obj_t * pai, const lv_font_t * fonte, lv_color_t cor)
{
    lv_obj_t * l = lv_label_create(pai);
    lv_obj_set_style_text_font(l, fonte, 0);
    lv_obj_set_style_text_color(l, cor, 0);
    return l;
}

void escolher(lv_event_t * ev);
void cancelar(lv_event_t * ev) { LV_UNUSED(ev); exameUsbSeletorFechar(); }

/** Uma linha da lista. `usavel` false = sem clique, com o motivo no lugar. */
lv_obj_t * linha(lv_obj_t * lista, int idx, const QString & titulo,
                 const QString & detalhe, bool usavel, bool ativo)
{
    lv_obj_t * b = lv_obj_create(lista);
    lv_obj_set_size(b, LV_PCT(100), 68);
    lv_obj_remove_flag(b, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_style_radius(b, 6, 0);
    lv_obj_set_style_pad_hor(b, 14, 0);
    lv_obj_set_style_pad_ver(b, 8, 0);
    lv_obj_set_style_bg_color(b, COL_BG_PANEL, 0);
    lv_obj_set_style_border_width(b, ativo ? 2 : 1, 0);
    lv_obj_set_style_border_color(b, ativo ? COL_ACCENT : COL_BORDER, 0);

    if(usavel) {
        lv_obj_add_flag(b, LV_OBJ_FLAG_CLICKABLE);
        lv_obj_set_style_border_color(b, COL_ACCENT, LV_STATE_PRESSED);
        lv_obj_set_style_border_width(b, 2, LV_STATE_PRESSED);
        lv_obj_set_style_bg_color(b, COL_BG_SURFACE, LV_STATE_PRESSED);
        lv_obj_add_event_cb(b, escolher, LV_EVENT_CLICKED, (void *)(intptr_t)idx);
    }
    else {
        lv_obj_remove_flag(b, LV_OBJ_FLAG_CLICKABLE);
    }

    lv_obj_t * t = rotulo(b, &lv_font_tt_20, usavel ? COL_TEXT : COL_TEXT_TER);
    lv_label_set_long_mode(t, LV_LABEL_LONG_DOT);
    lv_obj_set_width(t, LV_PCT(ativo ? 88 : 100));
    lv_label_set_text(t, titulo.toUtf8().constData());
    lv_obj_align(t, LV_ALIGN_TOP_LEFT, 0, 0);

    lv_obj_t * d = rotulo(b, &lv_font_tt_16, usavel ? COL_TEXT_SEC : COL_TEXT_TER);
    lv_label_set_long_mode(d, LV_LABEL_LONG_DOT);
    lv_obj_set_width(d, LV_PCT(100));
    lv_label_set_text(d, detalhe.toUtf8().constData());
    lv_obj_align(d, LV_ALIGN_BOTTOM_LEFT, 0, 0);

    if(ativo) {
        lv_obj_t * ic = rotulo(b, &lv_font_tt_20, COL_ACCENT);
        lv_label_set_text(ic, ICON_OK_CIRCLED);
        lv_obj_align(ic, LV_ALIGN_TOP_RIGHT, 0, 0);
    }
    return b;
}

void escolher(lv_event_t * ev)
{
    const int idx = (int)(intptr_t)lv_event_get_user_data(ev);

    /* Com gravacao em curso, NAO troca. Trocar os dados no meio gravaria dois
     * pacientes no mesmo exame -- e o arquivo sairia com o nome de um deles. */
    if(examFlowState() == EXAM_RECORDING) {
        lv_label_set_text(s_msg, QStringLiteral("H\u00E1 uma grava\u00E7\u00E3o em andamento. "
                                                "Finalize ou cancele o exame antes de trocar.")
                                     .toUtf8().constData());
        lv_obj_remove_flag(s_msg, LV_OBJ_FLAG_HIDDEN);
        qDebug() << "seletor: troca recusada, gravacao em curso";
        return;
    }

    QString nome;
    if(idx == 0) {
        simLoopUsarEmbutido();
        nome = QStringLiteral("exame de demonstração");
    }
    else if(idx - 1 < s_cand.size() && simLoopUsar(s_cand[idx - 1])) {
        nome = s_cand[idx - 1].nome;
    }
    else {
        return;
    }

    /* As curvas e a janela de variabilidade ainda guardam o exame anterior.
     * Sem zerar, os primeiros dez minutos mostrariam dois pacientes emendados
     * -- e o "estavel" julgaria uma janela metade de cada um. */
    calorimeterRestartHistory();

    exameUsbSeletorFechar();
    exameUsbAviso(QStringLiteral("Simulando: %1").arg(nome));
    qDebug().noquote() << "seletor: simulando" << nome;
}

void apagaAviso(lv_timer_t * t)
{
    LV_UNUSED(t);
    if(s_aviso) lv_obj_delete(s_aviso);
    s_aviso = nullptr;
    s_avisoTimer = nullptr;
}

} // namespace

void exameUsbSeletorAbrir(const QString & raiz)
{
    exameUsbSeletorFechar();

    s_cand.clear();
    /* Raiz vazia = sem pendrive: so o embutido. Listar "" listaria a pasta
     * corrente do processo, que e a do executavel. */
    if(!raiz.isEmpty())
        for(const QString & p : exameUsbListar(raiz)) s_cand << exameCsvAbrir(p);

    /* Fundo que cobre a tela inteira e RECEBE o toque: sem ele um toque fora
     * do painel atravessaria para o botao da tela de baixo. */
    s_fundo = lv_obj_create(lv_layer_top());
    lv_obj_set_size(s_fundo, 800, 480);
    lv_obj_set_pos(s_fundo, 0, 0);
    lv_obj_remove_flag(s_fundo, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_add_flag(s_fundo, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_set_style_radius(s_fundo, 0, 0);
    lv_obj_set_style_border_width(s_fundo, 0, 0);
    lv_obj_set_style_bg_color(s_fundo, COL_BG_APP, 0);
    lv_obj_set_style_bg_opa(s_fundo, LV_OPA_80, 0);

    lv_obj_t * p = lv_obj_create(s_fundo);
    lv_obj_set_size(p, 700, 440);
    lv_obj_center(p);
    lv_obj_remove_flag(p, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_style_radius(p, 8, 0);
    lv_obj_set_style_bg_color(p, COL_BG_SURFACE, 0);
    lv_obj_set_style_border_color(p, COL_BORDER, 0);
    lv_obj_set_style_border_width(p, 1, 0);
    lv_obj_set_style_pad_all(p, 16, 0);
    lv_obj_set_style_pad_row(p, 10, 0);
    lv_obj_set_flex_flow(p, LV_FLEX_FLOW_COLUMN);

    lv_obj_t * ti = rotulo(p, &lv_font_tt_28, COL_TEXT);
    lv_label_set_text(ti, "Exames no pendrive");

    lv_obj_t * sub = rotulo(p, &lv_font_tt_16, COL_TEXT_SEC);
    const QString qtos = raiz.isEmpty()
        ? QStringLiteral("Nenhum pendrive com CSV encontrado.")
        : s_cand.isEmpty()
        ? QStringLiteral("nenhum CSV em %1").arg(QDir::toNativeSeparators(raiz))
        : QStringLiteral("%1 arquivo(s) em %2. Toque no exame que o simulador deve reproduzir.")
              .arg(s_cand.size()).arg(QDir::toNativeSeparators(raiz));
    lv_label_set_long_mode(sub, LV_LABEL_LONG_DOT);
    lv_obj_set_width(sub, LV_PCT(100));
    lv_label_set_text(sub, qtos.toUtf8().constData());

    lv_obj_t * lista = lv_obj_create(p);
    lv_obj_set_width(lista, LV_PCT(100));
    lv_obj_set_flex_grow(lista, 1);
    lv_obj_set_flex_flow(lista, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_scroll_dir(lista, LV_DIR_VER);
    lv_obj_set_style_pad_all(lista, 0, 0);
    lv_obj_set_style_pad_row(lista, 8, 0);
    lv_obj_set_style_bg_opa(lista, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_width(lista, 0, 0);

    s_linhas.clear();
    /* A duracao sai do PROPRIO arquivo embutido, pelo mesmo leitor. Escrita a
     * mao, ficou "106 amostras, 17 min 40 s" depois de o exame ser cortado
     * para 56 amostras em 22/09/2026, ate 25/11/2026. */
    QString detEmbutido = QStringLiteral("respiração espontânea");
    {
        QFile f(QStringLiteral(":/dados/simulador_loop.csv"));
        if(f.open(QIODevice::ReadOnly)) {
            const ExameCsv e = exameCsvLer(f.readAll(), QStringLiteral("simulador_loop.csv"));
            if(e.ok) detEmbutido += QStringLiteral(", ") + duracao(e);
        }
    }
    s_linhas << linha(lista, 0, QStringLiteral("Exame de demonstração (embutido)"),
                      detEmbutido, true, simLoopEhEmbutido());

    for(int i = 0; i < s_cand.size(); i++) {
        const ExameCsv & c = s_cand[i];
        const bool ativo = c.ok && !simLoopEhEmbutido() &&
                           simLoopOrigem() == c.origem;
        QString det = c.ok
            ? duracao(c) + (c.calculouFe ? QStringLiteral(", FeO2/FeCO2 calculados") : QString())
            : QStringLiteral("Não dá para usar: %1").arg(c.erro);
        s_linhas << linha(lista, i + 1, c.nome, det, c.ok, ativo);
    }

    s_msg = rotulo(p, &lv_font_tt_16, COL_TEXT);
    lv_obj_set_width(s_msg, LV_PCT(100));
    lv_label_set_long_mode(s_msg, LV_LABEL_LONG_WRAP);
    lv_obj_add_flag(s_msg, LV_OBJ_FLAG_HIDDEN);

    lv_obj_t * bc = lv_button_create(p);
    lv_obj_set_size(bc, 180, TOUCH_MIN + 4);
    lv_obj_set_style_radius(bc, 6, 0);
    lv_obj_set_style_bg_color(bc, COL_BG_PANEL, 0);
    lv_obj_set_style_border_color(bc, COL_BORDER, 0);
    lv_obj_set_style_border_width(bc, 1, 0);
    lv_obj_set_style_border_color(bc, COL_ACCENT, LV_STATE_PRESSED);
    lv_obj_set_style_border_width(bc, 2, LV_STATE_PRESSED);
    lv_obj_add_event_cb(bc, cancelar, LV_EVENT_CLICKED, nullptr);
    lv_obj_t * lc = rotulo(bc, &lv_font_tt_20, COL_TEXT);
    lv_label_set_text(lc, "Cancelar");
    lv_obj_center(lc);

    /* Para o arnes de toque (tools/toque-real-windows.py --usb): onde cada
     * linha ficou, lido do layout de verdade. O painel e flex; calcular a
     * posicao la fora erraria a linha sem aviso no primeiro ajuste de fonte. */
    lv_obj_update_layout(s_fundo);
    qDebug().noquote() << "seletor aberto:"
                       << (raiz.isEmpty() ? QStringLiteral("(sem pendrive)")
                                          : QDir::toNativeSeparators(raiz));
    for(int i = 0; i < s_linhas.size(); i++) {
        lv_area_t a;
        lv_obj_get_coords(s_linhas[i], &a);
        qDebug().noquote() << QStringLiteral("seletor linha %1 area %2,%3,%4,%5")
                                  .arg(i).arg(a.x1).arg(a.y1).arg(a.x2).arg(a.y2);
    }
}

void exameUsbSeletorFechar(void)
{
    if(s_fundo) {
        lv_obj_delete(s_fundo);
        qDebug() << "seletor fechado";
    }
    s_fundo = nullptr;
    s_msg = nullptr;
    s_linhas.clear();
    s_cand.clear();
}

bool exameUsbSeletorAberto(void) { return s_fundo != nullptr; }

void exameUsbAviso(const QString & texto)
{
    if(s_avisoTimer) { lv_timer_delete(s_avisoTimer); s_avisoTimer = nullptr; }
    if(s_aviso) { lv_obj_delete(s_aviso); s_aviso = nullptr; }

    /* SEM clique: o aviso fica por cima da tela e nao pode tomar o toque de
     * quem ja voltou a operar a tela de baixo. */
    s_aviso = lv_obj_create(lv_layer_top());
    lv_obj_remove_flag(s_aviso, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_remove_flag(s_aviso, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_size(s_aviso, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
    lv_obj_set_style_radius(s_aviso, 6, 0);
    lv_obj_set_style_bg_color(s_aviso, COL_BG_PANEL, 0);
    lv_obj_set_style_border_color(s_aviso, COL_ACCENT, 0);
    lv_obj_set_style_border_width(s_aviso, 1, 0);
    lv_obj_set_style_pad_hor(s_aviso, 16, 0);
    lv_obj_set_style_pad_ver(s_aviso, 10, 0);

    lv_obj_t * l = rotulo(s_aviso, &lv_font_tt_20, COL_TEXT);
    lv_label_set_text(l, texto.toUtf8().constData());
    lv_obj_align(s_aviso, LV_ALIGN_BOTTOM_MID, 0, -64);

    s_avisoTimer = lv_timer_create(apagaAviso, 3500, nullptr);
    lv_timer_set_repeat_count(s_avisoTimer, 1);
}

void exameUsbLimpa(void)
{
    exameUsbSeletorFechar();
    if(s_avisoTimer) { lv_timer_delete(s_avisoTimer); s_avisoTimer = nullptr; }
    if(s_aviso) { lv_obj_delete(s_aviso); s_aviso = nullptr; }
}

lv_obj_t * exameUsbSeletorFundo(void)    { return s_fundo; }
int        exameUsbSeletorLinhas(void)   { return s_linhas.size(); }
lv_obj_t * exameUsbSeletorLinha(int i)   { return (i >= 0 && i < s_linhas.size()) ? s_linhas[i] : nullptr; }
lv_obj_t * exameUsbSeletorMensagem(void) { return s_msg; }
