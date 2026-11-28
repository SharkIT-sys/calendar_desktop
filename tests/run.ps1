param(
    [string]$WindhawkDirectory = (Join-Path ${env:ProgramFiles} 'Windhawk')
)

$ErrorActionPreference = 'Stop'
$compiler = Join-Path $WindhawkDirectory 'Compiler\bin\clang++.exe'
$flagsPath = Join-Path $WindhawkDirectory 'Compiler\compile_flags.txt'
$sourcePath = Join-Path $PSScriptRoot 'calendar-import.cpp'
$buildDirectory = Join-Path $env:TEMP ('calendar-desktop-tests-' + [Guid]::NewGuid().ToString('N'))
$testExecutable = Join-Path $buildDirectory 'calendar-import.exe'

if (-not (Test-Path -LiteralPath $compiler)) {
    throw 'No se encuentra el compilador de Windhawk. Indica su carpeta con -WindhawkDirectory.'
}

New-Item -ItemType Directory -Path $buildDirectory | Out-Null
try {
    $compileFlags = @(Get-Content -LiteralPath $flagsPath)
    & $compiler @compileFlags -Wall -Wextra -Wno-unused-parameter -Wno-missing-field-initializers `
        -static $sourcePath -o $testExecutable -lgdi32 -luser32 -lwinhttp
    if ($LASTEXITCODE -ne 0) { throw 'Ha fallado la compilacion de las pruebas.' }
    & $testExecutable
    if ($LASTEXITCODE -ne 0) { throw 'Han fallado las pruebas del calendario.' }
} finally {
    if (Test-Path -LiteralPath $testExecutable) { Remove-Item -LiteralPath $testExecutable }
    if (@(Get-ChildItem -LiteralPath $buildDirectory -Force).Count -eq 0) {
        Remove-Item -LiteralPath $buildDirectory
    }
}
