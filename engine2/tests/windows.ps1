#requires -Version 5.1
# Run from a trusted copy of the script. The installed client needs no source tree.
[CmdletBinding()]
param(
    [string]$InstallDir,
    [string]$ResultsRoot = [IO.Path]::GetTempPath(),
    [string]$Sizes = '960x640,1920x1080',
    [ValidateRange(10, 3600)][int]$TimeoutSeconds = 300,
    [switch]$PayloadOnly,
    [switch]$PackageOnly,
    [switch]$LegacyGL,
    [switch]$Benchmark,
    [switch]$AuditModels
)

Set-StrictMode -Version Latest
$ErrorActionPreference = 'Stop'
$windowsHost = [Environment]::OSVersion.Platform -eq [PlatformID]::Win32NT
if ($PackageOnly -and $PayloadOnly) { throw 'Choose either -PackageOnly or -PayloadOnly.' }
if (-not $InstallDir) {
    if (-not $windowsHost) { throw 'Supply -InstallDir for a portable build.' }
    $InstallDir = Join-Path $env:LOCALAPPDATA 'AuroraTideline'
}
$root = (Resolve-Path -LiteralPath $InstallDir).ProviderPath
$name = 'Tideline-' + (Get-Date -Format 'yyyyMMdd-HHmmss') + '-' + [Guid]::NewGuid().ToString('N').Substring(0, 8)
$run = [IO.Directory]::CreateDirectory((Join-Path $ResultsRoot $name)).FullName
$summary = Join-Path $run 'results.txt'

function Write-TidelineResult([string]$Message) {
    Add-Content -LiteralPath $summary -Value $Message -Encoding UTF8
    Write-Host $Message
}

function Test-TidelinePackage {
    $files = @('tideline.exe','tideline-server.exe','tide-balance.exe')
    if ($LegacyGL) {
        $files += 'SDL2.dll','SDL2_ttf.dll'
        if (Test-Path -LiteralPath (Join-Path $root 'tide-chart.dll')) {
            $files += 'tide-chart.dll','SDL3.dll'
        }
    } else {
        $files += 'SDL3.dll','SDL3_ttf.dll'
    }
    foreach ($file in $files) {
        $reader = [IO.BinaryReader]::new([IO.File]::OpenRead((Join-Path $root $file)))
        try {
            $reader.BaseStream.Position = 60
            $reader.BaseStream.Position = $reader.ReadUInt32()
            if ($reader.ReadUInt32() -ne 0x4550 -or $reader.ReadUInt16() -ne 0x8664) {
                throw "Expected Windows x64 executable or DLL in $file"
            }
        } finally {
            $reader.Dispose()
        }
    }
    if ($PackageOnly -and !$LegacyGL) {
        foreach ($file in 'SDL3-LICENSE.txt','SDL3_ttf-LICENSE.txt') {
            if (!(Test-Path -LiteralPath (Join-Path $root $file) -PathType Leaf)) { throw "Missing $file" }
        }
        foreach ($file in 'SDL2.dll','SDL2_ttf.dll','tide-chart.dll') {
            if (Test-Path -LiteralPath (Join-Path $root $file)) { throw "Obsolete renderer file $file" }
        }
    }
    Write-TidelineResult "PASS Windows x64 files $($files -join ', ')"
}

# Keep the expected list independent of the installer. Counting files alone
# misses a substituted or renamed cue. The original WAVs include LIST chunks.
function Get-TidelineCues {
    'Score/Build-120bpm-8bars', 'Score/Battle-120bpm-16bars', 'Score/Crossing', 'Score/Ridge'
    'Effects/Main-gun', 'Effects/Foundry-door', 'Effects/Ashfall', 'Effects/Surf', 'Effects/Gust', 'Effects/Flyby'
    foreach ($cue in 'select','ready','move','flank','target','fire','damaged','clear') { "Voices/Bastion/$cue" }
    foreach ($cue in 'select','alert','move','cross','cover','contact','attack','secure') { "Voices/Rifle-team/$cue" }
    foreach ($cue in 'select','takeoff','move','coast','target','attack','break','return') { "Voices/Kestrel/$cue" }
    foreach ($n in 0..95) { "Radio/$n" }
    'Radio/construction'
    'Radio/promoted'
    foreach ($n in 0..19) { "Radio/story$n" }
}

function Test-TidelineWave([string]$Cue) {
    $path = Join-Path $root "assets/audio/$Cue.wav"
    $reader = [IO.BinaryReader]::new([IO.File]::OpenRead($path))
    try {
        $stream = $reader.BaseStream
        if ($reader.ReadUInt32() -ne 0x46464952 -or $reader.ReadUInt32() + 8 -ne $stream.Length -or
            $reader.ReadUInt32() -ne 0x45564157) { throw "Malformed RIFF/WAVE file $Cue" }
        $channels = 0
        $size = 0
        while ($stream.Position -lt $stream.Length) {
            $chunk = $reader.ReadUInt32()
            $length = $reader.ReadUInt32()
            $next = $stream.Position + $length + ($length % 2)
            if ($next -gt $stream.Length) { throw "Truncated WAV chunk in $Cue" }
            if ($chunk -eq 0x20746D66) { # fmt
                if ($length -lt 16 -or $reader.ReadUInt16() -ne 1) { throw "Expected PCM in $Cue" }
                $channels = $reader.ReadUInt16()
                if ($channels -notin 1,2 -or $reader.ReadUInt32() -ne 32000 -or
                    $reader.ReadUInt32() -ne 64000 * $channels -or $reader.ReadUInt16() -ne 2 * $channels -or
                    $reader.ReadUInt16() -ne 16) { throw "Invalid sample format in $Cue" }
            }
            if ($chunk -eq 0x61746164) { $size = $length } # data
            $stream.Position = $next
        }
        if (!$channels -or !$size -or $size % (2 * $channels)) { throw "No complete PCM data in $Cue" }
        $seconds = $size / (64000 * $channels)
        $loops = @{'Score/Build-120bpm-8bars'=16; 'Score/Battle-120bpm-16bars'=32; 'Score/Crossing'=64; 'Score/Ridge'=48}
        if ($loops.ContainsKey($Cue) -and $seconds -ne $loops[$Cue]) { throw "Wrong loop length for $Cue" }
    } finally {
        $reader.Dispose()
    }
    [pscustomobject]@{
        Cue = $Cue
        Channels = $channels
        Seconds = $seconds
        SHA256 = (Get-FileHash -LiteralPath $path -Algorithm SHA256).Hash
    }
}

function Invoke-TidelineCheck([string]$Mode, [string]$Size) {
    $label = "$Mode-$Size"
    $log = Join-Path $run "$label.log"
    if (Test-Path -LiteralPath $log) { throw 'Duplicate size for the same check' }
    # Relative profile names avoid quoting and non-ASCII argv issues in GUI
    # executables. SDL resolves game assets relative to the actual executable.
    $start = [Diagnostics.ProcessStartInfo]::new()
    $start.FileName = $client
    $start.WorkingDirectory = $run
    $start.Arguments = "--no-updates --$Mode --size $Size --profile $label"
    $start.UseShellExecute = $false
    $start.RedirectStandardOutput = $true
    $start.RedirectStandardError = $true
    $start.EnvironmentVariables['TIDELINE_CI'] = '1'
    if ($windowsHost -and !$LegacyGL -and !$env:TIDELINE_LEGACY_MAP) {
        $start.EnvironmentVariables['TIDELINE_REQUIRE_GPU_MAP'] = '1'
    }
    $process = [Diagnostics.Process]::Start($start)
    try {
        $stdout = $process.StandardOutput.ReadToEndAsync()
        $stderr = $process.StandardError.ReadToEndAsync()
        $finished = $process.WaitForExit($TimeoutSeconds * 1000)
        if (!$finished) {
            $process.Kill()
            $process.WaitForExit()
        }
        $text = $stdout.Result
        @($start.Arguments, $text, $stderr.Result, "Exit $($process.ExitCode)") |
            Set-Content -LiteralPath $log -Encoding UTF8
        if (!$finished) { throw "Timeout after $TimeoutSeconds seconds" }
        if ($process.ExitCode -ne 0) { throw "Exit $($process.ExitCode)" }
        if ($windowsHost -and !$LegacyGL) {
            if ($text -notmatch '(?m)^Battlefield \| SDL3 GPU \| direct3d12 \| .+') {
                throw 'Missing native Direct3D 12 battlefield report'
            }
            if ($Mode -eq 'smoke' -and !$env:TIDELINE_LEGACY_MAP -and
                $text -notmatch '(?m)^Tactical GPU \| direct3d12\s*$') {
                throw 'Missing Direct3D 12 map report'
            }
        }
        if ($text -notmatch '(?m)^Audio (\S+) \| PCM (\d+)/(\d+)') { throw 'Missing audio device report' }
        $backend = $Matches[1]
        if ([int]$Matches[2] -ne $cues.Count -or [int]$Matches[3] -ne $cues.Count) {
            throw "Incomplete bank, SDL loaded $($Matches[2]) of $($cues.Count)"
        }
        if ($windowsHost -and $backend -in 'unavailable','dummy','disk') { throw "No live audio device ($backend)" }
        if ($Mode -eq 'battle-benchmark') {
            if ($text -notmatch 'Tick 300, (\d+ survivors, hash \d+)') { throw 'Missing tick 300 result' }
            $result = $Matches[1]
            if ($script:battle -and $result -ne $script:battle) { throw 'Simulation differs across sizes' }
            $script:battle = $result
            if ($text -notmatch '900 frames, .+ FPS, p95 ([\d.]+) ms') { throw 'Missing frame times' }
            $p95 = [double]::Parse($Matches[1], [Globalization.CultureInfo]::InvariantCulture)
            Write-TidelineResult "$label p95 $p95 ms, $result"
            if ($p95 -ge 16.7) { Write-TidelineResult "PERFORMANCE TARGET MISSED $label" }
        } elseif ($text -notmatch '(?m)^PASS ') {
            throw 'Client returned no PASS marker'
        }
        if ($Mode -like 'smoke*') {
            $images = @(Get-ChildItem -LiteralPath (Join-Path $run $label) -File -Filter '*.bmp')
            if (!$images.Count) { throw 'No captured frame' }
        }
        Write-TidelineResult "PASS $label, SDL audio $backend"
    } finally {
        $process.Dispose()
    }
}

Write-TidelineResult "Evidence in $run"
Write-TidelineResult "Install $root"
Write-TidelineResult "OS $([Environment]::OSVersion.VersionString) PowerShell $($PSVersionTable.PSVersion)"
Write-TidelineResult "SDL video override $env:SDL_VIDEODRIVER, audio override $env:SDL_AUDIODRIVER"
$failures = 0
$script:battle = ''
try {
    $cues = @(Get-TidelineCues)
    $rows = foreach ($cue in $cues) {
        try { Test-TidelineWave $cue }
        catch {
            ++$failures
            Write-TidelineResult "FAIL $cue $($_.Exception.Message)"
        }
    }
    $rows | Export-Csv -LiteralPath (Join-Path $run 'audio.csv') -NoTypeInformation -Encoding UTF8
    Write-TidelineResult "$(@($rows).Count) of $($cues.Count) required audio clips validated"
    if ($PackageOnly -or ($windowsHost -and !$PayloadOnly)) { Test-TidelinePackage }
    if (!$PayloadOnly -and !$PackageOnly) {
        $client = Join-Path $root $(if ($windowsHost) { 'tideline.exe' } else { 'tideline' })
        Write-TidelineResult "Client SHA256 $((Get-FileHash -LiteralPath $client -Algorithm SHA256).Hash)"
        $modes = @('smoke', 'smoke-teams', 'smoke-harbor', 'smoke-campaign')
        if ($Benchmark) { $modes += 'battle-benchmark' }
        foreach ($entry in $Sizes.Split(',')) {
            $size = $entry.Trim()
            if ($size -cnotmatch '^[0-9]{3,4}x[0-9]{3,4}$') { throw "Invalid size $size" }
            foreach ($mode in $modes) {
                try { Invoke-TidelineCheck $mode $size }
                catch {
                    ++$failures
                    Write-TidelineResult "FAIL $mode-$size $($_.Exception.Message)"
                }
            }
        }
        if ($AuditModels) { Invoke-TidelineCheck 'audit-models' '1440x810' }
    }
} catch {
    ++$failures
    Write-TidelineResult "FAIL $($_.Exception.Message)"
}
if ($failures) { throw "$failures checks failed. See $summary" }
if ($PayloadOnly) { Write-TidelineResult 'Audio payload only. Client not launched.' }
elseif ($PackageOnly) { Write-TidelineResult 'Windows package and audio checked. Client not launched.' }
else { Write-TidelineResult 'Functional checks complete. Review manual checklist and performance separately.' }
