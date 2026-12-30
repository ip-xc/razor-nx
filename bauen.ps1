# C++ -> build-switch\razor.nro.  bauen.ps1 [-NurHost] [-Jobs 14] [-Verbose_Log]
# -NurHost compiles the runtime and host only (fast check). -Verbose_Log writes every log level.
param([switch]$NurHost, [int]$Jobs = 14, [switch]$Verbose_Log)
$root = $PSScriptRoot
$bash = @('C:\msys64\usr\bin\bash.exe', 'C:\devkitPro\msys2\usr\bin\bash.exe') | Where-Object { Test-Path $_ } | Select-Object -First 1
if (-not $bash) { throw 'devkitPro MSYS2 not found (README.md, Building)' }
$u = '/' + $root.Substring(0, 1).ToLower() + $root.Substring(2).Replace('\', '/')
$target = if ($NurHost) { 'razor_host_check' } else { 'razor_nro' }
$log = if ($NurHost) { 'build-hostcheck.log' } else { 'build-nro.log' }
$verb = if ($Verbose_Log) { 'ON' } else { 'OFF' }
$env:MSYSTEM = 'MSYS'
$t = Get-Date
& $bash -lc "cd '$u' && TARGET=$target JOBS=$Jobs VERBOSE=$verb ./switch/build.sh > $log 2>&1"
$code = $LASTEXITCODE
"{0}: exit code {1}, {2:N1} min, log: {3}" -f $target, $code, ((Get-Date) - $t).TotalMinutes, $log
if ($code) { Select-String -Path "$root\$log" -Pattern 'error|undefined reference|FAILED' | Select-Object -First 20 | ForEach-Object Line; exit 1 }
if (-not $NurHost) { Get-Item "$root\build-switch\razor.nro" | Select-Object Name, Length, LastWriteTime }
