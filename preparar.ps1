# Baixa o compilador (Zig) da página oficial para ferramentas\zig e confere o arquivo. Só precisa rodar uma vez.
$ErrorActionPreference = 'Stop'
$ProgressPreference = 'SilentlyContinue'
$pasta = "$PSScriptRoot\ferramentas\zig"
$zip = "$pasta\zig.zip"
$hash = 'b03f477a1943673e02aca0f570e8030dffd536ce1f45cbc4d3326ec31159562e'
if (Test-Path "$pasta\zig-x86_64-windows-0.17.1\zig.exe") { 'O Zig já está pronto.'; exit 0 }
New-Item -ItemType Directory -Force $pasta | Out-Null
Invoke-WebRequest 'https://ziglang.org/download/0.17.1/zig-x86_64-windows-0.17.1.zip' -OutFile $zip -UseBasicParsing
if ((Get-FileHash $zip -Algorithm SHA256).Hash -ne $hash) { Remove-Item $zip; throw 'O arquivo baixado não confere com o oficial.' }
& "$env:SystemRoot\System32\tar.exe" -xf $zip -C $pasta   # vem com o Windows e é bem mais rápido que Expand-Archive
if ($LASTEXITCODE) { throw 'Não consegui extrair o Zig.' }
Remove-Item $zip
'Zig pronto.'
