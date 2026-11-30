param(
    [string]$WindhawkDirectory = (Join-Path ${env:ProgramFiles} 'Windhawk'),
    [ValidateSet('x86', 'x64')]
    [string[]]$Architecture = @('x86', 'x64')
)

$ErrorActionPreference = 'Stop'
$compiler = Join-Path $WindhawkDirectory 'Compiler\bin\clang++.exe'
$flagsPath = Join-Path $WindhawkDirectory 'Compiler\compile_flags.txt'
$sourcePath = Join-Path $PSScriptRoot 'calendar-import.cpp'
$buildDirectory = Join-Path $env:TEMP ('calendar-desktop-tests-' + [Guid]::NewGuid().ToString('N'))
$previousTestLanguage = $env:DESKTOP_CALENDAR_TEST_LANGUAGE

if (-not (Test-Path -LiteralPath $compiler)) {
    throw 'No se encuentra el compilador de Windhawk. Indica su carpeta con -WindhawkDirectory.'
}

New-Item -ItemType Directory -Path $buildDirectory | Out-Null
try {
    foreach ($target in $Architecture) {
        $compileFlags = @(Get-Content -LiteralPath $flagsPath)
        $targetIndex = [Array]::IndexOf($compileFlags, '-target')
        if ($targetIndex -lt 0) { throw 'No se encuentra la arquitectura en compile_flags.txt.' }
        $compileFlags[$targetIndex + 1] = if ($target -eq 'x86') { 'i686-w64-mingw32' } else { 'x86_64-w64-mingw32' }
        $testExecutable = Join-Path $buildDirectory "calendar-import-$target.exe"
        & $compiler @compileFlags -Wall -Wextra -Wno-unused-parameter -Wno-missing-field-initializers `
            -static $sourcePath -o $testExecutable -lgdi32 -luser32 -lwinhttp -lshell32
        if ($LASTEXITCODE -ne 0) { throw "Ha fallado la compilacion de las pruebas ($target)." }
        foreach ($language in @('en', 'es')) {
            $env:DESKTOP_CALENDAR_TEST_LANGUAGE = $language
            Write-Output "Running calendar tests: $target / $language"
            & $testExecutable
            if ($LASTEXITCODE -ne 0) { throw "Han fallado las pruebas del calendario ($target / $language)." }
        }
    }
} finally {
    $env:DESKTOP_CALENDAR_TEST_LANGUAGE = $previousTestLanguage
    foreach ($target in $Architecture) {
        $testExecutable = Join-Path $buildDirectory "calendar-import-$target.exe"
        if (Test-Path -LiteralPath $testExecutable) { Remove-Item -LiteralPath $testExecutable }
    }
    if (@(Get-ChildItem -LiteralPath $buildDirectory -Force).Count -eq 0) {
        Remove-Item -LiteralPath $buildDirectory
    }
}
