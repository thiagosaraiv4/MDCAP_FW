# Controle negativo do seletor de exames do simulador (25/11/2026): a linha do
# exame embutido diz a duracao do arquivo, e nao um texto escrito a mao.
# Uso: python tools/controle-negativo.py tools/controles/seletor-embutido.py
EU = 'Simulador/exames_usb.cpp'

SABOTAGENS = [
    {'id': 'S1', 'o_que': 'a linha do embutido volta ao texto fixo antigo (106 amostras)',
     'arquivo': EU, 'espera': 'usb seletor: a linha do embutido diz a duracao do arquivo embutido',
     'de': '            if(e.ok) detEmbutido += QStringLiteral(", ") + duracao(e);\n',
     'para': '            if(e.ok) detEmbutido += QStringLiteral(", 106 amostras de 10 s, 17 min 40 s");\n'},
]
