param(
    [string]$WindhawkDirectory = (Join-Path ${env:ProgramFiles} 'Windhawk'),
    [string]$OutputDirectory = (Join-Path $PSScriptRoot '..\docs\images'),
    [switch]$ComposeOnly
)

$ErrorActionPreference = 'Stop'
Add-Type -AssemblyName System.Drawing
if (-not (Test-Path -LiteralPath $OutputDirectory)) {
    New-Item -ItemType Directory -Path $OutputDirectory | Out-Null
}
$outputPath = (Resolve-Path -LiteralPath $OutputDirectory).Path
$themesPath = Join-Path $outputPath 'themes'
$fullPath = Join-Path $outputPath 'full-size'
New-Item -ItemType Directory -Force -Path $fullPath | Out-Null
New-Item -ItemType Directory -Force -Path $themesPath | Out-Null
$renderScript = Join-Path $PSScriptRoot 'render-previews.ps1'
$names = @('vista-compacta.png', 'vista-mes.png', 'vista-semana.png', 'vista-dia.png', 'vista-ano.png')
$themes = @('original', 'original-light', 'google-light', 'google-dark', 'apple-light', 'apple-dark', 'acrylic', 'dock', 'classic-xp', 'rose-pine', 'outlook-light', 'outlook-dark')
$labels = @('Original', 'Original claro', 'Google Calendar claro', 'Google Calendar oscuro', 'Apple Calendar claro', 'Apple Calendar oscuro', 'Acrylic (simulado)', 'Dock flotante', 'Clásico XP', 'Rosé Pine', 'Outlook claro', 'Outlook oscuro')

# The real GDI renderer supplies all screenshots. The gallery only scales and
# arranges these PNGs; it never redraws or fabricates the application's UI.
if (-not $ComposeOnly) {
    & $renderScript -WindhawkDirectory $WindhawkDirectory -OutputDirectory $themesPath -AllThemes
    foreach ($name in $names) {
        Copy-Item -LiteralPath (Join-Path (Join-Path $themesPath 'original') $name) -Destination (Join-Path $outputPath $name) -Force
    }

    $temporaryPath = Join-Path $env:TEMP ('calendar-desktop-gallery-' + [Guid]::NewGuid().ToString('N'))
    New-Item -ItemType Directory -Path $temporaryPath | Out-Null
    try {
        & $renderScript -WindhawkDirectory $WindhawkDirectory -OutputDirectory $temporaryPath -WeatherCard
        Copy-Item -LiteralPath (Join-Path $temporaryPath 'vista-compacta.png') -Destination (Join-Path $fullPath 'detalle-tiempo.png') -Force
        & $renderScript -WindhawkDirectory $WindhawkDirectory -OutputDirectory $temporaryPath -Width 500 -ClockSize 32 -DateSize 18 -WeatherSize 16 -ClockColor '#32CD32' -DateColor '#FF9800'
        Copy-Item -LiteralPath (Join-Path $temporaryPath 'vista-compacta.png') -Destination (Join-Path $fullPath 'cabecera-personalizada.png') -Force
    } finally {
        foreach ($name in $names) {
            $temporaryFile = Join-Path $temporaryPath $name
            if (Test-Path -LiteralPath $temporaryFile) { Remove-Item -LiteralPath $temporaryFile }
        }
        if (@(Get-ChildItem -LiteralPath $temporaryPath -Force).Count -eq 0) {
            Remove-Item -LiteralPath $temporaryPath
        }
    }

}
foreach ($viewName in $names) {
    $previewHeights = @()
    foreach ($theme in $themes) {
        $picture = [Drawing.Image]::FromFile((Join-Path (Join-Path $themesPath $theme) $viewName))
        try { $previewHeights += [int][Math]::Round($picture.Height * 390.0 / $picture.Width) }
        finally { $picture.Dispose() }
    }
    $cellHeight = ($previewHeights | Measure-Object -Maximum).Maximum + 44
    $sheet = [Drawing.Bitmap]::new(1242, $cellHeight * [int][Math]::Ceiling($themes.Count / 3.0))
    $graphics = [Drawing.Graphics]::FromImage($sheet)
    $font = [Drawing.Font]::new('Segoe UI', 13, [Drawing.FontStyle]::Regular, [Drawing.GraphicsUnit]::Point)
    try {
        $graphics.Clear([Drawing.Color]::FromArgb(39, 45, 56))
        $graphics.InterpolationMode = [Drawing.Drawing2D.InterpolationMode]::HighQualityBicubic
        $graphics.PixelOffsetMode = [Drawing.Drawing2D.PixelOffsetMode]::HighQuality
        for ($index = 0; $index -lt $themes.Count; $index++) {
            $left = ($index % 3) * 414 + 12
            $top = [int][Math]::Floor($index / 3) * $cellHeight
            $graphics.DrawString($labels[$index], $font, [Drawing.Brushes]::White, $left, $top + 7)
            $picture = [Drawing.Image]::FromFile((Join-Path (Join-Path $themesPath $themes[$index]) $viewName))
            try { $graphics.DrawImage($picture, $left, $top + 32, 390, $previewHeights[$index]) }
            finally { $picture.Dispose() }
        }
        $galleryName = if ($viewName -eq 'vista-compacta.png') { 'galeria-temas.png' } else { $viewName.Replace('vista-', 'galeria-') }
        $sheet.Save((Join-Path $fullPath $galleryName), [Drawing.Imaging.ImageFormat]::Png)
    } finally { $font.Dispose(); $graphics.Dispose(); $sheet.Dispose() }
}
& (Join-Path $PSScriptRoot 'render-readme-previews.ps1') -OutputDirectory $outputPath
if ($ComposeOnly) { Write-Output 'Composed five comparison galleries from the existing theme previews.' }
else { Write-Output 'Generated five views, 60 theme/view previews, five comparison galleries, weather details and custom header.' }
