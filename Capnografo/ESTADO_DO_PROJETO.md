# Estado do projeto — Calorímetro Metabolix M1

> Última atualização: **08/08/2026**
> Este arquivo é o ponto de partida para retomar o trabalho. Se você abriu uma
> sessão nova, leia daqui.

---

## 1. Onde o projeto está

O firmware nasceu como capnógrafo (MDCAP) e está sendo convertido em
**calorímetro indireto de beira de leito**. O alvo de hardware mudou de
**STM32H743** para **STM32U5G9** (Cortex-M33 a 160 MHz, GPU NeoChrom).

**A DK2 do U5 ainda não chegou.** Todo o trabalho atual acontece no simulador
Qt, que roda em PC e é a única forma de ver e validar as telas hoje.

O H743 **não é mais alvo de gravação**, mas continua sendo compilado como rede
de segurança: `arm-none-eabi-gcc -fsyntax-only` já pegou pelo menos um erro que
o simulador aceitou como aviso.

### Prazo

Entrega de **tudo até 30/09/2026** (bônus de R$ 3.000 atrelado). O cronograma
original ia até dezembro; foi comprimido.

---

## 2. Como rodar

### Simulador

Abra `Capnografo/MDCAP_FW/QtLvgl/QtLvgl.pro` no Qt Creator (Qt 6.11.1, MinGW).

**Navegação no simulador:**

- **PageDown / PageUp** percorrem todas as 15 telas em ciclo. **Use isto** — a
  maioria dos teclados para no F12 e as telas de 13 em diante ficariam
  inalcançáveis pelas teclas F.
- **F1–F15** abrem direto, para quem tem as teclas. O número da tecla é o mesmo
  do prefixo do PNG que a captura gera.

O nome da tela aparece no console do Qt Creator a cada troca.

| | | | |
|---|---|---|---|
| 1 monitor (antiga) | 2 menu | 3 home | 4 configurações (antiga) |
| 5 geral | 6 alarmes | 7 paciente (antiga) | 8 sensor CO2 |
| 9 sensor SpO2 | **10 calorímetro Ventilador** | **11 calorímetro Espontâneo** | **12 paciente e modo** |
| **13 calibração** | **14 exames salvos** | **15 configurações** | |

As telas em negrito são as novas do calorímetro.

### Percorrer o aparelho inteiro

Com **PageDown** até a tela 12 (paciente e modo), dá para fazer o fluxo completo:

1. Preencher os campos — **toque num campo e o teclado sobe**
2. Escolher o modo → **Continuar**
3. A calibração roda sozinha; em ~5 s os três sensores passam
4. **Iniciar teste** → monitoramento
5. **Iniciar gravação** → o estado muda para "Coletando dados"
6. **Marcador de evento** marca a próxima amostra
7. **Salvar / Finalizar teste** → cai na lista de exames
8. Selecionar o exame → **Exportar CSV**

> ⚠️ **Este percurso nunca foi testado por uso, só por leitura de código.** As
> telas compilam e desenham, e cada ligação foi verificada no fonte, mas
> ninguém apertou os botões em sequência. Espere encontrar defeitos de
> interação — teclado cobrindo botão, foco que não sai do campo, transição que
> pisca. Rodar isso é a primeira coisa a fazer numa sessão nova.

### Captura de telas (suíte de regressão visual)

```bash
MDCAP_SHOTS=C:/dev/shots ./QtLvgl.exe
```

Percorre as 15 telas, salva cada framebuffer em PNG 800×480 e encerra com
código 0. **Se travar, para antes da 15 e morre por timeout** — é um teste
binário rápido.

Foi assim que a migração LVGL 9.2.2 → 9.5.0 foi validada em minutos: capturar
antes, migrar, capturar depois, comparar pixel a pixel.

### Exercitar armazenamento e CSV

```bash
MDCAP_EXAMS=C:/dev/exames MDCAP_EXAM_CSV=C:/dev/out/exame.csv ./QtLvgl.exe
```

Grava um exame de 180 amostras, lista e exporta o CSV.

### Armadilha recorrente

Se o link falhar com "Permission denied" ou erro de `collect2`, **há uma
instância do simulador rodando** travando o `.exe`. Feche antes de recompilar.

---

## 3. O que está pronto

| Item da proposta | Estado |
|---|---|
| SW01 simulador LVGL + Qt | ✅ funcionando, com captura automática |
| SW02 cadastro de paciente | ✅ tela + campos ligados ao modelo |
| SW03 calibração | ✅ tela + estados por sensor; **sem sensor real** |
| SW04 monitoramento | ✅ dois modos, tendências, variabilidade, substratos |
| SW05 configurações | ✅ `calSettings.c` — intervalo de amostra/média, brilho, volume |
| SW06 serviço | 🟡 a tela de exames cobre parte |
| FW01 integrar telas | ✅ navegação central com transição |
| FW04 armazenamento | ✅ formato binário versionado |
| FW05 exportação CSV | ✅ pt-BR, testado ponta a ponta |
| FW07 aplicação principal | ✅ máquina de estados do exame |
| FW02 energia | 🟡 `powerManager.cpp` herdado do MDCAP (BQ24295 + BQ27441) |
| FW03 alarmes | ⬜ existe o do capnógrafo; falta o do calorímetro |
| FW06 comunicação sensores | ⬜ **bloqueado** — protocolo do MAG4 |

**O aparelho pode ser percorrido inteiro no simulador**: cadastra → calibra →
monitora → grava → finaliza → lista → exporta CSV. Sem hardware.

---

## 4. Decisões tomadas e por quê

### LVGL, não TouchGFX

A proposta (SW01) especifica "simulador com LVGL e Qt" e o cronograma nomeia
"Dev. de telas em simulador (Qt)". Trocar descaracterizaria o contratado.

Fica em aberto experimentar TouchGFX **depois de setembro**, para comparação.

### LVGL 9.5.0

Migrado de 9.2.2 porque só a partir da 9.3 existe o backend NemaGFX para a GPU
do U5. Compilou de primeira; o contrato dos callbacks de fonte não mudou, então
o motor TrueType próprio sobreviveu.

`LV_NEMA_HAL_STM32` é opção de primeira classe — o HAL da ST já vem pronto. Para
ligar no U5, são três linhas comentadas no `lv_conf.h`.

### Ícones em bitmap A8, não vetor em execução

`lv_draw_sw_vector()` aloca um canvas ARGB8888 de **tela inteira** (1,46 MB)
para desenhar qualquer vetor, mesmo um ícone de 18 px. No U5G9 isso não cabe
junto com dois framebuffers.

Os SVGs Lucide de origem estão em `C:/dev/icons/` com o script de conversão.
Em A8 cada ícone custa 324 bytes, e a cor vem do estilo (recolorível).

### Cor comunica estado, nunca identidade

A tela antiga dava uma cor por parâmetro — VCO2 sempre vermelho. Isso queima o
sinal de alarme. Agora todos os valores são texto primário; vermelho e âmbar
ficam reservados a fora-de-faixa e falha.

### Binário para guardar, CSV para exportar

CSV em pt-BR: separador `;` e vírgula decimal, porque é num Excel em português
que o médico vai abrir.

---

## 5. Memória do U5G9 (verificado no datasheet)

**3.008 KB de SRAM contígua**, de `0x2000_0000` a `0x202F_0000`, sem lacuna:

| Banco | Base | Tamanho |
|---|---|---|
| SRAM1 | `0x2000_0000` | 768 KB |
| SRAM2 | `0x200C_0000` | 64 KB |
| SRAM3 | `0x200D_0000` | 832 KB |
| SRAM5 | `0x201A_0000` | 832 KB |
| SRAM6 | `0x2027_0000` | 512 KB |

O SRAM4 (16 KB) é do domínio SmartRun, fora dessa faixa.

**Orçamento:** dois framebuffers 800×480 RGB565 = 1.500 KB. Sobram ~1.500 KB
para heap do LVGL, pilha e aplicação. `LV_MEM_SIZE` está em 1 MB.

Isso também significa que o `TREND_POINTS 60` e as tendências reduzidas de 1440
para 360 pontos no `monitor.c` **podem voltar a crescer** — foram cortadas por
pressão de memória no H7, restrição que não existe mais.

---

## 6. Perguntas em aberto (dependem de terceiros)

### Para o Ricardo (hardware)

1. **O MAG4 entrega valores calculados ou dados brutos?** Se bruto, alguém
   precisa fazer detecção de ciclo respiratório, integração de fluxo, correção
   de Haldane e equação de Weir — **isso não existe no código e não cabe nas
   24 HH de "Desenvolvimento da aplicação"**. Argumento: deveria ficar no
   Nordic, que está junto dos sensores.
2. **RS-232 direto entre Nordic e U5, sem FTDI.** O FTDI era para falar com PC;
   entre dois MCUs seria UART→USB→UART. E o driver host de FTDI não existe na
   biblioteca da ST, seria trabalho de risco. Também libera o único controlador
   USB OTG para o pendrive.
3. **Memória externa: escolha por robustez, não capacidade.** Um exame de 60 min
   ocupa 8 KB; 2 Mbit guardam mais de 200 exames. SD/eMMC permite reusar o mesmo
   FatFS do pendrive.
4. **Isolamento galvânico** na linha serial entre os módulos (IEC 60601-1).

### Para a equipe clínica

5. **As colunas do CSV servem?** Há um arquivo real gerado para mostrar.
6. **Taxa de amostragem de 10 s está boa?**
7. **Faixas de alarme** — a planilha `ERU_Minimas_Calorimetro_UTI.xlsx` nunca
   chegou. Sem ela não dá para definir limiares clínicos.

### Para a qualidade

8. **Norma de alarmes** (IEC 60601-1-8?) — prioridades e sinalização.
9. **LVGL como SOUP** sob IEC 62304 — justificativa e versão congelada.

---

## 7. Pendências técnicas conhecidas

- **Strings sem tradução**: as telas novas não passaram pela tabela `TR()`.
- **"% do predito" mostra "--"**: Harris-Benedict precisa de idade, e o cadastro
  só guarda data de nascimento sem calculá-la.
- **Nenhuma tela foi testada por uso.** Tudo foi verificado por compilacao,
  captura de imagem e leitura de codigo. Defeitos de interacao (foco, ordem de
  toque, teclado sobrepondo botao) ainda nao foram procurados.
- **A tela de exames lista no maximo 6 exames** e nao tem rolagem nem
  paginacao. Passa disso, os mais antigos ficam invisiveis.
- **O botao Voltar da monitoracao nao existe** — nao ha como sair dela a nao
  ser finalizando ou abortando o exame.
- **Duas versões da tela de monitoramento**: `calorimeter.c` (nova) e
  TAB_11/TAB_12 do `monitor.c` (anteriores, também estilo Q-nRG). **Decisão de
  consolidação em aberto** — manter as duas é dívida.
- **"Março" aparece como "Marco"**: a cedilha se perde. Suspeita de recorte pelo
  `base_line = 3` do `lv_font_tt_14`, não confirmado.
- **Copy contraditória na tela de alarmes**: "Alarme ligado" com "Nenhum som
  será emitido".
- **Recuperação de queda de energia**: se faltar energia durante um exame, o
  cabeçalho fica com `sampleCount = 0`. Deduzir a contagem pelo tamanho do
  arquivo é trabalho pendente.

---

## 8. Mapa dos arquivos novos

```
Core/Application/App/
  examStore.c/h      formato binário do exame + geração de CSV
  examFlow.c/h       máquina de estados (IDLE→SETUP→...→FINISHED)
  gui/
    mdiTheme.h       paleta e medidas (valores exatos em RGB565)
    guiNav.c/h       navegação central com transição de 180 ms
    lucide.c/h       ícones A8 gerados dos SVGs Lucide
    calorimeter.c/h  monitoramento, dois modos
    testFlow.c/h     paciente/modo e calibração
    examList.c/h     exames salvos e exportação

QtLvgl/
  examStore_sim.cpp  backend de armazenamento no disco do PC
  sim_stubs.cpp      substitui powerManager e gera dados de demonstração
```

Trocar o `examBackend_t` é tudo que separa o simulador do equipamento.
