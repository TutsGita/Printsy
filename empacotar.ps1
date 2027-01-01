# Monta os arquivos de lançamento em dist: instalador, zip portátil e somas de conferência.
param([string]$Iscc)
$ErrorActionPreference = 'Stop'
$r = $PSScriptRoot
$versao = (Select-String "$r\src\versao.h" -Pattern 'VERSAO_TXT "([^"]+)"').Matches[0].Groups[1].Value
if (-not $Iscc) {
    $Iscc = "$r\ferramentas\inno\ISCC.exe", "${env:ProgramFiles(x86)}\Inno Setup 6\ISCC.exe" |
        Where-Object { Test-Path $_ } | Select-Object -First 1
}
if (-not $Iscc) { throw 'Falta o Inno Setup 6 (jrsoftware.org).' }

& "$r\build.ps1"
if ($LASTEXITCODE) { throw 'A compilação falhou.' }
foreach ($exe in 'Printsy.exe', 'PrintsyEditor.exe') {
    $feita = (Get-Item "$r\pronto\$exe").VersionInfo.ProductVersion
    if ($feita -ne $versao) { throw "$exe diz $feita, mas a versão é $versao." }
}

# Só os arquivos do programa: nada de configuração pessoal que esteja na pasta pronto.
$pacote = "$r\dist\Printsy"
if (Test-Path $pacote) { Remove-Item -LiteralPath $pacote -Recurse }
New-Item -ItemType Directory -Force $pacote | Out-Null
Copy-Item "$r\pronto\Printsy.exe", "$r\pronto\PrintsyEditor.exe" $pacote
Copy-Item "$r\LICENSE" "$pacote\LICENSE.txt"
Copy-Item "$r\LICENCAS-DE-TERCEIROS.txt" $pacote

Compress-Archive "$pacote\*" "$r\dist\Printsy-$versao-portatil.zip" -Force
& $Iscc /Q "/DVersao=$versao" "$r\instalador\Printsy.iss"
if ($LASTEXITCODE) { throw 'O instalador falhou.' }
$somas = foreach ($a in "Printsy-$versao-Instalador.exe", "Printsy-$versao-portatil.zip") {
    (Get-FileHash "$r\dist\$a" -Algorithm SHA256).Hash.ToLower() + "  $a"
}
[IO.File]::WriteAllText("$r\dist\SHA256SUMS.txt", ($somas -join "`n") + "`n")
Get-ChildItem "$r\dist" -File | ForEach-Object { '{0}: {1:N0} KB' -f $_.Name, ($_.Length / 1KB) }
exit 0
