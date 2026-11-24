# 11 — Liberação e anomalias conhecidas

| | |
|---|---|
| **Documento** | DOC-SW-11, Registro de liberação de software |
| **Cláusula** | IEC 62304 §5.8 (liberação: verificação completa, anomalias residuais, versão documentada, como foi construído, arquivamento) |
| **Situação** | o simulador tem uma liberação para apresentação (1.0.13) e dois pacotes para médicos (1.0.14 e 1.0.15). **O firmware não tem liberação** |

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
| Duas cópias do simulador se alguém tocar durante os 8 s de espera do arranque | não tocar em nada no reinício |
| Teclas F e PageUp/PageDown mexem no exame | não usar essas teclas (corrigido depois, em 24/09, fora deste pacote) |
| O app não reabre se cair | reabrir pelo `iniciar_quiosque.bat` e mandar o `lv_assert.txt` |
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

## 2. Firmware HM_BL (não liberado)

| Campo | Valor |
|---|---|
| Estado | **não liberado**. É um demonstrador de interface |
| Build oficial | CubeIDE (`.cproject`), configuração Debug com `DEMO=1`; a configuração de produção (`DEMO=0`) não existe ainda |
| Último build verificado | `a039fdc`, 24/11/2026, **pelo Makefile**: 530.964 B de código com `DEMO=1` e 528.764 B com `DEMO=0`, os 7 avisos de sempre. O build do CubeIDE não foi refeito |
| Constante de versão | `HM_BL_VERSION "1.0.0"`, nunca mudada |
| Gravado na placa | sim, no kit, várias vezes desde 10/11/2026 (bancadas 1 a 8, `D:\arquivo-capnografo\bancada-*`). O último `main` gravado é o do `9c4291e` (18/11, bancada 7: o `main` daquele dia compila byte a byte o que ficou no kit); a abertura `0696043` foi vista só no build da sonda (bancada 8). Do `87bc6e0` em diante, nada foi gravado |

**O que impede uma liberação do firmware** (§5.8.1 pede verificação completa e
anomalias residuais avaliadas):
1. no alvo, só desempenho, paradas visíveis, brilho e gesto foram vistos (bancadas de 10 a 18/11);
   nenhuma das decisões de 18/11 nem das correções de 24/11 foi gravada;
2. nenhuma medida real (sem parser do MAG);
3. sem watchdog nem alarme sonoro;
4. armazenamento só em RAM;
5. classe de segurança não atribuída e análise de risco sem severidades;
6. decisões D-6 a D-8 pendentes (limiares clínicos de alarme; condição do gás e
   formato dos quadros do MAG4; validade da calibração). D-1 a D-5 e D-9 a D-20 estão
   decididas e implementadas no simulador, com uma ressalva: as curvas da D-9
   não ficam na monitoração (auditoria de 30/10, AUD-CORE-APP-035);
7. não existe a configuração de produção (`DEMO=0`) no build oficial, e com
   `DEMO=0` o firmware não tem sensor nem armazenamento;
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
