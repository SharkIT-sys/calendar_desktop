param(
    [string]$OutputDirectory = (Join-Path $PSScriptRoot '..\docs\images')
)

$ErrorActionPreference = 'Stop'
Add-Type -AssemblyName System.Drawing
$outputPath = (Resolve-Path -LiteralPath $OutputDirectory).Path
$fullPath = Join-Path $outputPath 'full-size'
New-Item -ItemType Directory -Force -Path $fullPath | Out-Null

function Save-Preview([string]$Source, [string]$Destination, [int]$Width) {
    $image = [Drawing.Image]::FromFile($Source)
    try {
        $previewWidth = [Math]::Min($Width, $image.Width)
        $previewHeight = [int][Math]::Round($image.Height * $previewWidth / $image.Width)
        $bitmap = [Drawing.Bitmap]::new($previewWidth, $previewHeight)
        $graphics = [Drawing.Graphics]::FromImage($bitmap)
        try {
            $graphics.CompositingMode = [Drawing.Drawing2D.CompositingMode]::SourceCopy
            $graphics.InterpolationMode = [Drawing.Drawing2D.InterpolationMode]::HighQualityBicubic
            $graphics.PixelOffsetMode = [Drawing.Drawing2D.PixelOffsetMode]::HighQuality
            $graphics.DrawImage($image, 0, 0, $previewWidth, $previewHeight)
            $bitmap.Save($Destination, [Drawing.Imaging.ImageFormat]::Png)
        } finally { $graphics.Dispose(); $bitmap.Dispose() }
    } finally { $image.Dispose() }
}

foreach ($name in @('vista-compacta.png', 'vista-mes.png', 'vista-semana.png', 'vista-dia.png', 'vista-ano.png')) {
    Save-Preview (Join-Path $outputPath "themes\original\$name") (Join-Path $outputPath $name) 260
}
foreach ($name in @('detalle-tiempo.png', 'cabecera-personalizada.png', 'galeria-temas.png', 'galeria-mes.png', 'galeria-semana.png', 'galeria-dia.png', 'galeria-ano.png')) {
    $fullFile = Join-Path $fullPath $name
    # Migrate existing full-resolution captures once; subsequent gallery runs
    # write fresh full-size images directly into this directory.
    if (-not (Test-Path -LiteralPath $fullFile)) {
        Copy-Item -LiteralPath (Join-Path $outputPath $name) -Destination $fullFile
    }
    $width = if ($name.StartsWith('galeria-')) { 640 } else { 260 }
    Save-Preview $fullFile (Join-Path $outputPath $name) $width
}
Write-Output 'Generated 260 px screenshot previews and 640 px comparison previews; full-size captures preserved.'
