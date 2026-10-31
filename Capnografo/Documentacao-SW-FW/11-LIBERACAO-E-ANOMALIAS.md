# 11 — Liberação e anomalias conhecidas

| | |
|---|---|
| **Documento** | DOC-SW-11, Registro de liberação de software |
| **Cláusula** | IEC 62304 §5.8 (liberação: verificação completa, anomalias residuais, versão documentada, como foi construído, arquivamento) |
| **Situação** | o simulador tem uma liberação registrada. **O firmware não tem liberação** |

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

## 2. Firmware HM_BL (não liberado)

| Campo | Valor |
|---|---|
| Estado | **não liberado**. É um demonstrador de interface |
| Build oficial | CubeIDE (`.cproject`), configuração Debug com `DEMO=1`; a configuração de produção (`DEMO=0`) não existe ainda |
| Último build verificado | árvore de 14/10/2026, tarde (commit seguinte ao `8cec9c6`), **pelo Makefile**: 505.708 B de código, `DEMO=1`. O build do CubeIDE não foi refeito |
| Constante de versão | `HM_BL_VERSION "1.0.0"`, nunca mudada |
| Gravado na placa | não, desde as telas novas e as correções de 24/09 |

**O que impede uma liberação do firmware** (§5.8.1 pede verificação completa e
anomalias residuais avaliadas):
1. nenhuma verificação no alvo com as telas atuais;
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
9. os achados abertos da auditoria de 30/10: dez dos 58 corrigidos em 31/10,
   e o AUD-CORE-APP-004, alto, segue aberto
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
