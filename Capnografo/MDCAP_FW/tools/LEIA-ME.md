# Ferramentas de verificação

Scripts que acham defeito que **compilação, `navtest` e captura de tela não
acham**. Cada um nasceu de um defeito real; a razão está no cabeçalho do
próprio script.

Rodar a partir de `MDCAP_FW/`. Precisam só de Python 3 — sem dependências.

| Script | Pergunta que responde |
|---|---|
| `i18n-vocab.py` | Que palavras da tabela ainda estão sem acento? |
| `i18n-coluna.py` | A coluna de um idioma mudou desde tal commit? |
| `font-cmap.py` | A fonte cobre os glifos que a interface usa? |

```bash
python tools/i18n-vocab.py --ascii es     # palavras sem acento no espanhol
python tools/i18n-coluna.py en HEAD~1     # código 1 se o inglês mudou
python tools/font-cmap.py nova.ttf --compara
```

## Por que existem

**`i18n-vocab.py`** — em 17/08/2026 a acentuação passou por `navtest` 362/362 e
por 75 capturas com **onze palavras ainda sem acento**. `Manutencao` sem
cedilha ocupa a mesma largura, cabe no cartão e não chama atenção em foto
nenhuma. Listar o vocabulário de uma coluna põe as palavras ainda em ASCII puro
lado a lado, onde elas não se escondem.

**`i18n-coluna.py`** — ao mexer numa coluna, o risco não é o erro que aparece: é
o `replace` que vaza para a coluna vizinha. Vazamento para o inglês não quebra
compilação, não derruba o `navtest` e não aparece na captura.

**`font-cmap.py`** — glifo ausente não vira erro de compilação, vira **caixa
vazia na tela**. E os ícones da interface foram fundidos na fonte em codepoints
de Latin Extended-A (51 dos 128 ocupados), então trocar de tipografia sem levar
os ícones junto apaga todos eles de uma vez — com o `navtest` passando verde.

> ⚠️ `Docs/Font/Ubuntu-Regular.ttf` **não é a Ubuntu original**: é byte a byte
> igual ao `SystemFont_extraido.ttf`, ou seja, o subconjunto já com os ícones.

Ver também `../check-arm.sh` (sintaxe para ARM + guarda de byte NUL) e
`../size-arm.sh`.
