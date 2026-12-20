# Lance tous les tests console du projet : construit le workspace, puis execute
# tests.exe et rend son code de sortie (0 = tout passe).
#
#   powershell -ExecutionPolicy Bypass -File tests\lancer_tests.ps1
#
# A lancer avant chaque fusion.
$ErrorActionPreference = "Stop"
$racine = Split-Path -Parent $PSScriptRoot
Push-Location $racine
try {
    jenga build --toolchain llvm-mingw
    if ($LASTEXITCODE -ne 0) {
        Write-Host "ECHEC : le build ne passe pas." -ForegroundColor Red
        exit 1
    }
    & ".\Build\Bin\Debug-Windows\tests\tests.exe"
    $code = $LASTEXITCODE
    if ($code -eq 0) {
        Write-Host "OK : tous les tests passent." -ForegroundColor Green
    } else {
        Write-Host "ECHEC : tests.exe a rendu le code $code (voir tests/src pour sa signification)." -ForegroundColor Red
    }
    exit $code
} finally {
    Pop-Location
}
