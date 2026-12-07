$ErrorActionPreference = 'Stop'
Set-Location $PSScriptRoot
New-Item -ItemType Directory -Force Recordings | Out-Null
$sdsServer = Get-Command sdsio-server.exe -ErrorAction SilentlyContinue
if (-not $sdsServer) {
    $candidates = @(Get-ChildItem "$env:USERPROFILE/.vscode/extensions/arm.cmsis-sds-*/tools/sdsio-server.exe")
    if ($candidates.Count -ne 1) { throw 'Activate the CMSIS SDS environment so sdsio-server.exe is on PATH.' }
    $sdsExecutable = $candidates[0].FullName
} else { $sdsExecutable = $sdsServer.Source }
& $sdsExecutable -c CDA-ToF.sdsio.yml --write-flush-records 0
exit $LASTEXITCODE
