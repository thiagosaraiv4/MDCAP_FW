/**
 * @file calLicenses.c
 * @brief Avisos de licenca do software de terceiros (ver calLicenses.h).
 */

#include "app.h"
#include "calLicenses.h"

#include "mdiTheme.h"
#include "guiNav.h"
#include "calService.h"
#include "i18n.h"
#include <string.h>

lv_obj_t * wd_calLicensesPage;

static lv_obj_t * lb_title;
static lv_obj_t * lb_back;
static lv_obj_t * wd_box;     /**< o container que rola */
static lv_obj_t * wd_body;    /**< a coluna dos blocos de texto */
static lv_obj_t * lb_intro;

/* O texto NAO passa pela tabela de traducao, e e deliberado.
 *
 * O aviso de licenca so vale na forma em que foi concedido: traduzir "THE
 * SOFTWARE IS PROVIDED AS IS, WITHOUT WARRANTY OF ANY KIND" muda um texto
 * juridico que a licenca manda reproduzir. Fica em ingles, como esta na fonte.
 * O que traduz e a moldura da tela — titulo e botao.
 *
 * As versoes acompanham o dossie de SOUP do relatorio; mudar biblioteca sem
 * mexer aqui deixa o aparelho declarando a versao errada.
 *
 * ---------------------------------------------------------------------------
 * O TEXTO DAS LICENCAS FICA NA FORMA ORIGINAL, EM INGLES. Decidido em
 * 14/08/2026, quando a varredura de traducao chegou neste arquivo.
 *
 * Nao e traducao esquecida. E o contrario: traduzir e que seria o risco.
 *
 * Quem obriga aqui nao e norma de equipamento — e a propria licenca. O BSD-3
 * exige "reproduce the above copyright notice, this list of conditions and the
 * following disclaimer"; o MIT exige que o aviso "shall be included in all
 * copies"; e a Ubuntu Font Licence 1.0, na clausula 1, exige
 * que cada copia do Font Software contenha o aviso de copyright E a licenca,
 * o que aqui e cumprido de forma legivel na tela (a fonte vai embutida no
 * binario, em gl_system_font.c). O verbo e reproduzir: texto traduzido ja nao e aquele aviso. E os
 * blocos de isencao vem em caixa alta de proposito, porque a conspicuidade faz
 * parte do que foi concedido.
 *
 * As normas que o projeto segue nao pedem o contrario. A IEC 62304 trata
 * software de terceiros como SOUP e cobra identificacao — nome, versao,
 * fabricante — no dossie, que e o que o comentario acima amarra; nao diz nada
 * sobre o idioma do aviso na tela. Exigencia de idioma, nas normas de uso e
 * rotulagem, recai sobre instrucao de operacao e informacao de seguranca, e
 * aviso de copyright nao e nem uma coisa nem outra.
 *
 * RESSALVA: isto e leitura de engenharia, nao parecer regulatorio. A
 * confirmacao esta na lista da qualidade, secao 6 do ESTADO_DO_PROJETO.md. Se
 * vier exigencia em contrario, o caminho e ACRESCENTAR traducao de cortesia ao
 * lado do original — nunca substituir.
 * ------------------------------------------------------------------------- */
/* Comeca direto no primeiro separador: a frase de abertura saiu daqui e virou
 * rotulo proprio (STR_LIC_INTRO), porque ela e nossa e traduz, enquanto tudo
 * que vem abaixo fica na forma original. */
static const char licencas[] =
    "===========================================================\n"
    "LVGL 9.5.0 - Light and Versatile Graphics Library\n"
    "https://lvgl.io\n"
    "MIT License. Copyright (c) 2025 LVGL Kft\n"
    "===========================================================\n"
    "\n"
    "Permission is hereby granted, free of charge, to any person obtaining\n"
    "a copy of this software and associated documentation files (the\n"
    "\"Software\"), to deal in the Software without restriction, including\n"
    "without limitation the rights to use, copy, modify, merge, publish,\n"
    "distribute, sublicense, and/or sell copies of the Software, and to\n"
    "permit persons to whom the Software is furnished to do so, subject to\n"
    "the following conditions:\n"
    "\n"
    "The above copyright notice and this permission notice shall be\n"
    "included in all copies or substantial portions of the Software.\n"
    "\n"
    "THE SOFTWARE IS PROVIDED \"AS IS\", WITHOUT WARRANTY OF ANY KIND,\n"
    "EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF\n"
    "MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE AND\n"
    "NONINFRINGEMENT. IN NO EVENT SHALL THE AUTHORS OR COPYRIGHT HOLDERS BE\n"
    "LIABLE FOR ANY CLAIM, DAMAGES OR OTHER LIABILITY, WHETHER IN AN ACTION\n"
    "OF CONTRACT, TORT OR OTHERWISE, ARISING FROM, OUT OF OR IN CONNECTION\n"
    "WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE SOFTWARE.\n"
    "\n"
    "\n"
    "===========================================================\n"
    "stb_truetype - font rasterizer\n"
    "https://github.com/nothings/stb\n"
    "Sean Barrett. Dominio publico (Unlicense) ou MIT, a escolha de quem usa.\n"
    "===========================================================\n"
    "\n"
    "ALTERNATIVE A - MIT License\n"
    "Copyright (c) 2017 Sean Barrett\n"
    "\n"
    "Permission is hereby granted, free of charge, to any person obtaining\n"
    "a copy of this software and associated documentation files (the\n"
    "\"Software\"), to deal in the Software without restriction, including\n"
    "without limitation the rights to use, copy, modify, merge, publish,\n"
    "distribute, sublicense, and/or sell copies of the Software, and to\n"
    "permit persons to whom the Software is furnished to do so, subject to\n"
    "the following conditions:\n"
    "\n"
    "The above copyright notice and this permission notice shall be\n"
    "included in all copies or substantial portions of the Software.\n"
    "\n"
    "THE SOFTWARE IS PROVIDED \"AS IS\", WITHOUT WARRANTY OF ANY KIND,\n"
    "EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF\n"
    "MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE AND\n"
    "NONINFRINGEMENT. IN NO EVENT SHALL THE AUTHORS OR COPYRIGHT HOLDERS BE\n"
    "LIABLE FOR ANY CLAIM, DAMAGES OR OTHER LIABILITY, WHETHER IN AN ACTION\n"
    "OF CONTRACT, TORT OR OTHERWISE, ARISING FROM, OUT OF OR IN CONNECTION\n"
    "WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE SOFTWARE.\n"
    "\n"
    "ALTERNATIVE B - Public Domain (Unlicense)\n"
    "This is free and unencumbered software released into the public domain.\n"
    "Anyone is free to copy, modify, publish, use, compile, sell, or\n"
    "distribute this software, either in source code form or as a compiled\n"
    "binary, for any purpose, commercial or non-commercial, and by any\n"
    "means.\n"
    "\n"
    "\n"
    "===========================================================\n"
    "STM32Cube HAL / CMSIS\n"
    "STMicroelectronics\n"
    "BSD-3-Clause. Copyright (c) 2017 STMicroelectronics.\n"
    "===========================================================\n"
    "\n"
    "Redistribution and use in source and binary forms, with or without\n"
    "modification, are permitted provided that the following conditions are\n"
    "met:\n"
    "\n"
    "1. Redistributions of source code must retain the above copyright\n"
    "   notice, this list of conditions and the following disclaimer.\n"
    "2. Redistributions in binary form must reproduce the above copyright\n"
    "   notice, this list of conditions and the following disclaimer in the\n"
    "   documentation and/or other materials provided with the\n"
    "   distribution.\n"
    "3. Neither the name of the copyright holder nor the names of its\n"
    "   contributors may be used to endorse or promote products derived\n"
    "   from this software without specific prior written permission.\n"
    "\n"
    "THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS\n"
    "\"AS IS\" AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT\n"
    "LIMITED TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR\n"
    "A PARTICULAR PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT\n"
    "HOLDER OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL,\n"
    "SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT\n"
    "LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE,\n"
    "DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY\n"
    "THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT\n"
    "(INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE\n"
    "OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.\n"
    "\n"
    "\n"
    "===========================================================\n"
    "Ubuntu Font Family - a fonte de toda a interface\n"
    "https://design.ubuntu.com/font\n"
    "Copyright 2011 Canonical Ltd. Ubuntu Font Licence 1.0.\n"
    "===========================================================\n"
    "\n"
    "-------------------------------\n"
    "UBUNTU FONT LICENCE Version 1.0\n"
    "-------------------------------\n"
    "\n"
    "PREAMBLE\n"
    "This licence allows the licensed fonts to be used, studied, modified and\n"
    "redistributed freely. The fonts, including any derivative works, can be\n"
    "bundled, embedded, and redistributed provided the terms of this licence\n"
    "are met. The fonts and derivatives, however, cannot be released under\n"
    "any other licence. The requirement for fonts to remain under this\n"
    "licence does not require any document created using the fonts or their\n"
    "derivatives to be published under this licence, as long as the primary\n"
    "purpose of the document is not to be a vehicle for the distribution of\n"
    "the fonts.\n"
    "\n"
    "DEFINITIONS\n"
    "\"Font Software\" refers to the set of files released by the Copyright\n"
    "Holder(s) under this licence and clearly marked as such. This may\n"
    "include source files, build scripts and documentation.\n"
    "\n"
    "\"Original Version\" refers to the collection of Font Software components\n"
    "as received under this licence.\n"
    "\n"
    "\"Modified Version\" refers to any derivative made by adding to, deleting,\n"
    "or substituting -- in part or in whole -- any of the components of the\n"
    "Original Version, by changing formats or by porting the Font Software to\n"
    "a new environment.\n"
    "\n"
    "\"Copyright Holder(s)\" refers to all individuals and companies who have a\n"
    "copyright ownership of the Font Software.\n"
    "\n"
    "\"Substantially Changed\" refers to Modified Versions which can be easily\n"
    "identified as dissimilar to the Font Software by users of the Font\n"
    "Software comparing the Original Version with the Modified Version.\n"
    "\n"
    "To \"Propagate\" a work means to do anything with it that, without\n"
    "permission, would make you directly or secondarily liable for\n"
    "infringement under applicable copyright law, except executing it on a\n"
    "computer or modifying a private copy. Propagation includes copying,\n"
    "distribution (with or without modification and with or without charging\n"
    "a redistribution fee), making available to the public, and in some\n"
    "countries other activities as well.\n"
    "\n"
    "PERMISSION & CONDITIONS\n"
    "This licence does not grant any rights under trademark law and all such\n"
    "rights are reserved.\n"
    "\n"
    "Permission is hereby granted, free of charge, to any person obtaining a\n"
    "copy of the Font Software, to propagate the Font Software, subject to\n"
    "the below conditions:\n"
    "\n"
    "1) Each copy of the Font Software must contain the above copyright\n"
    "notice and this licence. These can be included either as stand-alone\n"
    "text files, human-readable headers or in the appropriate machine-\n"
    "readable metadata fields within text or binary files as long as those\n"
    "fields can be easily viewed by the user.\n"
    "\n"
    "2) The font name complies with the following:\n"
    "(a) The Original Version must retain its name, unmodified.\n"
    "(b) Modified Versions which are Substantially Changed must be renamed to\n"
    "avoid use of the name of the Original Version or similar names entirely.\n"
    "(c) Modified Versions which are not Substantially Changed must be\n"
    "renamed to both (i) retain the name of the Original Version and (ii) add\n"
    "additional naming elements to distinguish the Modified Version from the\n"
    "Original Version. The name of such Modified Versions must be the name of\n"
    "the Original Version, with \"derivative X\" where X represents the name of\n"
    "the new work, appended to that name.\n"
    "\n"
    "3) The name(s) of the Copyright Holder(s) and any contributor to the\n"
    "Font Software shall not be used to promote, endorse or advertise any\n"
    "Modified Version, except (i) as required by this licence, (ii) to\n"
    "acknowledge the contribution(s) of the Copyright Holder(s) or (iii) with\n"
    "their explicit written permission.\n"
    "\n"
    "4) The Font Software, modified or unmodified, in part or in whole, must\n"
    "be distributed entirely under this licence, and must not be distributed\n"
    "under any other licence. The requirement for fonts to remain under this\n"
    "licence does not affect any document created using the Font Software,\n"
    "except any version of the Font Software extracted from a document\n"
    "created using the Font Software may only be distributed under this\n"
    "licence.\n"
    "\n"
    "TERMINATION\n"
    "This licence becomes null and void if any of the above conditions are\n"
    "not met.\n"
    "\n"
    "DISCLAIMER\n"
    "THE FONT SOFTWARE IS PROVIDED \"AS IS\", WITHOUT WARRANTY OF ANY KIND,\n"
    "EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO ANY WARRANTIES OF\n"
    "MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT OF\n"
    "COPYRIGHT, PATENT, TRADEMARK, OR OTHER RIGHT. IN NO EVENT SHALL THE\n"
    "COPYRIGHT HOLDER BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER LIABILITY,\n"
    "INCLUDING ANY GENERAL, SPECIAL, INDIRECT, INCIDENTAL, OR CONSEQUENTIAL\n"
    "DAMAGES, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING\n"
    "FROM, OUT OF THE USE OR INABILITY TO USE THE FONT SOFTWARE OR FROM OTHER\n"
    "DEALINGS IN THE FONT SOFTWARE.\n"
    "\n"
    "\n"
    "===========================================================\n"
    "NemaGFX - biblioteca da GPU NeoChrom (GPU2D) do STM32U5G9\n"
    "https://think-silicon.com/products/software/nemagfx-api\n"
    "Copyright (c) 2023 Think Silicon Single Member PC\n"
    "===========================================================\n"
    "\n"
    "Permission is hereby granted, free of charge, to any person obtaining\n"
    "a copy of this header file and/or associated documentation files to\n"
    "use, copy, modify, merge, publish, distribute, sublicense, and/or sell\n"
    "copies of the Materials, and to permit persons to whom the Materials\n"
    "are furnished to do so, subject to the following conditions:\n"
    "\n"
    "The above copyright notice and this permission notice shall be\n"
    "included in all copies or substantial portions of the Materials.\n"
    "\n"
    "MODIFICATIONS TO THIS FILE MAY MEAN IT NO LONGER ACCURATELY REFLECTS\n"
    "NEMAGFX API. THE UNMODIFIED, NORMATIVE VERSIONS OF THINK-SILICON\n"
    "NEMAGFX SPECIFICATIONS AND HEADER INFORMATION ARE LOCATED AT:\n"
    "  https://think-silicon.com/products/software/nemagfx-api\n"
    "\n"
    "The software is provided 'as is', without warranty of any kind,\n"
    "express or implied, including but not limited to the warranties of\n"
    "merchantability, fitness for a particular purpose and noninfringement.\n"
    "In no event shall Think Silicon Single Member PC be liable for any\n"
    "claim, damages or other liability, whether in an action of contract,\n"
    "tort or otherwise, arising from, out of or in connection with the\n"
    "software or the use or other dealings in the software.\n"
    /* As tres de baixo estao ligadas no ELF e ficaram de fora desta tela ate
     * 14/10/2026 (DOC-SW-06 §1.1). Duas sao LGPL: o aviso abaixo e o que o
     * proprio arquivo-fonte traz, copiado sem mudar. A da BQ27441 nao esta no
     * arquivo; o texto MIT veio do LICENSE.md do repositorio de origem, lido em
     * 14/10/2026 (copia em D:/arquivo-capnografo/referencias). Que isto baste
     * para a LGPL ligada estaticamente e analise juridica da empresa, nao
     * decisao deste arquivo. */
    "\n"
    "\n"
    "===========================================================\n"
    "WString.h - String library for Wiring & Arduino\n"
    "...mostly rewritten by Paul Stoffregen...\n"
    "Copyright (c) 2009-10 Hernando Barragan.  All right reserved.\n"
    "Copyright 2011, Paul Stoffregen, paul@pjrc.com\n"
    "GNU Lesser General Public License 2.1 ou posterior\n"
    "===========================================================\n"
    "\n"
    "This library is free software; you can redistribute it and/or\n"
    "modify it under the terms of the GNU Lesser General Public\n"
    "License as published by the Free Software Foundation; either\n"
    "version 2.1 of the License, or (at your option) any later version.\n"
    "\n"
    "This library is distributed in the hope that it will be useful,\n"
    "but WITHOUT ANY WARRANTY; without even the implied warranty of\n"
    "MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU\n"
    "Lesser General Public License for more details.\n"
    "\n"
    "You should have received a copy of the GNU Lesser General Public\n"
    "License along with this library; if not, write to the Free Software\n"
    "Foundation, Inc., 51 Franklin St, Fifth Floor, Boston, MA  02110-1301  USA\n"
    "\n"
    "\n"
    "===========================================================\n"
    "VIDI-X_BQ24295 v.1.1 - carregador de bateria BQ24295\n"
    "Originalmente de daumemo.com (https://github.com/daumemo/Arduino_BQ24295),\n"
    "ampliada pelo VIDI X Team (https://vidi-x.org)\n"
    "GNU Lesser General Public License (LGPL)\n"
    "===========================================================\n"
    "\n"
    "This project continues to be licensed under the GNU Lesser General Public\n"
    "License (LGPL) to ensure free use, distribution, and modification of the\n"
    "code with the obligation to share changes under the same conditions.\n"
    "Considering the newly introduced upgrades and modifications, we recommend\n"
    "using LGPL version 3 or later to ensure greater compatibility with modern\n"
    "software standards and better protection of both users' and authors'\n"
    "freedoms.\n"
    "\n"
    "This license change aims to better align with the latest practices in the\n"
    "software industry, ensuring that all modifications and improvements are\n"
    "clearly documented and shared in the spirit of open source. LGPL version 3\n"
    "provides more detailed guidelines on patents and tivo-compatible version,\n"
    "thus offering additional security and clarity for all users and contributors.\n"
    "\n"
    "For more information about LGPL v3 and the differences from previous\n"
    "versions, please visit [GNU's official page]\n"
    "(https://www.gnu.org/licenses/lgpl-3.0.html).\n"
    "\n"
    "\n"
    "===========================================================\n"
    "SparkFun BQ27441 Arduino Library - medidor de bateria BQ27441\n"
    "Jim Lindblom @ SparkFun Electronics\n"
    "https://github.com/sparkfun/SparkFun_BQ27441_Arduino_Library\n"
    "MIT License. Copyright (c) 2016 SparkFun Electronics, Inc.\n"
    "===========================================================\n"
    "\n"
    "Permission is hereby granted, free of charge, to any person obtaining a copy\n"
    "of this software and associated documentation files (the \"Software\"), to deal\n"
    "in the Software without restriction, including without limitation the rights\n"
    "to use, copy, modify, merge, publish, distribute, sublicense, and/or sell\n"
    "copies of the Software, and to permit persons to whom the Software is\n"
    "furnished to do so, subject to the following conditions:\n"
    "\n"
    "The above copyright notice and this permission notice shall be included in all\n"
    "copies or substantial portions of the Software.\n"
    "\n"
    "THE SOFTWARE IS PROVIDED \"AS IS\", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR\n"
    "IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,\n"
    "FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE\n"
    "AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER\n"
    "LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,\n"
    "OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE\n"
    "SOFTWARE.\n";

/* O TEXTO EM BLOCOS (13/11/2026), e nao num rotulo so.
 *
 * Com as 301 linhas num rotulo, cada quadro do arraste refazia as quebras de
 * linha de ate 1024 px de texto acima do que estava visivel: o "hint" do LVGL
 * so guarda posicao a cada 1024 px (lv_draw_label.c, LV_LABEL_HINT_UPDATE_TH).
 * Medido no kit: o desenho do rotulo levava 88 ms por quadro, 20 deles nas
 * letras e o resto nas quebras. Em blocos de ate LIC_LINHAS linhas, cada
 * rotulo fica bem abaixo dos 1024 px, e o que esta fora da caixa nem e
 * visitado no desenho.
 *
 * O TEXTO NAO MUDA. A constante `licencas` continua inteira; ela e copiada
 * uma vez para licRam, e os blocos sao cortados ali, sempre numa linha em
 * branco: o "\n\n" do corte vira o fim do bloco e o vao entre os rotulos, que
 * tem a altura de uma linha. A bateria confere que os blocos, juntados de
 * volta por "\n\n", dao a constante caractere a caractere (RS-IHM-10).
 *
 * Fora do heap do LVGL de proposito: copiar 15 KB para la estourou o heap do
 * simulador na primeira tentativa (a bateria caiu sem escrever o registro). */
#define LIC_LINHAS 30
static char licRam[sizeof(licencas)];

static void montaBlocos(lv_obj_t * coluna)
{
    lv_memcpy(licRam, licencas, sizeof(licencas));
    char * ini = licRam;
    char * p = licRam;
    uint32_t linhas = 0;
    while(*p) {
        if(p[0] == '\n' && p[1] == '\n' && linhas >= LIC_LINHAS) {
            *p = '\0';
            lv_obj_t * lb = lv_label_create(coluna);
            lv_obj_set_width(lb, 716);
            lv_label_set_long_mode(lb, LV_LABEL_LONG_WRAP);
            lv_obj_set_style_text_font(lb, &lv_font_tt_16, 0);
            lv_obj_set_style_text_color(lb, COL_TEXT_SEC, 0);
            lv_obj_remove_flag(lb, LV_OBJ_FLAG_SCROLLABLE);
            lv_label_set_text_static(lb, ini);
            p += 2;
            ini = p;
            linhas = 0;
            continue;
        }
        if(*p == '\n') linhas++;
        p++;
    }
    lv_obj_t * lb = lv_label_create(coluna);
    lv_obj_set_width(lb, 716);
    lv_label_set_long_mode(lb, LV_LABEL_LONG_WRAP);
    lv_obj_set_style_text_font(lb, &lv_font_tt_16, 0);
    lv_obj_set_style_text_color(lb, COL_TEXT_SEC, 0);
    lv_obj_remove_flag(lb, LV_OBJ_FLAG_SCROLLABLE);
    lv_label_set_text_static(lb, ini);
}

static void backEvent(lv_event_t * e)
{
    LV_UNUSED(e);
    if(guiCanGoBack()) guiBack();
    else               loadCalServiceScreen();
}

void calLicensesInit(void)
{
    wd_calLicensesPage = lv_obj_create(lv_screen_active());
    lv_obj_set_size(wd_calLicensesPage, 800, SCR_H);
    lv_obj_set_pos(wd_calLicensesPage, 0, SCR_Y0);
    lv_obj_remove_flag(wd_calLicensesPage, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_style_bg_color(wd_calLicensesPage, COL_BG_APP, 0);
    lv_obj_set_style_border_width(wd_calLicensesPage, 0, 0);
    lv_obj_set_style_radius(wd_calLicensesPage, 0, 0);
    lv_obj_set_style_pad_all(wd_calLicensesPage, 0, 0);
    lv_obj_add_flag(wd_calLicensesPage, LV_OBJ_FLAG_HIDDEN);

    lb_title = lv_label_create(wd_calLicensesPage);
    lv_obj_set_style_text_font(lb_title, &lv_font_tt_28, 0);
    lv_obj_set_style_text_color(lb_title, COL_TEXT, 0);
    lv_obj_align(lb_title, LV_ALIGN_TOP_LEFT, 24, 12);

    /* Container rolavel com o texto dentro: sao ~120 linhas e a tela tem altura
     * para 20. Rolagem por pixel e nao por linha — texto juridico nao tem
     * unidade natural de salto. */
    lv_obj_t * box = lv_obj_create(wd_calLicensesPage);
    wd_box = box;
    lv_obj_set_size(box, 752, SCR_H - 120);
    lv_obj_set_pos(box, 24, 56);
    lv_obj_set_style_bg_color(box, COL_BG_PANEL, 0);
    lv_obj_set_style_border_color(box, COL_BORDER, 0);
    lv_obj_set_style_border_width(box, 1, 0);
    lv_obj_set_style_radius(box, 6, 0);
    lv_obj_set_style_pad_all(box, 12, 0);
    lv_obj_set_scroll_dir(box, LV_DIR_VER);
    lv_obj_set_style_bg_color(box, COL_ACCENT, LV_PART_SCROLLBAR);
    lv_obj_set_style_bg_opa(box, LV_OPA_60, LV_PART_SCROLLBAR);
    lv_obj_set_style_width(box, 6, LV_PART_SCROLLBAR);
    /* SEM o estilo do tema para a barra "rolando" (bancada de 13/11/2026).
     * Ele so muda a opacidade da barra, mas no LVGL 9.5 qualquer mudanca
     * visual de estado chama lv_obj_refresh_style(obj, LV_PART_ANY,
     * LV_STYLE_PROP_ANY) (lv_obj.c, update_obj_state), que refaz o estilo de
     * TODOS os filhos: o rotulo de 17 mil caracteres era medido de novo duas
     * vezes ao comecar o arraste e duas ao soltar, 119 ms cada medida no kit.
     * Sem estilo nesse estado, a troca de estado nao muda nada e nao dispara
     * nada. A barra fica com a cor e a opacidade definidas acima. */
    lv_obj_remove_style(box, NULL, LV_PART_SCROLLBAR | LV_STATE_SCROLLED);

    /* Empilha introducao e corpo. Sem layout os dois cairiam em (0,0), um por
     * cima do outro; o flex tambem faz o vao entre eles nao depender de uma
     * linha em branco dentro do texto das licencas. */
    lv_obj_set_flex_flow(box, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_style_pad_row(box, 12, 0);

    lb_intro = lv_label_create(box);
    lv_obj_set_width(lb_intro, 716);
    lv_label_set_long_mode(lb_intro, LV_LABEL_LONG_WRAP);
    lv_obj_set_style_text_font(lb_intro, &lv_font_tt_16, 0);
    lv_obj_set_style_text_color(lb_intro, COL_TEXT, 0);

    /* Os blocos de texto numa coluna propria, transparente, com o vao de uma
     * linha entre eles; ver montaBlocos(). */
    wd_body = lv_obj_create(box);
    lv_obj_remove_style_all(wd_body);
    lv_obj_set_size(wd_body, 716, LV_SIZE_CONTENT);
    lv_obj_remove_flag(wd_body, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_remove_flag(wd_body, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_set_flex_flow(wd_body, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_style_pad_row(wd_body, lv_font_get_line_height(&lv_font_tt_16), 0);
    montaBlocos(wd_body);

    lv_obj_t * bt_back = lv_button_create(wd_calLicensesPage);
    lv_obj_set_size(bt_back, 160, TOUCH_MIN);
    lv_obj_align(bt_back, LV_ALIGN_BOTTOM_LEFT, 24, -12);
    lv_obj_set_style_radius(bt_back, 6, 0);
    lv_obj_set_style_bg_color(bt_back, COL_BG_PANEL, 0);
    lv_obj_set_style_border_color(bt_back, COL_BORDER, 0);
    lv_obj_set_style_border_width(bt_back, 1, 0);
    lb_back = lv_label_create(bt_back);
    lv_obj_set_style_text_font(lb_back, &lv_font_tt_20, 0);
    lv_obj_center(lb_back);
    lv_obj_add_event_cb(bt_back, backEvent, LV_EVENT_CLICKED, NULL);

    calLicensesTranslateWidgets();
}

void calLicensesTranslateWidgets(void)
{
    lv_label_set_text(lb_title, TXT(STR_LICENSES));
    lv_label_set_text(lb_back,  TXT(STR_BACK));
    lv_label_set_text(lb_intro, TXT(STR_LIC_INTRO));
    /* O corpo nao: ver o comentario no topo do arquivo. */
}

void loadCalLicensesScreen(void)
{
    guiEnter(loadCalLicensesScreen);
    guiShowPage(wd_calLicensesPage);
}

lv_obj_t * calLicensesBox(void) { return wd_box; }
uint32_t calLicensesParagraphCount(void) { return lv_obj_get_child_count(wd_body); }
lv_obj_t * calLicensesParagraph(uint32_t i) { return lv_obj_get_child(wd_body, (int32_t)i); }
const char * calLicensesSource(void) { return licencas; }
