param([string]$LogDir = 'artifacts/handover/prompt13')

$ErrorActionPreference = 'Continue'
$root = (Resolve-Path (Join-Path $PSScriptRoot '..\..')).Path
Set-Location -LiteralPath $root
$output = Join-Path $root $LogDir
New-Item -ItemType Directory -Force -Path $output | Out-Null

$pioCommand = Get-Command pio -ErrorAction SilentlyContinue
$pio = if ($pioCommand) { $pioCommand.Source } else {
    Join-Path $env:USERPROFILE '.platformio\penv\Scripts\pio.exe'
}
if (-not (Test-Path -LiteralPath $pio)) { throw "PlatformIO not found. Install PlatformIO or add pio to PATH." }
$gcc = Get-Command gcc -ErrorAction SilentlyContinue
if (-not $gcc -and $env:SNAPDOOR_WINLIBS_BIN) {
    $env:PATH = "$env:SNAPDOOR_WINLIBS_BIN;$env:PATH"
    $gcc = Get-Command gcc -ErrorAction SilentlyContinue
}
if (-not $gcc) { throw "Native GCC not found. Add WinLibs mingw64\bin to PATH or set SNAPDOOR_WINLIBS_BIN for this session." }
$env:PATH = "$(Split-Path -Parent $gcc.Source);$env:PATH"

$jobs = @(
    @{Name='build_esp32cam'; Args=@($pio,'run','-e','esp32cam')},
    @{Name='build_hw_test'; Args=@($pio,'run','-e','esp32cam_hw_test')},
    @{Name='profile_isolation'; Args=@('python','-I','scripts/handover/verify_profile_isolation.py')},
    @{Name='native_all'; Args=@($pio,'test','-e','native')},
    @{Name='mock_server'; Args=@('python','-I','-m','unittest','discover','-s','tools/mock_cloud/tests','-v')},
    @{Name='cloud_adapter'; Args=@('python','-I','tools/cloud_adapter_integration/test_adapter_mock.py')},
    @{Name='sync_integration'; Args=@('python','-I','tools/sync_integration/test_sync_mock.py')},
    @{Name='remote_integration'; Args=@('python','-I','tools/remote_control_integration/test_remote_mock.py')},
    @{Name='traceability'; Args=@('python','-I','scripts/gen_traceability.py')},
    @{Name='handover_verify_old_snapshot'; Args=@('python','-I','qc/prompt12_1/verify_handover.py')}
)
$results = @()
foreach ($job in $jobs) {
    $started = Get-Date -Format o
    $log = Join-Path $output ($job.Name + '.log')
    & $job.Args[0] @($job.Args[1..($job.Args.Count-1)]) *> $log
    $code = $LASTEXITCODE
    $results += [pscustomobject]@{name=$job.Name; command=($job.Args -join ' '); started=$started; exit_code=$code; log=$log}
    $results | ConvertTo-Json -Depth 3 | Set-Content -LiteralPath (Join-Path $output 'results.json') -Encoding utf8
    Write-Output "$($job.Name): exit $code"
}

$compileLog = Join-Path $output 'qc_compile.log'
& g++ -std=gnu++17 -Wall -Wextra -Iinclude -Isrc -I.pio/libdeps/native/ArduinoJson/src qc/prompt12/qc_faults.cpp src/storage/PendingStore.cpp src/hardware/CameraFrame.cpp src/services/RemoteControl.cpp -o (Join-Path $output 'qc_faults.exe') *> $compileLog
$compileCode = $LASTEXITCODE
$results += [pscustomobject]@{name='qc_compile';command='g++ qc/prompt12/qc_faults.cpp + product sources';started=(Get-Date -Format o);exit_code=$compileCode;log=$compileLog}
if ($compileCode -eq 0) {
    $qcLog = Join-Path $output 'qc_faults.log'
    & (Join-Path $output 'qc_faults.exe') *> $qcLog
    $results += [pscustomobject]@{name='qc_faults';command='qc_faults.exe';started=(Get-Date -Format o);exit_code=$LASTEXITCODE;log=$qcLog}
    Write-Output "qc_faults: exit $LASTEXITCODE"
}
$results | ConvertTo-Json -Depth 3 | Set-Content -LiteralPath (Join-Path $output 'results.json') -Encoding utf8
$oldSnapshot = $results | Where-Object { $_.name -eq 'handover_verify_old_snapshot' }
if ($oldSnapshot.exit_code -ne 0) {
    Write-Warning "Historical Prompt 12.1 snapshot verifier exited $($oldSnapshot.exit_code); review its log and Prompt 13 change_manifest.csv."
}
$failed = @($results | Where-Object {
    $_.exit_code -ne 0 -and $_.name -ne 'handover_verify_old_snapshot'
})
if ($failed.Count -gt 0) {
    throw "Required handover checks failed: $(($failed.name) -join ', ')"
}
