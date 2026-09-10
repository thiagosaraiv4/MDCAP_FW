# Reproduz o achado A-01 pelo caminho de PRODUCAO e fotografa a tela.
#
# Uso:  powershell -File reproduz-A01.ps1 <caminho do QtLvgl.exe> <pasta de saida>
#
# Para cada tema gravado (claro e o controle ardosia): forja o settings.bin numa
# pasta propria, abre o simulador em modo NORMAL com HM_BL_EXAMS apontando para
# ela, espera o arranque, aperta F7 (tela de configuracoes no tour) e tira uma
# foto da tela inteira. A janela abre em tela cheia por uns 10 s.
#
# Esperado no e3f2190 (o defeito):   botoes em contraste 1,00:1 no "claro"
# Esperado com o patch-A01.diff:     botoes acima de 13:1, barra de status clara
# O controle "ardosia" nao pode mudar em nenhum dos dois casos.
param([Parameter(Mandatory)] [string] $Exe, [Parameter(Mandatory)] [string] $Saida)

Add-Type -AssemblyName System.Windows.Forms, System.Drawing
$aqui = Split-Path -Parent $MyInvocation.MyCommand.Path
New-Item -ItemType Directory -Force $Saida | Out-Null
$env:PATH = "C:\Qt\6.11.1\mingw_64\bin;C:\Qt\Tools\mingw1310_64\bin;$env:PATH"

# Qualquer uma destas DESLIGA a persistencia, e ai nao ha o que reproduzir.
foreach ($v in "HM_BL_NAVTEST","HM_BL_SHOTS","HM_BL_LANG","HM_BL_THEME") {
    Remove-Item "Env:\$v" -ErrorAction SilentlyContinue
}

function Foto($arq) {
    $b = [System.Windows.Forms.Screen]::PrimaryScreen.Bounds
    $bmp = New-Object System.Drawing.Bitmap $b.Width, $b.Height
    $g = [System.Drawing.Graphics]::FromImage($bmp)
    $g.CopyFromScreen($b.Location, [System.Drawing.Point]::Empty, $b.Size)
    $bmp.Save($arq, [System.Drawing.Imaging.ImageFormat]::Png)
    $g.Dispose(); $bmp.Dispose()
}

$sh = New-Object -ComObject WScript.Shell
foreach ($par in @(@("claro", 1), @("ardosia", 0))) {
    $nome, $id = $par
    $pasta = Join-Path $Saida "persist-$nome"
    python (Join-Path $aqui "forja-settings.py") $pasta $id
    $env:HM_BL_EXAMS = $pasta
    $p = Start-Process -FilePath $Exe -WorkingDirectory (Split-Path $Exe) -PassThru
    try {
        Start-Sleep -Seconds 8
        [void]$sh.AppActivate($p.Id); Start-Sleep -Milliseconds 400
        [System.Windows.Forms.SendKeys]::SendWait("{F7}"); Start-Sleep -Milliseconds 1800
        Foto (Join-Path $Saida "config-$nome.png")
        "$nome : $(Join-Path $Saida "config-$nome.png")"
    } finally {
        Stop-Process -Id $p.Id -Force -ErrorAction SilentlyContinue
    }
}
Remove-Item Env:\HM_BL_EXAMS
