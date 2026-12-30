# XBE -> C++: after every change of game\config\game.toml. Output: game\generated\game, log: analyse\recomp.log
$ErrorActionPreference = 'Stop'
$root = $PSScriptRoot
New-Item -ItemType Directory -Force "$root\analyse" | Out-Null
Push-Location "$root\game"
try {
    $ErrorActionPreference = 'Continue'
    & $env:ComSpec /c "..\build-tools\xbe_recomp.exe config\game.toml --xdk ..\sdk\xdk > ..\analyse\recomp.log 2>&1"
    $code = $LASTEXITCODE
} finally { Pop-Location }
Get-Content "$root\analyse\recomp.log" -Tail 15
if ($code) { throw "xbe_recomp: exit code $code, see analyse\recomp.log" }
$py = "$env:LOCALAPPDATA\Programs\Python\Python312\python.exe"
if (-not (Test-Path $py)) { $py = 'python' }
& $py -I "$root\tools\ea_patch.py" "$root\game\generated\game"
if ($LASTEXITCODE) { throw 'ea_patch.py failed' }
