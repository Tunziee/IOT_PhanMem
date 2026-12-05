$ErrorActionPreference = 'Continue'
$root = (Resolve-Path (Join-Path $PSScriptRoot '..\..\..')).Path
Set-Location -LiteralPath $root
$pio = 'C:\Users\tayb1\.platformio\penv\Scripts\pio.exe'
$gccDir = 'C:\Users\tayb1\AppData\Local\Microsoft\WinGet\Packages\BrechtSanders.WinLibs.POSIX.UCRT_Microsoft.Winget.Source_8wekyb3d8bbwe\mingw64\bin'
if (Test-Path -LiteralPath $gccDir) { $env:PATH = "$gccDir;$env:PATH" }
$results = @()
$jobs = @(
    @{ Name='build_esp32cam'; Cmd=@($pio,'run','-e','esp32cam') },
    @{ Name='build_hw_test'; Cmd=@($pio,'run','-e','esp32cam_hw_test') },
    @{ Name='native_all'; Cmd=@($pio,'test','-e','native') },
    @{ Name='native_storage'; Cmd=@($pio,'test','-e','native','-f','test_native_storage') },
    @{ Name='native_sync'; Cmd=@($pio,'test','-e','native','-f','test_native_sync') },
    @{ Name='native_remote'; Cmd=@($pio,'test','-e','native','-f','test_native_remote_control') },
    @{ Name='native_pipeline'; Cmd=@($pio,'test','-e','native','-f','test_native_event_pipeline') },
    @{ Name='mock_server'; Cmd=@('python','-I','-m','unittest','discover','-s','tools/mock_cloud/tests','-v') },
    @{ Name='cloud_adapter'; Cmd=@('python','-I','tools/cloud_adapter_integration/test_adapter_mock.py') },
    @{ Name='sync_integration'; Cmd=@('python','-I','tools/sync_integration/test_sync_mock.py') },
    @{ Name='remote_integration'; Cmd=@('python','-I','tools/remote_control_integration/test_remote_mock.py') }
)
foreach ($job in $jobs) {
    $log = Join-Path $PSScriptRoot ($job.Name + '.log')
    $started = Get-Date -Format o
    & $job.Cmd[0] @($job.Cmd[1..($job.Cmd.Count-1)]) *> $log
    $code = $LASTEXITCODE
    $results += [pscustomobject]@{name=$job.Name; command=($job.Cmd -join ' '); started=$started; exit_code=$code; log=$log}
    $results | ConvertTo-Json -Depth 3 | Set-Content -LiteralPath (Join-Path $PSScriptRoot 'results.json') -Encoding utf8
    Write-Output "$($job.Name): exit $code"
}
