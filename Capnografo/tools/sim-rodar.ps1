# Roda a bateria e/ou as capturas do tour no build de depuracao do simulador.
#
#   powershell tools\sim-rodar.ps1 -bateria
#   powershell tools\sim-rodar.ps1 -tiros [-tema claro|contraste]
#   powershell tools\sim-rodar.ps1 -bateria -referencia <navtest.log anterior>
#
# Usa a COPIA QtLvglW.exe e dados isolados (HM_BL_EXAMS numa pasta propria): o
# dono do PC pode estar com o QtLvgl.exe aberto, e o simulador guarda exames,
# ajustes e calibracao na mesma pasta de AppData em que a bateria mexe.
#
# -referencia compara a LISTA DE NOMES dos casos com a de uma rodada anterior.
# O total nao basta: em 24/09/2026 um caso condicional deixou de rodar sem falhar
# e a bateria deu 931 verdes onde deviam ser 932.
#
# Codigo de saida (desde 02/12/2026; antes saia sempre 0):
#   0  tudo certo;
#   1  a bateria teve FALHA, ou um caso da referencia sumiu, ou o simulador nao
#      abriu;
#   2  a bateria NAO GEROU REGISTRO (navtest.log ausente: queda, heap esgotado,
#      exe que nao existe). O registro e apagado antes de rodar: em 13/11/2026 o
#      que se lia depois de uma queda era o da rodada ANTERIOR, verde;
#   o codigo do simulador, se ele saiu com outro que nao 0 e nada acima valeu.
#
# HM_BL_SIM_EXE (variavel de ambiente) troca o executavel; o navtest.log e
# procurado na pasta dele. Serve para testar este script sem a pasta de build.
#
# Esta no repositorio porque a pasta temporaria da sessao e apagada pelo Windows
# (ver tools/sim-construir.sh).
param([switch]$tiros, [switch]$bateria, [string]$tema = "", [string]$referencia = "", [string]$dados = "")
$ErrorActionPreference = "Continue"
$env:PATH = "C:\Qt\6.11.1\mingw_64\bin;$env:PATH"
$raiz = Split-Path -Parent $PSScriptRoot
$wd = Join-Path $raiz "Simulador\build\Desktop_Qt_6_11_1_MinGW_64_bit_Debug\debug"
$exe = Join-Path $wd "QtLvglW.exe"
if ($env:HM_BL_SIM_EXE) {
    $exe = $env:HM_BL_SIM_EXE
    $wd = Split-Path -Parent $exe
}
if ($dados -eq "") { $dados = Join-Path $env:TEMP "hmbl-bateria-dados" }
if (Test-Path $dados) { Remove-Item -Recurse -Force $dados }
New-Item -ItemType Directory -Force $dados | Out-Null
$env:HM_BL_EXAMS = $dados
$env:HM_BL_THEME = $tema
$saida = 0

# Codigo de saida do simulador; 1 se ele nem abriu (Start-Process sem processo).
function Invoke-Simulador {
    $p = Start-Process $exe -WorkingDirectory $wd -PassThru -Wait
    if ($null -eq $p) { return 1 }
    return $p.ExitCode
}

if ($tiros) {
    $dest = Join-Path $env:TEMP "hmbl-tiros"
    if ($tema -ne "") { $dest = "$dest-$tema" }
    New-Item -ItemType Directory -Force $dest | Out-Null
    # O simulador ACRESCENTA ao heap.csv e ao estado.csv: sem limpar, a rodada
    # de hoje fica misturada com a de ontem, e foto antiga passa por nova.
    Get-ChildItem $dest -File | Where-Object { $_.Extension -in ".png", ".csv", ".jpg" } | Remove-Item -Force
    $env:HM_BL_NAVTEST = ""
    $env:HM_BL_SHOTS = $dest
    $c = Invoke-Simulador
    "tiros ($tema): saida $c, " + (Get-ChildItem "$dest\*.png").Count + " png em $dest"
    $env:HM_BL_SHOTS = ""
    if ($c -ne 0 -and $saida -eq 0) { $saida = $c }
}
if ($bateria) {
    $env:HM_BL_SHOTS = ""
    $env:HM_BL_NAVTEST = "1"
    $log = Join-Path $wd "navtest.log"
    # Nunca ler o registro de uma rodada anterior.
    if (Test-Path $log) { Remove-Item -Force $log }
    $c = Invoke-Simulador
    $env:HM_BL_NAVTEST = ""
    if (-not (Test-Path $log)) {
        "bateria: saida $c"
        "A BATERIA NAO GEROU REGISTRO ($log)"
        $env:HM_BL_THEME = ""
        exit 2
    }
    $ok = (Select-String -Path $log -Pattern "^  ok" -AllMatches).Count
    $fa = (Select-String -Path $log -Pattern "^FALHA" -AllMatches).Count
    "bateria: saida $c, $ok ok / $fa falhas"
    Select-String -Path $log -Pattern "^FALHA" | ForEach-Object { $_.Line }
    if ($fa -gt 0) { $saida = 1 }
    if ($referencia -ne "") {
        $nome = { param($f) Select-String -Path $f -Pattern "^(  ok |FALHA)" | ForEach-Object { ($_.Line -replace "^(  ok +|FALHA +)", "") } | Sort-Object }
        $a = & $nome $referencia
        $b = & $nome $log
        $sumiram = @(Compare-Object $a $b | Where-Object SideIndicator -eq "<=")
        $novos = @(Compare-Object $a $b | Where-Object SideIndicator -eq "=>")
        "nomes: " + $sumiram.Count + " sumiram, " + $novos.Count + " novos"
        $sumiram | ForEach-Object { "  SUMIU: " + $_.InputObject }
        if ($sumiram.Count -gt 0) { $saida = 1 }
    }
    if ($c -ne 0 -and $saida -eq 0) { $saida = $c }
}
$env:HM_BL_THEME = ""
exit $saida
