# Documentação de software e firmware — Metabolix M1

Conjunto de documentos do ciclo de vida de software, no formato que a
**IEC 62304** pede, para auditoria de software e firmware. Produto: Metabolix M1,
calorímetro indireto de beira de leito; firmware HM_BL para o STM32U5G9.

| | |
|---|---|
| **Base** | código no commit `c556901` da `main` (`github.com/thiagosaraiv4/MDCAP_FW`) |
| **Data** | 25/09/2026 |
| **Responsável técnico** | Thiago Braga Saraiva |
| **Situação do conjunto** | **rascunho técnico**, reconstruído a partir do código e dos registros do projeto. Nenhum documento foi aprovado formalmente |
| **Auditoria** | 25/09/2026, independente: 18 achados, 1 bloqueador. **Aplicados no mesmo dia** os de documento (frente 1) e os casos que faltavam (frente 2, 34 casos, bateria 966/0); ficam as lacunas de processo e as decisões listadas abaixo. Ver [AUDITORIA-2026-09-25.md](AUDITORIA-2026-09-25.md) |

## Leia isto primeiro

1. **O firmware de hoje é um demonstrador de interface, e não um instrumento de
   medida.** Nenhum dado real do analisador chega à tela. Isso muda como tudo
   abaixo deve ser lido (DOC-SW-07, P-01).
2. **Quase toda a verificação roda no simulador**, que compila a mesma aplicação
   mas não tem o hardware. O que foi provado na placa está no DOC-SW-08 §4.
3. **Decisões do fabricante estão pendentes, e não foram inventadas:** a classe
   de segurança, as severidades de risco, os limiares clínicos e oito decisões
   de produto. Estão marcadas com ⚠️ onde aparecem e resumidas abaixo.
4. **Os documentos de origem dos requisitos não estão no repositório** (a
   proposta, a "Sugestão de telas") ou nunca chegaram (a planilha de requisitos
   clínicos). Os requisitos foram reconstruídos do que foi implementado.

## Mapa

| Doc | Título | IEC 62304 | Situação |
|---|---|---|---|
| [01](01-PLANO-DE-DESENVOLVIMENTO.md) | Plano de desenvolvimento | §5.1, §4.1, §4.2 | descreve a prática; lista o que falta à norma |
| [02](02-CLASSIFICACAO-DE-SEGURANCA.md) | Classificação de segurança | §4.3 | ⚠️ proposta: tratar como C; **não atribuída** |
| [03](03-REQUISITOS.md) | Requisitos de software | §5.2 | 81 requisitos, com origem (inclusive o texto literal da proposta), código, verificação e o perigo que controlam |
| [04](04-ARQUITETURA.md) | Arquitetura, com os esquemas | §5.3 | conferida no código |
| [05](05-PROJETO-DETALHADO.md) | Projeto detalhado | §5.4 | por item de software; não por unidade |
| [06](06-SOUP.md) | Software de terceiros (SOUP) | §5.3.3, §7.1.3, §8.1.2 | lista conferida no ELF, com o software legado da MDI; ⚠️ LGPL ligada estaticamente; anomalias conhecidas avaliadas em 14 e 23/10, para todos os SOUP do binário |
| [07](07-RISCO-DE-SOFTWARE.md) | Risco de software | §7 | 45 perigos com item de software, cadeia causal e requisito; registro de mudanças; ⚠️ sem severidade |
| [08](08-VERIFICACAO-E-RASTREABILIDADE.md) | Verificação e rastreabilidade | §5.5 a §5.7 | resultados de 24/09, a matriz requisito → teste e a cadeia perigo → requisito → teste |
| [09](09-GERENCIA-DE-CONFIGURACAO.md) | Gerência de configuração | §8 | git, tags, pacotes, build reproduzível |
| [10](10-PROBLEMAS-E-BACKLOG.md) | Problemas e backlog | §9 | backlog em três fases, com a situação de cada item |
| [11](11-LIBERACAO-E-ANOMALIAS.md) | Liberação e anomalias | §5.8 | simulador 1.0.13 liberado; **firmware não liberado** |
| [12](12-PLANO-DE-MANUTENCAO.md) | Manutenção | §6 | proposta |
| [13](13-INTERFACE-HARDWARE.md) | Interface com o hardware | apoio ao §5.3.2 | periféricos, pinos, memória e depuração do kit |
| [15](15-DECISOES-RT-AUDITORIA.md) | Decisões do RT pedidas pela auditoria | apoio ao §5.7 | os itens 1 a 7 da §14, com proposta, para aceitar ou trocar |
| [14](14-VERIFICACOES-DA-AUDITORIA.md) | Verificações da auditoria de 30/10 | apoio ao §5.7 | conferência contra DS14102, UM3223, ES0595 e RM0456; reproduções em cópia do simulador |
| [16](16-PADRAO-DE-CODIFICACAO-MISRA.md) | Padrão de codificação: MISRA C:2025 | §5.1.4, §5.5.3 | adotado em 08/12/2026; plano de verificação regra a regra no Anexo A ([md](16-ANEXO-A-TABELA-MISRA-C2025.md), [csv](16-ANEXO-A-TABELA-MISRA-C2025.csv)); conformidade ainda não declarada |

## O que falta a empresa decidir

| # | Decisão | Documento |
|---|---|---|
| 1 | Classe de segurança do software | DOC-SW-02 |
| 1a | **Decidido em 25/09:** o build oficial é o do STM32CubeIDE; a versão clínica final com `DEMO=0`. Falta criar essa configuração | DOC-SW-09 §3 |
| 1b | **Decidido em 25/09:** a LGPL ligada estaticamente fica registrada como risco de conformidade legal, com plano de isolamento ou troca em ciclos futuros | DOC-SW-06 §1.1 |
| 2 | Severidade e probabilidade de cada perigo | DOC-SW-07 |
| 3 | Limiares clínicos de alarme (a planilha de requisitos clínicos) | DOC-SW-03, D-6 |
| 4 | Vinte decisões de produto (D-1 a D-20): alarmes em FINISHED, FR no Espontâneo, onde zerar a janela de 5 min, tempo do exame e duração máxima, gesto e retenção do abortar, limiares, condição do gás e formato do MAG, validade da calibração, curvas em "Pronto", alarmes depois do teto de 24 h, "estável" no resultado, "Retomar", falha ao gravar ajustes, exame interrompido por reinício, relógio sem hora, "+N" na faixa de alarme, toque duplo no botão de gravar, predito só de adulto, arcos na fração da energia, proteína pelo nitrogênio urinário digitado | DOC-SW-03 §8 |
| 5 | Prioridades das condições técnicas de alarme | DOC-SW-07 §4 |
| 6 | Licença da NemaGFX e nome da fonte modificada | DOC-SW-06 §4 |
| 7 | Revisão por pessoa qualificada: as revisões independentes registradas foram feitas por agentes de IA | DOC-SW-01 §2 |
| 8 | Aprovação formal de cada documento | todos |
| 9 | MISRA C:2025: os desvios D-1 a D-5 e a compra do texto normativo (PEN-176) | DOC-SW-16 §5, §6 |

## O que não está neste conjunto

| Assunto | Onde deveria estar |
|---|---|
| Esquemas elétricos, segurança elétrica (IEC 60601-1) | arquivo de projeto de hardware; o Altium está em `Capnografo/MDI IHM/` |
| Arquivo de gerenciamento de risco do produto (ISO 14971) | arquivo de risco da empresa; o DOC-SW-07 é entrada para ele |
| Arquivo de engenharia de usabilidade (IEC 62366-1) | ainda não existe |
| Firmware do módulo analisador (MAG4) | fornecedor |

## Documentos de apoio no repositório

| Documento | O que tem |
|---|---|
| `Documentacao-SW-FW/AUDITORIA-2026-09-25.md` | auditoria independente **deste conjunto**, na íntegra: 18 achados, lacunas frente à IEC 62304 e o que foi conferido |
| `Capnografo/RELATORIO_SW_FW.md` | o relatório de entrega da proposta, com os defeitos corrigidos (§5) e o histórico de verificação (§4.2) |
| `Capnografo/ESTADO_DO_PROJETO.md` | estado atual, cada decisão e cada achado, com data e como foi verificado |
| `Capnografo/HM_BL/Docs/AUDITORIA-CORE-APP-2026-10-30.md` | auditoria de `Core` e `Application/App`, arquivo por arquivo: 58 achados, cobertura dos 105 arquivos e prioridades |
| `Capnografo/HM_BL/Docs/REVISAO-FIRMWARE-2026-09-23.md` | primeira revisão independente do firmware, na íntegra |
| `Capnografo/HM_BL/Docs/REVISAO-FASE1-2026-09-24.md` | segunda revisão, só da Fase 1, na íntegra |
| `Capnografo/ESPEC_INTERFACE_MAG4.md` | especificação da interface com o analisador |
| `Capnografo/AUDITORIA_TEMAS.md` | auditoria de cores e temas |

## Como manter

- Toda mudança de código que altera requisito, arquitetura, SOUP, risco ou
  verificação atualiza o documento correspondente **no mesmo commit**.
- As tabelas geradas (DOC-SW-03 §9 e DOC-SW-08 §5 a §7) saem de
  `python tools/gera-rastreabilidade.py`. Mudou um requisito ou um perigo, rodar
  de novo; `--confere` diz se estão em dia, e serve para conferir antes do commit.
- Número que muda com o tempo (casos da bateria, tamanho do firmware, commit)
  leva a data em que foi medido.
