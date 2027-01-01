# Compila o Printsy. Uso: .\build.ps1 [-Teste]
param([switch]$Teste)
$r=$PSScriptRoot; $zig="$r\ferramentas\zig\zig-x86_64-windows-0.17.1\zig.exe"
$env:ZIG_GLOBAL_CACHE_DIR="$r\ferramentas\cache"; $env:ZIG_LOCAL_CACHE_DIR="$r\ferramentas\cache"
New-Item -ItemType Directory -Force "$r\pronto","$r\testes\saida" | Out-Null
$libs='-luser32','-lgdi32','-lmsimg32','-lgdiplus','-lshell32','-lole32','-luuid','-lshcore','-ladvapi32','-ldwmapi'
$cpp='c++','-target','x86_64-windows-gnu','-std=c++17','-Os','-fno-exceptions','-fno-rtti','-fno-sanitize=all','-Wall','-Wno-misleading-indentation','-Wno-unused-function','-municode','-s'
if($Teste){ & $zig @cpp -DTESTE "$r\src\editor.cpp" "$r\src\editor.rc" -o "$r\testes\saida\teste.exe" @libs; exit $LASTEXITCODE }
$inc="$r\ferramentas\zig\zig-x86_64-windows-0.17.1\lib\libc\include\any-windows-any"
$vig='cc','-target','x86_64-windows-gnu','-Os','-nostdlib','-ffreestanding','-isystem',$inc,'-fno-stack-protector','-fno-sanitize=all','-Wall','-s','-Wl,--subsystem,windows','-Wl,-e,inicio',"$r\src\vigia.c","$r\src\vigia.rc",'-o',"$r\pronto\Printsy.exe",'-luser32','-lkernel32','-lshell32','-ladvapi32'
$edi=$cpp+@('-Wl,--subsystem,windows',"$r\src\editor.cpp","$r\src\editor.rc",'-o',"$r\pronto\PrintsyEditor.exe")+$libs
$jobs=foreach($a in @(,$vig)+@(,$edi)){ Start-Job { param($z,$a) & $z @a 2>&1 | ForEach-Object { "$_" }; "codigo=$LASTEXITCODE" } -ArgumentList $zig,$a }
$s=$jobs | Wait-Job | Receive-Job; $jobs | Remove-Job
$s | Where-Object { $_ -ne 'codigo=0' }
if(@($s | Where-Object { $_ -eq 'codigo=0' }).Count -ne 2){ exit 1 }
Remove-Item "$r\pronto\*.pdb","$r\pronto\*.lib" -ErrorAction SilentlyContinue
Get-ChildItem "$r\pronto\*.exe" | ForEach-Object { "{0}: {1:N0} KB" -f $_.Name,($_.Length/1KB) }
