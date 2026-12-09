# 01 — Plano de desenvolvimento de software

| | |
|---|---|
| **Documento** | DOC-SW-01, Plano de desenvolvimento de software |
| **Cláusula** | IEC 62304 §5.1 (plano), §4.1 (sistema de gestão da qualidade), §4.2 (gerenciamento de risco) |
| **Situação** | descreve **como o trabalho foi e é feito**, para ser revisado e aprovado pela qualidade. Onde o processo ainda não atende à norma, está dito |

## 1. Escopo

Software e firmware da IHM do Metabolix M1:
- o **firmware HM_BL** para o STM32U5G9 (hoje no kit STM32U5G9J-DK2);
- o **simulador Qt**, que compila a mesma aplicação e é o banco de ensaio.

Fora do escopo: o firmware do módulo analisador (MAG4), que é do fornecedor; o
hardware da placa; o software do PC.

## 2. Papéis

| Papel | Quem | Responsabilidade |
|---|---|---|
| Responsável técnico (RT) | Thiago Braga Saraiva | decide requisitos técnicos, aprova mudanças, libera versões |
| Revisão clínica e de produto | a preencher com nome e registro (hoje, o pai do RT) | revisa telas e regras clínicas; fornece exames de referência |
| Design de interface | William; aprovação de Paulo | desenhos das telas |
| Bancada e gravação | Ricardo; instalação por Vítor | grava e observa o firmware no kit; instala o simulador no painel de apresentação |
| Desenvolvimento assistido | Claude (Anthropic), sob direção do RT | escreve código, testes e documentos; toda entrega passa pelo RT |
| Revisão independente | agentes de IA **sem o contexto** do projeto, pedidos pelo RT | revisão adversária de código e de pacotes |

> **Para o auditor:** as "revisões independentes" das quais há registro de
> autoria (26/08, 22/09, 23/09 e 24/09) foram feitas por **agentes de IA em
> sessões sem memória do trabalho revisado**, e não por pessoas. As auditorias
> de 06/09 e de 10/09, e as revisões citadas no código e no relatório (11/08,
> 27/08 e 28/08), não têm autoria registrada. Elas acharam defeitos reais, e cada
> achado usado foi conferido no código à parte. Mas **não substituem a revisão
> por pessoa qualificada** que o sistema de qualidade da empresa exigir.

## 3. Modelo de ciclo de vida

Incremental. Cada incremento é: pedido ou achado → mudança pequena → caso de
teste visto falhar sem a correção → bateria completa → registro. As versões do
simulador (1.0.0 a 1.0.13) marcam os incrementos entregues para apresentação. O
firmware ainda não teve versão liberada (`HM_BL_VERSION` continua `"1.0.0"`).

## 4. Normas de referência

| Norma | Uso |
|---|---|
| IEC 62304 | ciclo de vida do software (este conjunto de documentos) |
| ISO 14971 | gerenciamento de risco (entrada técnica no DOC-SW-07) |
| IEC 60601-1-8 | sistema de alarmes (requisitos RS-ALM) |
| IEC 62366-1 | usabilidade (citada nos achados de uso, como o abortar de um toque) |
| IEC 60601-1 | a segurança elétrica e mecânica é da placa; mas a cláusula 14 (sistemas eletromédicos programáveis, PEMS) é também deste conjunto: pede o desempenho essencial definido (4.3), a validação do PEMS sob responsável independente da equipe de projeto (14.11) e remete o software à IEC 62304. Nada disso está escrito ainda (§11.1) |
| ISO 80601-2-55 | monitor de gases respiratórios: provavelmente se aplica, porque o M1 mede e alarma FiO2 e CO2. Não avaliada |
| ISO 13485 e RDC 665/2022 | o sistema de gestão da qualidade que a IEC 62304 pressupõe (§4.1). Não é deste conjunto, e ainda não existe |

## 5. Entregáveis de software

| Documento | Onde |
|---|---|
| DOC-SW-00 a DOC-SW-13 | `Capnografo/Documentacao-SW-FW/` |
| Relatório de SW e FW (entregável da proposta) | `Capnografo/RELATORIO_SW_FW.md` |
| Estado do projeto, histórico e decisões | `Capnografo/ESTADO_DO_PROJETO.md` |
| Revisões independentes, na íntegra | `Capnografo/HM_BL/Docs/REVISAO-*.md` |
| Especificação da interface com o MAG4 | `Capnografo/ESPEC_INTERFACE_MAG4.md` |
| Auditoria de cores e temas | `Capnografo/AUDITORIA_TEMAS.md` |
| Código, testes e ferramentas | `Capnografo/HM_BL`, `Capnografo/Simulador`, `Capnografo/tools` |

## 6. Estratégia de verificação

Descrita no DOC-SW-08. Em resumo:
- **toda correção ganha um caso de teste**, e o caso só é aceito se **falhar**
  com a correção desfeita (controle negativo, uma sabotagem por build);
- **depois de mexer na bateria**, a lista de nomes dos casos é comparada com a
  da rodada anterior, e não só o total;
- **toque real do Windows** e ferramentas de medida (cor, geometria, quiosque),
  cada uma com controle negativo próprio;
- **revisão independente** antes de cada marco.

**Limite:** tudo isso roda no simulador. O comportamento no alvo (vídeo, GPU,
interrupções, falhas) só se prova na placa, e quase nada foi provado lá
(DOC-SW-08 §4).

## 7. Gerência de configuração

Descrita no DOC-SW-09. Git, branch `main`, tags nos marcos, pacotes com SHA-1.

## 8. Resolução de problemas

Descrita no DOC-SW-10. Cada achado ganha registro no `ESTADO_DO_PROJETO.md`,
com data, causa, correção e como foi verificado; os abertos formam o backlog em
fases.

## 9. Integração com o gerenciamento de risco

- **A partir de 25/09/2026**, toda mudança que mexe em **alarme, cálculo ou
  formato gravado** é registrada no DOC-SW-07 §3 antes de ser liberada. Antes
  disso não era: as mudanças de 22/09 entraram no pacote 1.0.13 sem registro
  formal, e o registro das anteriores foi reconstituído (DOC-SW-07 §3.2).
- **Decisão clínica não é tomada no código.** Onde o código precisou de um
  número (faixas, limiares, validade), ele está marcado como provisório e listado
  como decisão pendente (DOC-SW-03 §8).

## 10. Regras de trabalho em vigor

- ~~`mag_uart.*` e `demo_backends.*` só mudam com autorização expressa do RT.~~
  Regra retirada pelo RT em 13/11/2026: não há mais arquivo protegido
  (DOC-SW-09, regra 4). Anotado aqui em 02/12/2026.
- Mudanças que podem reiniciar ou travar o arranque (watchdog, relógio, MPU,
  interrupção) só com a placa ligada ao depurador e a bancada ativa.
- Conferir a branch antes de cada commit.
- Nada de pasta de teste na raiz do `C:\`; testes em pasta temporária ou no
  `D:\`, apagada ao terminar.

## 11. Onde o processo ainda não atende à IEC 62304

| Ponto | Situação |
|---|---|
| Aprovação formal de documentos | não há assinaturas nem controle de revisão de documento além do git |
| Revisão de código por pessoa | as revisões registradas são de agentes de IA (§2) |
| Teste de unidade isolado | a bateria é de integração no simulador; não há ferramenta de teste de unidade. A cobertura da bateria é medida desde 25/11/2026 (§11.1) |
| Padrão de codificação e análise estática | **MISRA C:2025, adotado pelo RT em 08/12/2026 (DOC-SW-16)** no código próprio em C, com plano de verificação regra a regra (Anexo A do DOC-SW-16) e portões no `make` (`-Werror` no código próprio) e em `tools/misra-busca.py`; conformidade ainda não declarada (DOC-SW-16 §5: falta o texto normativo, os desvios e baixar os achados Required). ~~padrão nenhum adotado~~. Desde 02/12/2026 há ferramenta: cppcheck 2.19.1, com linha de base fora do repositório (`D:\arquivo-capnografo\cppcheck\misra-2025\base-produto`, refeita em 08/12 no `cd47759`); ~~a adoção do MISRA segue sem decisão (§11.1)~~. Desde 07/12/2026 o `make` liga cinco avisos do GCC que cobrem regras MISRA (5.3, 16.3, 16.4, 18.8 e 20.9) no código próprio, e os protótipos que faltavam foram escritos: a regra 8.2 ficou cumprida, e a 8.4 segue com achados abertos na linha de base; o build do CubeIDE não recebe esses avisos |
| IEC 60601-1, cláusula 14 | desempenho essencial e validação do PEMS não escritos (§4, §11.1) |
| Verificação no alvo | quase nenhuma |
| Classe de segurança | não atribuída (DOC-SW-02) |
| Registro de mudança com efeito sobre risco | vigente só desde 25/09/2026; o anterior foi reconstituído |
| Build de produção | o oficial é o do CubeIDE, mas ele só tem a configuração Debug com `DEMO=1`; a de produção não existe (DOC-SW-09 §3) |
| Justificativa do simulador como ambiente de teste | escrita em 25/09 (DOC-SW-08 §2.1), sem aprovação |
| Anomalias de SOUP | avaliadas em 14/10 para LVGL, stb_truetype, ST e newlib, e em 23/10 para a NemaGFX, pelo rastreador do LVGL, e as três bibliotecas Arduino (DOC-SW-06 §1.3) |
| Requisitos de origem | a proposta e a "Sugestão de telas" não estão no repositório; a planilha clínica nunca chegou |

### 11.1 Avaliação contra as exigências de classe C (16/10/2026, posta em dia em 23/10)

Pedida pelo Thiago em 16/10 ("como estamos sobre as normas"), sobre um texto
de referência que descrevia o que a classe C da IEC 62304 exige num STM32.

**Conclusão: hoje o M1 não passaria numa auditoria de classe C.** A
documentação existe no formato da norma (DOC-SW-00 a 13), e o controle de
risco do software está escrito e testado, mas só no simulador. Faltam quatro
coisas:
1. as decisões de fabricante: classe, severidade dos perigos, desempenho
   essencial;
2. o processo formal: aprovação de documentos, revisão por pessoa, sistema de
   gestão da qualidade;
3. a engenharia que a classe C costuma cobrar: padrão de codificação, análise
   estática, teste de unidade, watchdog, guarda de pilha;
4. a medida real: o MAG4 ainda não manda o formato dos dados, e o firmware
   continua sendo um demonstrador de tela. (Em 02/12/2026: o protocolo do MAG,
   B01.40, chegou em 26/11/2026 e a recepção foi feita, mas nada rodou com o
   MAG real; a memória segue em RAM.)

| Ponto | Onde estamos em 23/10 | |
|---|---|---|
| Classe | não atribuída. O DOC-SW-02 propõe tratar como C até a análise de risco. Poderia levar a B a indicação de uso dizer que o alarme de FiO2 do M1 é secundário ao do ventilador | ⚠️ decisão do RT |
| ISO 14971 | só a parte do software: 45 perigos com item, cadeia causal, controle e requisito (DOC-SW-07). Sem severidade, sem probabilidade, sem plano e sem arquivo de risco do produto | 🔴 |
| IEC 60601-1, cláusula 14 | desempenho essencial (4.3) e validação do PEMS (14.11) não escritos (§4) | 🔴 |
| Arquitetura e segregação | arquitetura documentada e conferida no código (DOC-SW-04). Não há segregação: uma imagem só, sem RTOS e sem MPU, com alarme, cálculo e tela no mesmo laço do LVGL. Sem segregação, todo o firmware fica na classe da parte mais grave | 🔴 assumido |
| Projeto detalhado (5.4) | o DOC-SW-05 descreve módulos, e não cada unidade | 🟡 |
| Padrão de codificação (5.1.4) | nenhum adotado. Só `-Wall -Wextra` no Makefile; o build do CubeIDE só tem `-Wall` | 🔴 |
| Memória dinâmica depois do arranque | não atende. O LVGL aloca no pool de 512 KiB a cada troca de texto, e trava em `while(1)` se o pool acabar (R-1). A `String` saiu do binário em 25/11/2026; o `malloc` da newlib continua no binário, referenciado pelo `snprintf` (`__ssputs_r`, `__submore`) e pelo `mktime` (`_tzset_unlocked_r`), conforme o mapa de ligação; medido no kit em 26/11/2026 (bancada 10), o `_sbrk` não foi chamado depois do percurso completo (DOC-SW-06 §1.3); ~~o `_sbrk` sem limite continua~~: desde 26/11/2026 o `_sbrk` é o de `HM_BL/Core/Src/syscalls.c` e recusa todo pedido, parando com a tela vermelha (`g_falta` 8). O pool do LVGL continua | 🔴 |
| Recursão e pilha | **analisadas em 25/11/2026** (`tools/pilha-pior-caso.py`, `HM_BL/Docs/PILHA-PIOR-CASO-2026-11-25.md`): limite composto de ~8,9 KB contra ~171 KB livres; 29 funções em recursão, do LVGL e do rasterizador; 422 chamadas por ponteiro sem destino conhecido. **Medida no kit em 26/11/2026** (bancada 10, K7, build pintado): 5.480 B no pior momento de um percurso completo, que é a montagem das telas no arranque. Falta a guarda: nem `MSPLIM`, nem MPU (P-20) | 🟡 |
| SOUP (7.1) | 14 componentes conferidos no binário, com os requisitos de cada um, e as anomalias publicadas avaliadas para todos, em 14 e 23/10 (DOC-SW-06 §1.3). Abertos: a correção `40a64b3` da NemaGFX e três possíveis defeitos de tela, para a bancada; um defeito latente no driver do carregador; a licença da NemaGFX; a LGPL ligada estaticamente | 🟡 |
| Teste de unidade com cobertura (5.5) | não há teste de unidade isolado. Há a bateria de integração no simulador (1.542 verificações em 25/11/2026; 1.713 em 02/12/2026), e cada caso só é aceito se falhar com a correção desfeita. **Desde 25/11/2026 a cobertura dela é medida** (`tools/sim-cobertura.sh`, `HM_BL/Docs/COBERTURA-BATERIA-2026-11-25.md`): 96,9 % das linhas e 79,2 % dos desvios de `Application/App` | 🟡 |
| Rastreabilidade | o ponto mais forte: gerada e conferida por script (`tools/gera-rastreabilidade.py`), perigo → requisito → código → caso → situação, para 81 requisitos em 23/10 (88 em 02/12/2026). Faltam o nível de unidade e o elo com o registro de cada rodada | 🟢/🟡 |
| Análise estática | ~~nenhuma ferramenta~~. Desde 02/12/2026, cppcheck 2.19.1 com o complemento MISRA, linha de base em `D:\arquivo-capnografo\cppcheck\LINHA-DE-BASE.md`: 36 avisos sem o MISRA (nenhum erro; 1 warning, conferido como falso positivo; 35 de estilo) e 3.909 avisos MISRA C:2012. Só uma configuração analisada (`DEMO=1`), e o MISRA sem o texto das regras. ~~Adotar o MISRA como padrão, e com quais desvios, é decisão do RT ainda não tomada.~~ Adotado o MISRA C:2025 em 08/12/2026 (DOC-SW-16); os desvios propostos (D-1 a D-5) esperam o RT. Linha de base refeita em 08/12 no `cd47759`, com `Application/Commons` e duas configurações: 3.823 achados MISRA no produto e 3.318 na demonstração. Avisos do compilador: `-Wshadow -Wswitch-default -Wimplicit-fallthrough -Wvla -Wundef` no código próprio desde 07/12/2026 (Makefile; medição em `D:\arquivo-capnografo\cppcheck\gcc-avisos\RESULTADO-2026-12-07.md`) | 🟡 |
| Watchdog | não há: é o R-1, vetado pelo RT até a placa estar no depurador. ~~Hoje uma falha grave pisca o LED com as interrupções desligadas (`Error_Handler`, `main.c:606`), e a tela segue mostrando a última imagem: congelada, mas parecendo viva (P-02)~~. Desde 17/11/2026 a falha grave pinta a tela de vermelho e pisca os LEDs (`Error_Handler` e `FaltaFatal`, provado no kit na bancada 6); continua sem reinício. Seguem congelando a tela sem aviso a IRQ sem tratador e o laço vivo preso (bancada 9, K8): resíduo do P-02 | 🔴 planejado |
| Injeção de falhas | no simulador: enlace caído, quadro recusado, bloco gravado com um byte trocado (CRC), gravação que falha (R16-13), reinício no meio do exame (R16-07), cabeçalho e amostras forjados no disco (R16-28). Na placa, nada. Não há CRC da memória de programa nem detecção de estouro de pilha, e a gravação no firmware ainda é em RAM | 🟡 |

**O que o texto de referência dizia e a norma não diz.**
- **MISRA não é exigido por norma.** Na classe C, a IEC 62304 pede que o plano
  declare padrões, métodos e ferramentas (5.1.4), e seguir o padrão escolhido é
  o critério usual de aceitação das unidades (5.5.3). O MISRA C:2012 é a escolha
  de mercado, com os desvios documentados.
- **Verificar unidades não é exclusivo da classe C.** A classe B já exige
  (5.5.2, 5.5.3 e 5.5.5); a C acrescenta critérios (5.5.4). A norma não fixa
  número de cobertura: 100 % de comando e de decisão é meta do fabricante,
  comum e defensável.
- **Nenhuma das três normas cita watchdog.** O que elas exigem é tratar na
  análise de risco o perigo "o software trava", e sem um vigia independente
  essa pergunta do auditor fica sem resposta. O M1 não tem válvula: o estado
  seguro dele é deixar claro que o monitor parou, e nunca uma tela congelada.
- **Sem segregação, nada é "rebaixado":** tudo sobe para a classe da parte mais
  grave.
- **O STM32CubeIDE não verifica MISRA.** O que ele tem de útil aqui é o Static
  Stack Analyzer, que dá o pior caso de pilha.
- **Faltavam normas na lista:** a IEC 60601-1-8 (alarmes), que já usamos; a ISO
  80601-2-55 (monitor de gases respiratórios); a IEC 62366-1 (usabilidade),
  sem arquivo ainda; e o sistema de gestão da qualidade que a IEC 62304
  pressupõe: ISO 13485 e, no Brasil, a RDC 665/2022 (§4).

**As duas perguntas do texto, com a recomendação de 16/10.** A decisão é do RT.
1. **Um processador ou dois?** O M1 já tem dois: o MAG4, do fornecedor, com os
   sensores, e o STM32U5G9, com tela, cálculo, alarmes e gravação. O problema
   está dentro do STM32, onde alarme e tela dividem o mesmo laço; isolar
   exigiria MPU ou TrustZone, ou um terceiro processador, e depois provar o
   isolamento. **Recomendação:** manter um processador, tratar tudo como classe
   C e investir no R-1, porque a tela congelada (P-02) precisa de um vigia
   independente de qualquer jeito.
2. **Ferramenta de teste de unidade?** Não há nenhuma. Para começar sem custo:
   Unity com CMock e Ceedling no PC, e gcov para a cobertura, primeiro nos
   arquivos que controlam perigo: `sensors.c`, `alarms.c`, `examFlow.c`, a
   janela de 5 min do estado estacionário (`gui/calorimeter.c`), `examStore.c`
   e `settingsStore.c`. A bateria atual continua como teste de integração e de
   sistema. Com ferramenta gratuita, validá-la fica por conta do fabricante
   (ISO 13485, 4.1.6), e isso vale também para o simulador e os scripts.

**O que dá para fazer sem a placa**, em ordem:
1. as decisões do RT, que destravam o resto: a classe (com a indicação de uso),
   as severidades e o desempenho essencial;
2. uma linha de base MISRA em `Application/App`, com o cppcheck e o complemento
   MISRA (gratuito, cobre parte das regras) ou uma ferramenta paga; dela sai o
   plano de desvios; (feita em 02/12/2026 com o cppcheck 2.19.1, em
   `Application/App` e `Core/Src`: 3.909 avisos MISRA, `D:\arquivo-capnografo\cppcheck\LINHA-DE-BASE.md`;
   ~~falta a decisão de adotar o MISRA e o plano de desvios~~; MISRA C:2025 adotado em 08/12/2026, plano de verificação e desvios propostos no DOC-SW-16);
3. teste de unidade com cobertura nos arquivos acima (a cobertura da bateria
   de integração já é medida desde 25/11/2026: é a linha de base);
4. ~~análise de pilha, para ter o pior caso e achar recursão~~: feita em
   25/11/2026 (`HM_BL/Docs/PILHA-PIOR-CASO-2026-11-25.md`) e medida no
   kit em 26/11/2026 (5.480 B);
5. memória dinâmica: ~~tirar a `String` do driver do carregador~~ (feito em
   25/11/2026; o `malloc` da newlib ficou, puxado pelo `snprintf` e pelo `mktime`), e escrever a justificativa do
   pool do LVGL: pico medido (~264 de 512 KB no kit, bancada 9), folga e o que
   acontece quando acaba, ligado ao R-1.

Ficam para a bancada o R-1, o `MSPLIM`, o CRC da imagem no arranque (o limite
do `_sbrk` foi feito em 26/11/2026: recusa todo pedido) e a gravação em memória não volátil. O desempenho essencial só se
verifica quando o MAG4 mandar dados.
