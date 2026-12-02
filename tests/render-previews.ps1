param(
    [string]$WindhawkDirectory = (Join-Path ${env:ProgramFiles} 'Windhawk'),
    [string]$OutputDirectory = (Join-Path $PSScriptRoot '..\docs\images'),
    [switch]$AllThemes,
    [ValidateSet('original', 'original-light', 'google-light', 'google-dark', 'apple-light', 'apple-dark', 'acrylic', 'dock', 'classic-xp', 'rose-pine', 'outlook-light', 'outlook-dark')]
    [string]$Theme = 'original',
    [ValidateRange(300, 1200)][int]$Width = 390,
    [ValidateRange(390, 1100)][int]$Height = 520,
    [ValidateRange(96, 192)][int]$Dpi = 144,
    [ValidateRange(0, 100)][int]$Opacity = 100,
    [ValidateSet('background', 'total')][string]$OpacityMode = 'background',
    [ValidateRange(12, 48)][int]$ClockSize = 28,
    [ValidateRange(10, 28)][int]$DateSize = 16,
    [ValidateRange(10, 28)][int]$WeatherSize = 14,
    [switch]$WeatherCard,
    [ValidateSet('locale', 'monday', 'tuesday', 'wednesday', 'thursday', 'friday', 'saturday', 'sunday')]
    [string]$WeekStart = 'monday',
    [ValidatePattern('^(auto|#[A-Fa-f0-9]{6})$')][string]$ClockColor = 'auto',
    [ValidatePattern('^(auto|#[A-Fa-f0-9]{6})$')][string]$DateColor = 'auto',
    [ValidateRange(0, 1100)][int]$MaximumHeight = 0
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
    $themes = if ($AllThemes) { @('original', 'original-light', 'google-light', 'google-dark', 'apple-light', 'apple-dark', 'acrylic', 'dock', 'classic-xp', 'rose-pine', 'outlook-light', 'outlook-dark') } else { @($Theme) }
    foreach ($theme in $themes) {
        $themeDirectory = if ($AllThemes) { Join-Path $outputPath $theme } else { $outputPath }
        if (-not (Test-Path -LiteralPath $themeDirectory)) {
            New-Item -ItemType Directory -Path $themeDirectory | Out-Null
        }
        Write-Output "Theme: $theme ($Width x $Height at $Dpi DPI)"
        $cardMode = if ($WeatherCard) { 'card' } else { 'label' }
        & $executable $themeDirectory $theme $Width $Height $Dpi $Opacity $OpacityMode $ClockSize $DateSize $WeatherSize $cardMode $ClockColor $DateColor $MaximumHeight $WeekStart
        if ($LASTEXITCODE -ne 0) { throw "Ha fallado la generación de las capturas ($theme)." }
    }
} finally {
    if (Test-Path -LiteralPath $executable) { Remove-Item -LiteralPath $executable }
    if (@(Get-ChildItem -LiteralPath $buildDirectory -Force).Count -eq 0) {
        Remove-Item -LiteralPath $buildDirectory
    }
}
