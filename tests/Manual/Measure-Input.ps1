# Run from the repository root in a Windows x64 Release build (DIRECTORY assets).
[CmdletBinding()]
param(
    [string]$BuildDir = 'out/build/input-x64-release',
    [string]$PresentMon,
    [switch]$InspectOnly,
    [string[]]$Csv
)
$ErrorActionPreference = 'Stop'

function Measure-Frames([string]$Path, [int]$ExpectedId) {
    $rows = @(Import-Csv -LiteralPath $Path)
    if ($rows.Count -lt 2) { throw "Empty or incomplete capture: $Path" }
    $processId = [int]$rows[0].ProcessID
    if ($ExpectedId -and $ExpectedId -ne $processId) { throw "Unexpected process in $Path" }
    $culture = [Globalization.CultureInfo]::InvariantCulture
    [double[]]$times = foreach ($row in $rows) {
        if ($row.Application -ne 'SampleGame.exe' -or [int]$row.ProcessID -ne $processId) {
            throw "Mixed capture: $Path"
        }
        $ms = [double]::Parse($row.MsBetweenPresents, $culture)
        if ($ms -le 0 -or [double]::IsNaN($ms) -or [double]::IsInfinity($ms)) {
            throw "Invalid MsBetweenPresents in $Path"
        }
        $ms
    }
    [array]::Sort($times)
    $average = ($times | Measure-Object -Average).Average
    $seconds = ([double]::Parse($rows[-1].TimeInMs, $culture) - [double]::Parse($rows[0].TimeInMs, $culture)) / 1000
    if ($seconds -lt 59 -or $seconds -gt 61) { throw "Expected a 60-second capture: $Path" }
    [pscustomobject]@{
        File = Split-Path -Leaf $Path
        Frames = $times.Length
        Seconds = [math]::Round($seconds, 3)
        FPS = [math]::Round(1000 / $average, 3)
        MeanMs = [math]::Round($average, 4)
        P95Ms = $times[[math]::Ceiling($times.Length * 0.95) - 1]
        P99Ms = $times[[math]::Ceiling($times.Length * 0.99) - 1]
        MaxMs = $times[-1]
    }
}

if ($Csv) {
    foreach ($path in $Csv) { Measure-Frames $path 0 }
    return
}

$exe = Get-Item -LiteralPath (Join-Path $BuildDir 'sample/SampleGame.exe')
$cache = Get-Content -LiteralPath (Join-Path $BuildDir 'CMakeCache.txt')
if (!($cache -match '^CMAKE_BUILD_TYPE:STRING=Release$') -or
    !($cache -match '^LWGF_SAMPLE_ASSET_MODE:STRING=DIRECTORY$')) {
    throw 'Expected a Release build with DIRECTORY assets.'
}
$reader = [IO.BinaryReader]::new([IO.File]::OpenRead($exe.FullName))
try {
    $reader.BaseStream.Position = 0x3c
    $reader.BaseStream.Position = $reader.ReadInt32() + 4
    if ($reader.ReadUInt16() -ne 0x8664) { throw 'SampleGame is not x64.' }
} finally { $reader.Dispose() }

$assets = Get-ChildItem -LiteralPath './sample/assets' -Recurse -File | Measure-Object Length -Sum
$info = [ordered]@{
    Checkout = git rev-parse HEAD
    ExeSHA256 = (Get-FileHash -LiteralPath $exe.FullName).Hash
    ExeBytes = $exe.Length
    AssetCount = $assets.Count
    AssetBytes = $assets.Sum
    TotalBytes = $exe.Length + $assets.Sum
}
if ($InspectOnly) { [pscustomobject]$info; return }

if ($PresentMon) { $PresentMon = (Get-Command $PresentMon -CommandType Application).Source }
if (Get-Process -Name SampleGame -ErrorAction SilentlyContinue) {
    throw 'Close the running SampleGame before measuring.'
}
$out = New-Item -ItemType Directory -Path ("out/input-" + (Get-Date -Format 'yyyyMMdd-HHmmss'))
$startup = foreach ($i in 1..5) {
    $clock = [Diagnostics.Stopwatch]::StartNew()
    $game = Start-Process -FilePath $exe.FullName -PassThru
    try {
        do {
            Start-Sleep -Milliseconds 10
            $game.Refresh()
        } while (!$game.HasExited -and $game.MainWindowHandle -eq 0 -and $clock.ElapsedMilliseconds -lt 10000)
        $clock.Stop()
        if ($game.HasExited -or $game.MainWindowHandle -eq 0) { throw "Window missing on run $i" }
        $clock.ElapsedMilliseconds
        Start-Sleep -Seconds 2
    } finally {
        if (!$game.HasExited) {
            $null = $game.CloseMainWindow()
            if (!$game.WaitForExit(5000)) { throw 'Please close SampleGame manually.' }
        }
    }
    Start-Sleep -Seconds 2
}
$info['StartupMs'] = $startup
$info['MeanStartupMs'] = ($startup | Measure-Object -Average).Average
$info['MedianStartupMs'] = ($startup | Sort-Object)[2]
$info | ConvertTo-Json | Set-Content (Join-Path $out.FullName 'build.json') -Encoding UTF8
[pscustomobject]$info | Format-List
Write-Host "Results: $($out.FullName)"
if (!$PresentMon) { return }

foreach ($scenario in 'idle','normal','heavy') {
    $runs = if ($scenario -eq 'heavy') { 1 } else { 3 }
    $null = Read-Host "$scenario ($runs x 60s). Press Enter to launch. Keep the game focused"
    $game = Start-Process -FilePath $exe.FullName -PassThru
    try {
        foreach ($run in 1..$runs) {
            if ($game.HasExited) { throw 'SampleGame exited during capture.' }
            $path = Join-Path $out.FullName ('{0}_{1:00}.csv' -f $scenario, $run)
            & $PresentMon --process_name SampleGame.exe --delay 5 --timed 60 --terminate_after_timed --output_file $path
            if ($LASTEXITCODE -ne 0) { throw "PresentMon failed: $LASTEXITCODE" }
            $summary = Measure-Frames $path $game.Id
            $summary | Export-Csv (Join-Path $out.FullName 'summary.csv') -NoTypeInformation -Append -Encoding UTF8
            $summary | Format-List
        }
    } finally {
        if (!$game.HasExited) {
            $null = $game.CloseMainWindow()
            if (!$game.WaitForExit(5000)) { throw 'Please close SampleGame manually.' }
        }
    }
}
