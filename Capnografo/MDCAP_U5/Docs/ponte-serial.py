"""
Ponte entre duas portas COM. Liga o kit a MAG usando o PC como central.

POR QUE ISTO EXISTE
-------------------
USB nao e simetrico: todo enlace tem UM host e UM dispositivo. A CN2 do kit e
"Sink mode only" (UM3223 p.19) e o FTDI da MAG e um dispositivo -- entao um
cabo direto entre os dois nao conversa, porque nao ha host nenhum. Ninguem
alimenta VBUS e ninguem enumera ninguem.

Quem e host nos dois casos e o COMPUTADOR. As portas COM existem NELE. Logo,
repassar bytes de uma para a outra fecha o caminho:

    MAG --FTDI--> COM_A ]  este programa  [ COM_B <--CN2-- kit

Isto e BANCADA, nao produto. O aparelho final fala pelo fio, UART4 no CN1
pinos 16 e 18. Mas isto roda hoje, sem soldar nada e sem comprar peca.

COMO USAR
---------
    pip install pyserial
    python ponte-serial.py                 lista as portas e sai
    python ponte-serial.py COM4 COM7       faz a ponte entre as duas

O primeiro argumento e a porta da MAG, o segundo a do kit. A ordem so muda o
rotulo que aparece na tela; os bytes passam nos dois sentidos de qualquer jeito.
"""

import sys
import threading
import time

try:
    import serial
    from serial.tools import list_ports
except ImportError:
    sys.exit('falta a biblioteca: rode  pip install pyserial')

BAUD = 115200          # o que a MAG usa: 115200 8N1, sem controle de fluxo
EOM  = 0x0D            # toda mensagem do protocolo termina em CR

# So para a tela ficar legivel. O programa NAO interpreta nada -- ele repassa
# byte a byte, e o nome ao lado e enfeite de diagnostico.
NOMES = {0xC1: 'INICIA CALIBRACAO', 0xCB: 'INICIA EXAME', 0xCF: 'FINALIZA EXAME'}


def lista():
    portas = list(list_ports.comports())
    if not portas:
        print('nenhuma porta COM encontrada.')
        print('a MAG esta ligada? o cabo da CN2 esta no conector certo?')
        return
    print('portas encontradas:\n')
    for p in portas:
        print('   %-8s %s' % (p.device, p.description))
    print('\nuse:  python ponte-serial.py <porta-da-MAG> <porta-do-kit>')


def descreve(buf):
    """Mostra os bytes em hexa, e nomeia o comando quando reconhece."""
    hexa = ' '.join('%02X' % b for b in buf)
    for b in buf:
        if b in NOMES:
            return '%-12s  <- %s' % (hexa, NOMES[b])
    return hexa


def bombeia(origem, destino, rotulo, parar):
    """Le de uma porta e escreve na outra ate mandarem parar.

    Junta os bytes ate o CR antes de imprimir. Sem isso, uma mensagem de dois
    bytes vira duas linhas na tela e fica dificil de ler -- mas o REPASSE e
    imediato, byte a byte: nada e segurado esperando o fim da mensagem, porque
    atrasar o trafego mudaria o comportamento que se quer observar.
    """
    linha = bytearray()
    while not parar.is_set():
        try:
            dados = origem.read(1)
            if not dados:
                continue
            destino.write(dados)          # repassa JA, sem esperar o CR
            linha += dados
            if dados[0] == EOM:
                print('%s  %s  %s' % (time.strftime('%H:%M:%S'), rotulo,
                                      descreve(linha)))
                linha.clear()
        except serial.SerialException as e:
            print('\n%s caiu: %s' % (rotulo, e))
            parar.set()
            return


def main():
    if len(sys.argv) != 3:
        lista()
        return

    nome_mag, nome_kit = sys.argv[1], sys.argv[2]
    try:
        mag = serial.Serial(nome_mag, BAUD, timeout=0.1)
        kit = serial.Serial(nome_kit, BAUD, timeout=0.1)
    except serial.SerialException as e:
        sys.exit('nao consegui abrir: %s\n'
                 '(a porta ja esta aberta noutro programa? o RealTerm segura)'
                 % e)

    print('ponte no ar:  %s (MAG)  <-->  %s (kit)  a %d bps'
          % (nome_mag, nome_kit, BAUD))
    print('Ctrl+C para parar.\n')

    parar = threading.Event()
    fios = [threading.Thread(target=bombeia, args=(kit, mag, 'kit -> MAG', parar)),
            threading.Thread(target=bombeia, args=(mag, kit, 'MAG -> kit', parar))]
    for f in fios:
        f.daemon = True
        f.start()

    try:
        while not parar.is_set():
            time.sleep(0.2)
    except KeyboardInterrupt:
        print('\nparando.')
    finally:
        parar.set()
        for f in fios:
            f.join(timeout=1.0)
        mag.close()
        kit.close()


if __name__ == '__main__':
    main()
