# 11 — Liberação e anomalias conhecidas

| | |
|---|---|
| **Documento** | DOC-SW-11, Registro de liberação de software |
| **Cláusula** | IEC 62304 §5.8 (liberação: verificação completa, anomalias residuais, versão documentada, como foi construído, arquivamento) |
| **Situação** | o simulador tem uma liberação para apresentação (1.0.13) e três pacotes para médicos (1.0.14, 1.0.15 e, desde 25/11/2026, 1.0.16). **O firmware não tem liberação**. Posto em dia em 02/12/2026 |

## 1. Simulador 1.0.13 (liberado para apresentação)

| Campo | Valor |
|---|---|
| Uso pretendido | apresentação do produto num painel de toque Advantech. **Não é dispositivo médico e não mede nada** |
| Pacote | `MetabolixM1_simulador_v1.0.13.zip`, 15.923.037 bytes, 27 arquivos |
| SHA-1 do pacote | `795c239b8b06d060a31c17d78cdf98773d2c27dd` |
| Executável | `MetabolixM1.exe`, SHA-1 `0ff26847…` |
| Construído de | commit `1807cff`, árvore limpa, build release; tag `v1.0.13` |
| Aprovado por | RT, em 22/09/2026 |
| Verificação | na cópia extraída pelo Explorer, sem Qt no PATH: bateria 913/0; toque real em 7 modos (1 checagem intermitente no `--saida`, 12/12 em duas repetições); `auditoria-quiosque.ps1` 24/24 |
| Auditoria independente | agente sem contexto: **GO com condições**, nenhum bloqueador |
| Arquivado em | `C:\dev\` e na pasta de envio `C:\dev\enviar-grupo-v1.0.13\` |

**Anomalias conhecidas na liberação, com a condição de uso:**

| Anomalia | Condição dada ao operador |
|---|---|
| O exame de demonstração não tem FR; com os limites sugeridos, o alarme de FR baixa tocaria sem parar | não tocar em "Carregar sugeridos"; o máximo de FR vem ligado de fábrica em 35 e pode ficar |
| Duas cópias do simulador se alguém tocar durante os 8 s de espera do arranque | não tocar em nada no reinício (corrigido depois, em 03/12/2026, fora deste pacote: a espera vem antes da conferência; PEN-122) |
| Teclas F e PageUp/PageDown mexem no exame | não usar essas teclas (corrigido depois, em 24/09, fora deste pacote) |
| O app não reabre se cair | reabrir pelo `iniciar_quiosque.bat` e mandar o `lv_assert.txt` (depois, em 03/12/2026, fora deste pacote: aberto pelo atalho da Inicialização, o `.bat` reabre o app que caiu; fechado pelo X, não; PEN-122, sem conferência no painel ainda) |
| Texto de alarme por baixo do "i" e do sino | cosmético, aceito |

## 1.2 Simulador 1.0.14 (para um médico, 27 e 28/10/2026)

| Campo | Valor |
|---|---|
| Uso pretendido | um médico interessado no aparelho de beira de leito experimenta a interface no próprio computador. **Não é dispositivo médico e não mede nada**; a folha pede para não digitar nome de paciente real |
| Pacote | `MetabolixM1_simulador_v1.0.14.zip`, 16.010.512 bytes, 22 arquivos (refeito em 28/10 com a D-20) |
| SHA-1 do pacote | `4beb541c36634605001363da95c5626da42451a2` (o de 27/10, sem o PROT, `54e505fc…`, ficou em `D:\arquivo-capnografo\pacotes`) |
| Executável | `MetabolixM1.exe`, 1.793.024 bytes, SHA-1 `ef984d56…` |
| Construído de | cópia da árvore igual ao commit `0765b93` (conferida com `diff -r`), build release; **sem tag** (`v1.0.14` espera o OK do RT) |
| Aprovado por | pedido do RT em 27/10/2026; enviado por ele |
| Verificação | na cópia extraída pelo Explorador, `PATH` só do Windows: bateria 1310/0 com os nomes da referência; 41 capturas iguais fora o relógio; toque real 6 de 6 em cada modo; `--saida` INVÁLIDO (sem mouse ligado), 12 de 12 no ZIP de 27/10 |
| Arquivado em | `C:\dev\` |

**Anomalias conhecidas:** as da 1.0.13 que seguiam no código, e as constantes do
PROT ainda não conferidas (escritas na folha). Os achados das auditorias de
30/10 em diante não estavam avaliados quando o pacote saiu.

## 1.3 Simulador 1.0.15 (para um médico, 24/11/2026)

| Campo | Valor |
|---|---|
| Uso pretendido | o mesmo da 1.0.14. **Não é dispositivo médico e não mede nada** |
| Pacote | `MetabolixM1_simulador_v1.0.15.zip`, 16.074.305 bytes, 22 arquivos |
| SHA-1 do pacote | `7f75c9ff83a9331956bd81146a7eb540c7b7aa6a` (o com o texto curto, `f30a5777…`, ficou em `D:\arquivo-capnografo\pacotes`) |
| Executável | `MetabolixM1.exe`, 1.942.528 bytes, SHA-1 `347670e5…` |
| Construído de | `git archive` do `main` `1ea84e7`, build release; folha `LEIA-PRIMEIRO.txt` do `a6463bc`; **sem tag** |
| Aprovado por | pedido do RT em 24/11/2026 |
| Verificação | na cópia extraída pelo Explorador, `PATH` só do Windows e pasta de exames vazia: bateria 1498/0 com os nomes da revisão de 18/11; 42 capturas, 13 mudadas e olhadas (só data e relógio); sem `lv_assert.txt`. **Não testado com janela nem com toque real** |
| Arquivado em | `C:\dev\` |

**Anomalias conhecidas:** os achados abertos das revisões de 24/11/2026
(`D:\arquivo-capnografo\revisoes-2026-11-24`) valem para este pacote. Os que o
médico pode ver: os limites de VO2, VCO2, RQ e EE vêm desligados de fábrica e
nada na tela diz isso (C-A1, decisão do RT); sem histerese, um valor no limite
liga e desliga o alarme (C-M2); um exame com o cabeçalho danificado sumia da
lista (B-1 e B-2, corrigido depois, no `main`, fora deste pacote).

Em 25/11/2026 saiu também `C:\dev\MetabolixM1_simulador_v1.0.15-com-manual.zip`:
o mesmo programa 1.0.15, com o manual do usuário em PDF e um bloco no
`LEIA-PRIMEIRO.txt`; o ZIP acima ficou intacto (ESTADO, 25/11/2026, tarde).

## 1.4 Simulador 1.0.16 (25/11/2026)

Registrado aqui em 02/12/2026, a partir do `ESTADO_DO_PROJETO.md` de 25/11 (fim
da noite); o tamanho e o SHA-1 do pacote foram conferidos no disco em
02/12/2026.

| Campo | Valor |
|---|---|
| Uso pretendido | o mesmo da 1.0.14. **Não é dispositivo médico e não mede nada** |
| Pacote | `MetabolixM1_simulador_v1.0.16.zip`, 16.828.497 bytes, 23 arquivos |
| SHA-1 do pacote | `be5d6840b906f6eea7de4bb695483df34e668ce1` |
| Executável | `MetabolixM1.exe`, 1.971.712 bytes, SHA-1 `fbac3696…` |
| Construído de | `git archive` do `main` `3b2148b`, build release; **sem tag** |
| Aprovado por | pedido do RT em 25/11/2026, depois de achar o tema que não gravava. A quem foi entregue não está registrado (pergunta D-09, DOC-SW-10 §3.1) |
| Verificação | montagem `monta_pacote_1016.py` e auditoria `audita_pacote_1016.py`: extraído pelo Explorador, 23 de 23 idênticos; diferem da 1.0.15 `-com-manual` só o exe e o `LEIA-PRIMEIRO.txt`. Na cópia extraída, `PATH` só do Windows e pasta vazia: bateria 1547/0, nomes iguais aos da referência; sem `lv_assert.txt`; 43 capturas, 7 mudadas e olhadas. **Não testado com janela nem com toque real** |
| Arquivado em | `C:\dev\` |

**Anomalias conhecidas:** as da 1.0.15 que seguem no código. O pacote é anterior
ao protocolo do MAG (26/11), à espera do zeramento, às correções da tela de data
e hora e do "Repetir" recusado (01/12) e às de 02/12 (janela dos gráficos,
"sem data" na busca): nada disso está nele. O tema escolhido continua valendo só
ao reabrir, por decisão do RT.

## 2. Firmware HM_BL (não liberado)

| Campo | Valor |
|---|---|
| Estado | **não liberado**. É um demonstrador de interface |
| Build oficial | CubeIDE (`.cproject`), configuração Debug com `DEMO=1`; a configuração de produção (`DEMO=0`) não existe ainda |
| Último build verificado | ~~`a039fdc`, 24/11/2026, **pelo Makefile**: 530.964 B de código com `DEMO=1` e 528.764 B com `DEMO=0`, os 7 avisos de sempre.~~ Em 02/12/2026, **pelo Makefile**, a árvore das mudanças de 02/12 que entraram no `c2505d7` (pilha de 16 KB): três firmwares com os 7 avisos de sempre, em `D:\arquivo-capnografo\bancada-12\pend0212\`: `DEMO=1` 535.296 B de código (`D1-U0`), `DEMO=0` 535.096 B (`D0-U0`) e `DEMO=0 MAG_USB=1` 528.576 B (`D0-U1`). Nenhum deles foi gravado no kit. O build do CubeIDE não foi refeito |
| Constante de versão | `HM_BL_VERSION "1.0.0"`, nunca mudada |
| Gravado na placa | sim, no kit, várias vezes desde 10/11/2026 (bancadas 1 a 8, `D:\arquivo-capnografo\bancada-*`). O último `main` gravado é o do `9c4291e` (18/11, bancada 7: o `main` daquele dia compila byte a byte o que ficou no kit); a abertura `0696043` foi vista só no build da sonda (bancada 8). ~~Do `87bc6e0` em diante, nada foi gravado~~. Posto em dia em 02/12/2026: depois disso o kit recebeu o `458ce35` e o `e9434ae` (bancada 9, 24 e 25/11), o `main` `a5e5b80` pintado para medir a pilha (bancada 10, 26/11) e, na bancada 11, os builds com o MAG emulado (30/11 e 01/12); o último gravado é o `da254415…` (`bancada-11\fix12\`, as correções de 01/12 à noite que entraram no `a4fbea6`). As mudanças de 02/12 não foram gravadas |

**O que impede uma liberação do firmware** (§5.8.1 pede verificação completa e
anomalias residuais avaliadas):
1. no alvo, só desempenho, paradas visíveis, brilho e gesto foram vistos (bancadas de 10 a 18/11);
   nenhuma das decisões de 18/11 nem das correções de 24/11 foi gravada;
   (em 02/12/2026: desde então foram gravadas e vistas no kit as correções de
   24/11 e partes das de 25/11 a 01/12, nas bancadas 9 a 11, inclusive com o
   MAG emulado; as de 02/12 não);
2. nenhuma medida real (sem parser do MAG); (em 02/12/2026: a recepção do
   protocolo B01.40 existe desde 26/11, mas está parcial e nunca rodou com o
   MAG real, R-7);
3. sem watchdog nem alarme sonoro;
4. armazenamento só em RAM;
5. classe de segurança não atribuída e análise de risco sem severidades;
6. decisões D-6 a D-8 pendentes (limiares clínicos de alarme; condição do gás e
   formato dos quadros do MAG4; validade da calibração). D-1 a D-5 e D-9 a D-20 estão
   decididas e implementadas no simulador, com uma ressalva: as curvas da D-9
   não ficam na monitoração (auditoria de 30/10, AUD-CORE-APP-035);
7. não existe a configuração de produção (`DEMO=0`) no build oficial, ~~e com
   `DEMO=0` o firmware não tem sensor nem armazenamento~~; desde 26/11/2026
   (`b440bbf`) o `DEMO=0` do Makefile instala o sensor do MAG e a memória em
   RAM (`produtoInstallBackends()`), conferido no código em 02/12/2026;
8. risco de conformidade legal das bibliotecas LGPL (DOC-SW-06 §1.1);
9. os achados abertos da auditoria de 30/10: 27 dos 58 corrigidos em 31/10,
   e as decisões do RT de 18/11 fecharam, no simulador, os itens 008 a 012, 016
   e 029; o AUD-CORE-APP-004, alto, segue aberto
   (`HM_BL/Docs/AUDITORIA-CORE-APP-2026-10-30.md`).

## 3. Modelo para as próximas liberações

| Campo | O que registrar |
|---|---|
| Identificação | versão, commit, tag, SHA-1 do binário e do pacote |
| Como foi construído | ferramentas e versões (DOC-SW-06 §3), variáveis do `make` |
| Verificação | resultado de cada instrumento do DOC-SW-08, na cópia que vai ser entregue |
| Anomalias residuais | lista, com a avaliação de risco de cada uma (DOC-SW-07) |
| Aprovação | quem, quando |
| Arquivamento | onde fica o pacote e por quanto tempo |
