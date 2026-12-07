# Local pipeline (not from upstream): generates all translated C from the owned game files.
$ErrorActionPreference = "Stop"
Set-Location $PSScriptRoot
$env:TMP = $env:TEMP = "D:\Super Mario Bross Wonder\_tmp"
$env:PYTHONIOENCODING = "utf-8"
$py = "py"; $pyv = "-3.12"
$game = "D:\Super Mario Bross Wonder\Need for Speed Most Wanted"
function Step($name, [string[]]$a) {
    $t = Get-Date
    Write-Host "=== $name"
    & $py $pyv @a
    if ($LASTEXITCODE) { throw "$name failed ($LASTEXITCODE)" }
    Write-Host ("=== {0} done in {1:N0} s" -f $name, ((Get-Date) - $t).TotalSeconds)
}
New-Item -ItemType Directory -Force work, work\d3dx, work\abk, src\recomp\gen_abk | Out-Null

# speed.exe
Step "analyze" @("scripts/analyze_binary.py", "$game\speed.exe", "work")
Step "data_seeds" @("scripts/data_seeds.py", "work/speed.analysis.exe", "work/seeds_data.json")
Step "catalog0" @("scripts/run_lift.py", "catalog", "work/speed.analysis.exe", "work/seeds_data.json", "work/catalog0.json")
Step "code_seeds" @("scripts/code_seeds.py", "work/speed.analysis.exe", "work/catalog0.json", "work/seeds_code.json", "--merge", "work/seeds_data.json")
Step "catalog" @("scripts/run_lift.py", "catalog", "work/speed.analysis.exe", "work/seeds_code.json", "work/catalog.json")
Step "lift" @("scripts/run_lift.py", "lift", "work/speed.analysis.exe", "work/catalog.json", "src/recomp/gen")

# d3dx9_26.dll at its guest base
Step "d3dx prepare" @("scripts/prepare_module.py", "C:\Windows\SysWOW64\d3dx9_26.dll", "0x00b00000", "work/d3dx/d3dx-relocated.dll", "work/d3dx/seeds.json")
Step "d3dx catalog" @("scripts/run_lift.py", "catalog", "work/d3dx/d3dx-relocated.dll", "work/d3dx/seeds.json", "work/d3dx/catalog.json", "--seeds-only")
Step "d3dx lift" @("scripts/run_lift.py", "lift", "work/d3dx/d3dx-relocated.dll", "work/d3dx/catalog.json", "src/recomp/gen_d3dx", "--prefix", "d3dx_", "--exclude", "config/d3dx_exclude.json")

# sound-bank routines
Step "abk module" @("scripts/abk_module.py", $game, "work/abk/analysis.dll", "work/abk/seeds.json", "src/recomp/gen_abk/abk_blocks.c")
Step "abk catalog" @("scripts/run_lift.py", "catalog", "work/abk/analysis.dll", "work/abk/seeds.json", "work/abk/catalog.json", "--seeds-only")
Step "abk lift" @("scripts/run_lift.py", "lift", "work/abk/analysis.dll", "work/abk/catalog.json", "src/recomp/gen_abk", "--prefix", "abk_")

# LAN server
Step "server" @("scripts/prepare_server.py", "$game\server.dll")
Write-Host "=== ALL DONE"

# d3dx9_26: entries that decode data (ASCII text, padding) are excluded, list made by checking each
# function whose gotos have no label (config/d3dx_exclude.json)
