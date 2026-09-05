# -*- coding: utf-8 -*-
"""Le a tabela do i18n.c coluna a coluna, e lista o vocabulario de cada idioma.

POR QUE EXISTE
--------------
Acentuacao NAO e a mesma nos tres idiomas: "media" vira "media" com acento em
portugues e CONTINUA sem em espanhol; "dia" e "Energia" levam acento em
espanhol e nao em portugues. Qualquer troca em massa precisa saber a que coluna
cada literal pertence, e e isso que o parser aqui resolve.

O --vocab e a parte que achou defeito de verdade. Em 17/08/2026 a acentuacao
passou por navtest 362/362 e por 75 capturas com ONZE palavras ainda sem
acento: "Manutencao" sem cedilha ocupa a mesma largura, cabe no cartao e nao
chama atencao em foto nenhuma. Listar o vocabulario de uma coluna e ler a lista
poe as palavras ainda em ASCII puro lado a lado, onde elas nao se escondem.

USO
---
    python tools/i18n-vocab.py                 # quantos literais por coluna
    python tools/i18n-vocab.py --vocab pt      # vocabulario do portugues
    python tools/i18n-vocab.py --ascii es      # SO as palavras sem acento

O --ascii e o atalho para a proxima revisao ortografica: ele ja filtra o que
merece olhar.
"""
import io
import os
import re
import sys

AQUI = os.path.dirname(os.path.abspath(__file__))
CAMINHO = os.path.join(AQUI, "..", "HM_BL", "Application", "App", "i18n.c")

COLUNAS = {"pt": 0, "en": 1, "es": 2}
NOMES = {0: "pt", 1: "en", 2: "es"}


def literais(texto):
    """Devolve [(inicio, fim, conteudo, coluna, chave)] de cada literal da tabela.

    Maquina de estados sobre o arquivo. Comentarios sao pulados de proposito:
    eles tambem tem aspas, e contar comentario como texto de tela faria a
    ferramenta apontar defeito onde nao ha.
    """
    saida = []
    i = 0
    n = len(texto)

    while i < n:
        if texto.startswith("/*", i):
            j = texto.find("*/", i)
            i = (j + 2) if j > 0 else n
            continue
        if texto.startswith("//", i):
            j = texto.find("\n", i)
            i = (j + 1) if j > 0 else n
            continue

        if texto[i] == "[":
            m = re.match(r"\[(STR_[A-Z0-9_]+)\]\s*=\s*\{", texto[i:])
            if m:
                chave = m.group(1)
                i += m.end()
                col = 0
                while i < n and texto[i] != "}":
                    if texto.startswith("/*", i):
                        j = texto.find("*/", i)
                        i = (j + 2) if j > 0 else n
                        continue
                    if texto[i] == ",":
                        col += 1
                        i += 1
                        continue
                    if texto[i] == '"':
                        j = i + 1
                        while j < n:
                            if texto[j] == "\\":
                                j += 2
                                continue
                            if texto[j] == '"':
                                break
                            j += 1
                        saida.append((i + 1, j, texto[i + 1:j], col, chave))
                        i = j + 1
                        continue
                    i += 1
                continue
        i += 1
    return saida


def carrega():
    return io.open(CAMINHO, encoding="utf-8").read()


def palavras(lits, idx):
    """Conta as palavras de uma coluna.

    O escape de nova linha do C e barra + n DENTRO do literal, entao
    "Portugues\nIngles" faz o regex ver "nIngles". Trocar o escape por um
    espaco antes de varrer evita palavra fantasma na lista.
    """
    escape = chr(92) + "n"
    conta = {}
    for _, _, s, col, _ in lits:
        if col != idx:
            continue
        for w in re.findall(u"[A-Za-zÀ-ÿ]+", s.replace(escape, " ")):
            conta[w] = conta.get(w, 0) + 1
    return conta


def main():
    txt = carrega()
    lits = literais(txt)
    arg = sys.argv[1] if len(sys.argv) > 1 else ""
    alvo = sys.argv[2] if len(sys.argv) > 2 else "pt"

    if arg in ("--vocab", "--ascii"):
        if alvo not in COLUNAS:
            raise SystemExit("idioma deve ser pt, en ou es")
        conta = palavras(lits, COLUNAS[alvo])
        if arg == "--ascii":
            conta = dict((w, c) for w, c in conta.items()
                         if all(ord(ch) < 128 for ch in w))
            print(u"# palavras sem acento em %s: %d" % (alvo, len(conta)))
        for w in sorted(conta, key=lambda x: (-conta[x], x.lower())):
            print(u"%4d  %s" % (conta[w], w))
    else:
        print("literais: %d" % len(lits))
        for c in (0, 1, 2):
            print("  coluna %s: %d" % (NOMES[c], sum(1 for x in lits if x[3] == c)))


if __name__ == "__main__":
    main()
