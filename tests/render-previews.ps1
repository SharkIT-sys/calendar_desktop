param(
    [string]$WindhawkDirectory = (Join-Path ${env:ProgramFiles} 'Windhawk'),
    [string]$OutputDirectory = (Join-Path $PSScriptRoot '..\docs\images')
)

$ErrorActionPreference = 'Stop'
$compiler = Join-Path $WindhawkDirectory 'Compiler\bin\clang++.exe'
$flagsPath = Join-Path $WindhawkDirectory 'Compiler\compile_flags.txt'
$sourcePath = Join-Path $PSScriptRoot 'render-previews.cpp'
$buildDirectory = Join-Path $env:TEMP ('calendar-desktop-previews-' + [Guid]::NewGuid().ToString('N'))
$executable = Join-Path $buildDirectory 'render-previews.exe'

if (-not (Test-Path -LiteralPath $compiler)) { throw 'No se encuentra el compilador de Windhawk.' }
$outputPath = (Resolve-Path -LiteralPath $OutputDirectory).Path
New-Item -ItemType Directory -Path $buildDirectory | Out-Null
try {
    $compileFlags = @(Get-Content -LiteralPath $flagsPath)
    & $compiler @compileFlags -Wall -Wextra -Wno-unused-parameter -Wno-missing-field-initializers `
        -static -municode $sourcePath -o $executable -lgdi32 -luser32 -lwinhttp -lshell32 -lgdiplus
    if ($LASTEXITCODE -ne 0) { throw 'Ha fallado la compilación de las capturas.' }
    & $executable $outputPath
    if ($LASTEXITCODE -ne 0) { throw 'Ha fallado la generación de las capturas.' }
} finally {
    if (Test-Path -LiteralPath $executable) { Remove-Item -LiteralPath $executable }
    if (@(Get-ChildItem -LiteralPath $buildDirectory -Force).Count -eq 0) {
        Remove-Item -LiteralPath $buildDirectory
    }
}
