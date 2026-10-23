# 02 — Classificação de segurança do software

| | |
|---|---|
| **Documento** | DOC-SW-02, Classificação de segurança do software |
| **Cláusula** | IEC 62304 §4.3 |
| **Situação** | ⚠️ **proposta técnica. A classificação é decisão do fabricante**, tomada com a análise de risco (ISO 14971), e ainda não foi tomada |

## 1. O que a norma pede

A IEC 62304 §4.3 pede que o fabricante atribua ao sistema de software uma classe,
pelo pior dano a que uma falha dele pode contribuir, depois de considerar os
controles de risco **externos** ao software:

| Classe | Dano possível |
|---|---|
| A | nenhum dano à saúde |
| B | lesão não grave |
| C | morte ou lesão grave |

Na análise, a falha do software é tomada como certa (probabilidade 1): o que
reduz a classe é um controle de risco fora do software, e não a confiança no
código. Enquanto a classe não é atribuída, aplica-se o regime da classe C. Isso
está na emenda 1 (2015); conferir a redação na edição que a empresa adota.

## 2. O que o software do Metabolix M1 faz que pesa na classe

Duas funções do produto têm consequência sobre o paciente:

1. **Orientar a prescrição nutricional.** O REE medido (DOC-SW-03 RS-MED-01) é o
   número que a equipe usa para definir o aporte calórico. Uma falha que produza
   um REE errado, uma flag de estado estacionário errada ou um trecho de média
   errado (DOC-SW-07 P-01, P-06, P-08, P-15) leva a um aporte errado, cujo dano
   se desenvolve ao longo de dias.
2. **Alarmar.** O aparelho tem alarmes fisiológicos, entre eles FiO2 baixa e
   alta com prioridade alta, e alarmes técnicos. Uma falha que cale ou congele
   o alarme (P-02, P-03) deixa de avisar uma situação que pode ser aguda.

## 3. Análise

| Situação | Pior dano plausível | Controles externos que podem existir | Leitura técnica |
|---|---|---|---|
| Tela congelada com os alarmes (P-02), alarme sem som (P-03) | depende de o M1 ser, ou não, a **única** fonte de alarme de FiO2 junto ao paciente | o ventilador tem alarmes próprios de FiO2 e de desconexão; protocolo da UTI | se o M1 for fonte **secundária** de alarme e isso estiver escrito na indicação de uso, o controle externo existe. Se não, C |
| REE, estado estacionário ou tempo errados (P-01, P-06, P-08, P-15) | aporte calórico errado por dias em paciente crítico | a prescrição é decidida por profissional, com outros dados; avaliação clínica diária | a gravidade de subalimentar ou superalimentar um paciente crítico é **decisão clínica**, e não técnica |
| Perda do exame (P-11) | repetição do exame; atraso na prescrição | o exame pode ser repetido | não parece passar de B |

## 4. Proposta

**Tratar o software como classe C** até a análise de risco concluir. Três razões:

1. A norma manda aplicar o regime da classe C enquanto a classe não é
   atribuída.
2. A classe B exigiria documentar controles externos que ainda não existem por
   escrito: a indicação de uso dizendo que o alarme do M1 é secundário ao do
   ventilador, e a avaliação clínica de quanto dano um REE errado pode causar.
3. **Não há segregação** entre itens de software (DOC-SW-04 §8): não dá para
   classificar só a parte de alarme como C e o resto como B. Uma falha em
   qualquer item congela a imagem toda, alarme incluído.

Se a análise concluir por B, o que muda na documentação é o nível de detalhe
exigido no projeto de unidades (§5.4) e na verificação de unidades (§5.5).

## 5. O que a classe C pede e onde o projeto está

| Exigência (resumo) | Cláusula | Situação hoje |
|---|---|---|
| Arquitetura com os itens e as interfaces | §5.3 | DOC-SW-04 |
| Segregação, se for usada para argumentar classe | §5.3.5 | **não há** |
| Projeto detalhado de **cada unidade** | §5.4.2 a §5.4.4 | DOC-SW-05 descreve **itens**, não cada unidade |
| Verificação de unidade com critérios de aceitação | §5.5.2 a §5.5.5 | a bateria verifica por integração no simulador; não há teste de unidade isolado nem critério escrito por unidade |
| Teste de integração e de sistema | §5.6, §5.7 | bateria no simulador; **nada no alvo** |
| Anomalias conhecidas de SOUP avaliadas | §7.1.3 | feito em 14/10 para LVGL, stb_truetype, ST e newlib, e em 23/10 para a NemaGFX, pelo rastreador do LVGL, e as três bibliotecas Arduino (DOC-SW-06 §1.3) |
| Rastreabilidade requisito → teste | §5.7.4 | DOC-SW-08 |

## 6. Decisão

| Campo | Valor |
|---|---|
| Classe atribuída | ⚠️ **não atribuída** |
| Decidido por | — |
| Data | — |
| Base (análise de risco) | — |
