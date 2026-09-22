# Audita os tres .bat do modo quiosque a partir de uma COPIA EXTRAIDA do pacote.
#
# USO (PowerShell):
#   tools\auditoria-quiosque.ps1 -Pacote C:\caminho\MetabolixM1_simulador_v1.0.11
#
# O que prova, e como:
#   - o iniciar_quiosque.bat chamado de OUTRA pasta abre o simulador com a pasta
#     de trabalho = pasta do pacote. A prova e o navtest.log: com HM_BL_NAVTEST
#     no ambiente, o simulador roda a bateria e grava o log NA PASTA DE TRABALHO;
#   - abre em tela cheia, e uma segunda chamada nao abre segunda copia;
#   - sem o .exe ao lado, recusa com codigo 1;
#   - o instalar cria o atalho na pasta Inicializar do usuario, com alvo,
#     argumento e pasta certos; o atalho, aberto como o Windows abre no login,
#     sobe o simulador na pasta do pacote; vale tambem numa pasta com acento,
#     espaco, parenteses e &;
#   - o desinstalar apaga o atalho, e rodar de novo e inofensivo.
#
# DEIXA O PC COMO ENCONTROU: se ja houver atalho do simulador na Inicializar,
# ou o simulador estiver aberto, recusa antes de comecar (codigo 3); no fim
# confere que nao sobrou atalho nem simulador aberto.
#
# PATH minimo (so pastas do Windows): prova que as DLLs vem do pacote.
# Dados isolados (HM_BL_EXAMS em pastas temporarias): nao toca nos exames
# gravados deste computador.
#
# ARMADILHA: nao use Start-Process -Wait para chamar o .bat quando o simulador
# deve ficar aberto. No PowerShell 5.1 o -Wait espera tambem os processos FILHOS,
# e a primeira versao deste roteiro (21/09/2026) travou exatamente ai.
#
# Este arquivo e so ASCII: o PowerShell 5.1 le .ps1 sem BOM como ANSI.
param([Parameter(Mandatory = $true)][string]$Pacote)
$ErrorActionPreference = 'Stop'
$pk = (Resolve-Path -LiteralPath $Pacote).Path.TrimEnd([char]92)
$aud = Join-Path $env:TEMP ('auditoria-quiosque-' + [guid]::NewGuid().ToString('N').Substring(0, 8))
New-Item -ItemType Directory $aud | Out-Null
$startup = [Environment]::GetFolderPath('Startup')
$lnk = Join-Path $startup 'Metabolix M1 - simulador.lnk'
if (Test-Path -LiteralPath $lnk) { 'JA EXISTE atalho do simulador na pasta Inicializar: nada foi feito.'; exit 3 }
if (Get-Process MetabolixM1 -ErrorAction SilentlyContinue) { 'O simulador esta aberto: feche antes.'; exit 3 }

$pathAntes = $env:PATH
$env:PATH = "C:\Windows\System32;C:\Windows;C:\Windows\System32\Wbem;C:\Windows\System32\WindowsPowerShell\v1.0"
$ok = 0; $ruim = 0
function Confere($nome, $cond) {
    if ($cond) { "  ok     $nome"; $script:ok++ } else { "  FALHOU $nome"; $script:ruim++ }
}
function EsperaLog($pasta, $seg) {
    $f = Join-Path $pasta 'navtest.log'
    $fim = (Get-Date).AddSeconds($seg)
    while ((Get-Date) -lt $fim) {
        if ((Test-Path $f) -and -not (Get-Process MetabolixM1 -ErrorAction SilentlyContinue)) { return $f }
        Start-Sleep -Milliseconds 500
    }
    return $null
}
function Contagem($f) {
    $a = (Select-String -Path $f -Pattern '^  ok' -AllMatches).Count
    $b = (Select-String -Path $f -Pattern '^FALHA' -AllMatches).Count
    return "$a ok / $b falhas"
}
function Dados($nome) {
    $d = Join-Path $aud $nome
    New-Item -ItemType Directory -Force $d | Out-Null
    $env:HM_BL_EXAMS = $d
}

Add-Type -TypeDefinition @"
using System; using System.Runtime.InteropServices;
public class JanQuiosque { [StructLayout(LayoutKind.Sequential)] public struct R { public int L, T, Ri, B; }
  [DllImport("user32.dll")] public static extern bool GetWindowRect(IntPtr h, out R r);
  [DllImport("user32.dll")] public static extern int GetSystemMetrics(int i); }
"@

"=== 1. iniciar_quiosque.bat chamado de OUTRA pasta (C:\Windows)"
Dados 'exames-1'
$env:HM_BL_NAVTEST = '1'
# -Wait serve aqui: com a bateria o simulador SAI sozinho no fim.
$c = Start-Process cmd.exe -ArgumentList '/c', "`"$pk\iniciar_quiosque.bat`"" -WorkingDirectory 'C:\Windows' -PassThru -Wait -WindowStyle Hidden
Confere "o .bat devolve 0" ($c.ExitCode -eq 0)
$log = EsperaLog $pk 300
Confere "o simulador rodou com a pasta de trabalho = pasta do pacote (navtest.log la)" ($null -ne $log)
if ($log) { $r = Contagem $log; Confere "e a bateria passou aberta pelo .bat: $r" ($r -match '^\d+ ok / 0 falhas$'); Move-Item $log (Join-Path $aud 'navtest-via-bat.log') -Force }
Confere "nenhum navtest.log caiu em C:\Windows" (-not (Test-Path 'C:\Windows\navtest.log'))
$env:HM_BL_NAVTEST = ''

"=== 2. tela cheia, e uma copia so"
Dados 'exames-2'
# SEM -Wait: aqui o simulador fica aberto (ver a armadilha no cabecalho).
Start-Process cmd.exe -ArgumentList '/c', "`"$pk\iniciar_quiosque.bat`"" -WorkingDirectory 'C:\Windows' -WindowStyle Hidden
Start-Sleep -Seconds 10
$pr = @(Get-Process MetabolixM1 -ErrorAction SilentlyContinue)
Confere "abriu pelo .bat (1 processo, o do pacote)" ($pr.Count -eq 1 -and $pr[0].Path -eq "$pk\MetabolixM1.exe")
if ($pr.Count -ge 1) {
    $r = New-Object JanQuiosque+R; [void][JanQuiosque]::GetWindowRect($pr[0].MainWindowHandle, [ref]$r)
    $sw = [JanQuiosque]::GetSystemMetrics(0); $shh = [JanQuiosque]::GetSystemMetrics(1)
    "         janela ($($r.L),$($r.T))-($($r.Ri),$($r.B)), tela ${sw}x${shh}"
    Confere "em TELA CHEIA (a janela cobre a tela inteira)" ($r.L -le 0 -and $r.T -le 0 -and $r.Ri -ge $sw -and $r.B -ge $shh)
    $saida = & cmd.exe /c "`"$pk\iniciar_quiosque.bat`""
    Start-Sleep -Seconds 3
    Confere "rodar o .bat de novo NAO abre segunda copia" (@(Get-Process MetabolixM1 -ErrorAction SilentlyContinue).Count -eq 1)
    Confere "e avisa que ja esta aberto" (($saida -join ' ') -match 'ja esta aberto')
    $pr | Stop-Process -Force; Start-Sleep -Seconds 1
}

"=== 3. .bat sozinho, fora da pasta do pacote"
$so = Join-Path $aud 'so-o-bat'; New-Item -ItemType Directory -Force $so | Out-Null
Copy-Item "$pk\iniciar_quiosque.bat" $so
$saida = & cmd.exe /c "`"$so\iniciar_quiosque.bat`" /silencioso"
Confere "sem o .exe ao lado, recusa com codigo 1" ($LASTEXITCODE -eq 1)
Confere "e diz para extrair a pasta inteira" (($saida -join ' ') -match 'pasta INTEIRA')

"=== 4. instalar_inicializacao_automatica.bat"
$saida = & cmd.exe /c "`"$pk\instalar_inicializacao_automatica.bat`" /silencioso"
Confere "instalar devolve 0" ($LASTEXITCODE -eq 0)
Confere "o atalho existe na pasta Inicializar" (Test-Path -LiteralPath $lnk)
$ws = New-Object -ComObject WScript.Shell
if (Test-Path -LiteralPath $lnk) {
    $s = $ws.CreateShortcut($lnk)
    "         alvo: $($s.TargetPath)  args: $($s.Arguments)  pasta: $($s.WorkingDirectory)"
    Confere "o alvo e o iniciar_quiosque.bat desta pasta" ($s.TargetPath -eq "$pk\iniciar_quiosque.bat")
    Confere "com /inicializacao" ($s.Arguments -eq '/inicializacao')
    Confere "e a pasta de trabalho e a do pacote" ($s.WorkingDirectory -eq $pk)

    "=== 5. o atalho, aberto como o Windows abre no login"
    Dados 'exames-5'
    $env:HM_BL_NAVTEST = '1'
    $t0 = Get-Date
    Start-Process -FilePath $lnk
    $log = EsperaLog $pk 300
    $dt = ((Get-Date) - $t0).TotalSeconds
    Confere "o atalho abre o simulador na pasta do pacote (navtest.log la)" ($null -ne $log)
    if ($log) { $r = Contagem $log; Confere "e a bateria passa: $r" ($r -match '^\d+ ok / 0 falhas$'); Move-Item $log (Join-Path $aud 'navtest-via-atalho.log') -Force }
    "         da abertura do atalho ao fim da bateria: $([int]$dt) s (inclui a espera do /inicializacao)"
    $env:HM_BL_NAVTEST = ''
}

"=== 6. pasta com acento, espaco, parenteses e &"
# O acento vem de [char], e nao do texto do script (ver o fim do cabecalho).
$estranha = Join-Path $aud ("$([char]0x00C1)rea de Teste (x86) & cia")
New-Item -ItemType Directory -Force $estranha | Out-Null
Copy-Item "$pk\*" $estranha -Recurse
$saida = & cmd.exe /c "`"$estranha\instalar_inicializacao_automatica.bat`" /silencioso"
Confere "instalar a partir dessa pasta devolve 0" ($LASTEXITCODE -eq 0)
if (Test-Path -LiteralPath $lnk) {
    $s = $ws.CreateShortcut($lnk)
    Confere "o alvo do atalho chega com o acento inteiro" ($s.TargetPath -eq "$estranha\iniciar_quiosque.bat")
    Dados 'exames-6'
    $env:HM_BL_NAVTEST = '1'
    Start-Process -FilePath $lnk
    $log = EsperaLog $estranha 300
    Confere "e o simulador abre de la pelo atalho (navtest.log la)" ($null -ne $log)
    if ($log) { $r = Contagem $log; Confere "com a bateria passando: $r" ($r -match '^\d+ ok / 0 falhas$') }
    $env:HM_BL_NAVTEST = ''
}

"=== 7. desinstalar_inicializacao_automatica.bat"
$saida = & cmd.exe /c "`"$pk\desinstalar_inicializacao_automatica.bat`" /silencioso"
Confere "desinstalar devolve 0" ($LASTEXITCODE -eq 0)
Confere "o atalho saiu da pasta Inicializar" (-not (Test-Path -LiteralPath $lnk))
$saida = & cmd.exe /c "`"$pk\desinstalar_inicializacao_automatica.bat`" /silencioso"
Confere "rodar de novo sem atalho e inofensivo (0, 'nada a fazer')" ($LASTEXITCODE -eq 0 -and (($saida -join ' ') -match 'Nada a fazer'))

$env:HM_BL_EXAMS = ''; $env:PATH = $pathAntes
Get-Process MetabolixM1 -ErrorAction SilentlyContinue | Stop-Process -Force
""
"PC como estava: atalho na Inicializar = $(Test-Path -LiteralPath $lnk), simulador aberto = $(@(Get-Process MetabolixM1 -ErrorAction SilentlyContinue).Count)"
"RESULTADO: $ok ok / $ruim falhas   (logs em $aud)"
if ($ruim) { exit 1 } else { exit 0 }
