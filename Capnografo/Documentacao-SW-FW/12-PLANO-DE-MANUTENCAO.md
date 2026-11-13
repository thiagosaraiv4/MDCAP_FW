# 12 — Plano de manutenção de software

| | |
|---|---|
| **Documento** | DOC-SW-12, Plano de manutenção |
| **Cláusula** | IEC 62304 §6 (plano, análise de problema e de modificação, implementação) |
| **Situação** | proposta, a partir do que o projeto já faz |

## 1. De onde chega o que precisa mudar

| Fonte | Exemplo real |
|---|---|
| Uso em bancada e na apresentação | o toque que se perdia no painel de toque do Windows (10/09) |
| Revisão clínica | a tela inicial lendo o ar sem exame (22/09) |
| Revisão independente | os achados R-1 a R-9 (23 e 24/09) |
| Fornecedor do MAG | o formato dos quadros de dados, ainda não recebido |
| Atualização de SOUP | nova versão do LVGL, do pacote CubeU5, da NemaGFX |
| Relato do usuário final | a definir quando houver produto em campo |

## 2. Como uma mudança é analisada (§6.2)

1. **Registrar** no `ESTADO_DO_PROJETO.md` (DOC-SW-10).
2. **Classificar:** corrige defeito, adapta a ambiente, ou muda função.
3. **Avaliar o risco:** mexe em alarme, cálculo ou formato gravado? Se sim,
   passa pelo DOC-SW-07 §3 antes de ser implementada.
4. **Avaliar o alcance:** firmware, simulador ou os dois (a aplicação é a mesma
   árvore); se exige a placa. (Não há mais arquivo protegido desde
   13/11/2026; ver DOC-SW-09.)
5. **Decidir:** o RT aprova a mudança e a ordem.

## 3. Como uma mudança é implementada (§6.3)

- Pelo mesmo processo de desenvolvimento (DOC-SW-01): caso de teste que falha sem
  a correção, bateria completa, comparação da lista de nomes, build do firmware.
- Mudança em formato de arquivo sobe a versão do formato, e o formato antigo
  continua legível.
- Mudança em SOUP: rodar a bateria e a captura, comparar a captura com a
  anterior e reavaliar as anomalias conhecidas daquela versão (DOC-SW-06 §1.2).

## 4. Regressão

| Mudou | Rodar |
|---|---|
| qualquer código da aplicação | bateria completa, comparação de nomes, captura, build do firmware |
| tela ou toque | também o toque real do Windows, nos modos afetados |
| cor ou tema | também `cor-de-curva.py` e `tinta-sobre-preenchimento.py` |
| pacote de apresentação | tudo, na cópia extraída, mais `auditoria-quiosque.ps1` |
| porte (`Core/Src`) | build do firmware e verificação na placa |

## 5. Pendências

1. Definir como um relato de campo chega ao projeto quando houver produto.
2. Definir o monitoramento de avisos de segurança e de erratas dos SOUP.
3. Definir por quanto tempo cada liberação fica arquivada.
