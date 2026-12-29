# PowerShell 7 on Windows. Synthetic data only, in a fresh directory.
[CmdletBinding()]
param([switch] $ComponentsOnly)
$ErrorActionPreference = 'Stop'
$build = (Resolve-Path -LiteralPath (Join-Path $PSScriptRoot '..\build')).Path
$folder = Join-Path $build ('smoke-' + [guid]::NewGuid().ToString('N'))
[void][IO.Directory]::CreateDirectory($folder)
Add-Type -AssemblyName System.Drawing

function Get-SyntheticJpeg([int]$width, [int]$height) {
    $bmp = [Drawing.Bitmap]::new($width, $height)
    $canvas = [Drawing.Graphics]::FromImage($bmp)
    $stream = [IO.MemoryStream]::new()
    try {
        $canvas.Clear([Drawing.Color]::SteelBlue)
        $canvas.FillRectangle([Drawing.Brushes]::Orange,0,0,($width / 2),($height / 3))
        $bmp.Save($stream, [Drawing.Imaging.ImageFormat]::Jpeg)
        return ,$stream.ToArray()
    } finally {
        $canvas.Dispose()
        $stream.Dispose()
        $bmp.Dispose()
    }
}
function Write-Field([int]$Tag,[int]$Type,[int]$Count,[long]$Value) {
    $writer.Write([uint16]$Tag)
    $writer.Write([uint16]$Type)
    $writer.Write([uint32]$Count)
    $writer.Write([uint32]$Value)
}
function Write-Fixture([string]$path,[int]$rotation,[bool]$withLarge) {
    $stream = [IO.File]::Open($path,[IO.FileMode]::CreateNew)
    $writer = [IO.BinaryWriter]::new($stream)
    try {
        $writer.Write([uint32]0x002a4949)
        $writer.Write([uint32]8)
        $writer.Write([uint16]5)
        Write-Field 0x010f 2 5 160
        Write-Field 0x0112 3 1 $rotation
        Write-Field 0x014a 4 1 172
        Write-Field 0x0201 4 1 256
        Write-Field 0x0202 4 1 $small.Length
        $writer.Write([uint32]80)
        $stream.Position = 80
        $writer.Write([uint16]1)
        Write-Field 0x0103 3 1 6
        $writer.Write([uint32]108)
        $stream.Position = 108
        $writer.Write([uint16]2)
        Write-Field 0x0201 4 1 (256+$small.Length)
        Write-Field 0x0202 4 1 $large.Length
        $writer.Write([uint32]0)
        $stream.Position = 160
        $writer.Write([Text.Encoding]::ASCII.GetBytes('SONY'))
        $stream.Position = 256
        $writer.Write($small)
        if ($withLarge) { $writer.Write($large) }
    } finally {
        $writer.Dispose()
    }
}

$small = Get-SyntheticJpeg 480 320
$large = Get-SyntheticJpeg 2400 1600
$check = Join-Path $build 'Check.exe'
$extract = Join-Path $build 'CheckExtract.exe'
foreach ($orientation in @(1, 6, 8)) {
    foreach ($full in @($true, $false)) {
        $file = Join-Path $folder "example-$orientation-$full.ARW"
        Write-Fixture $file $orientation $full
        $original = (Get-FileHash -LiteralPath $file).Hash
        $jpg = $file + '.jpg'
        $info = & $extract $file $jpg
        if ($LASTEXITCODE -ne 0) { throw "Extract failed for $file" }
        $expected = if ($full) {
            if ($orientation -eq 1) { '2400 x 1600, large' } else { '1600 x 2400, large' }
        } else {
            if ($orientation -eq 1) { '480 x 320, fallback' } else { '320 x 480, fallback' }
        }
        if ($info -ne $expected) { throw "Expected $expected. Got $info" }
        $inputBytes = if ($full) { ,$large } else { ,$small }
        $result = [IO.File]::ReadAllBytes($jpg)
        if ($result[30] -ne $orientation -or $result.Length -ne $inputBytes.Length+36 -or
            [Convert]::ToBase64String($result,38,($result.Length-38)) -cne
            [Convert]::ToBase64String($inputBytes,2,($inputBytes.Length-2))) {
            throw 'Unexpected orientation or changes to JPEG image data'
        }
        $output = & $check large $file
        $output
        if ($LASTEXITCODE -ne 0) { throw "Preview failed for $file" }
        $expectedThumb = if ($orientation -eq 1) { '256x171' } else { '171x256' }
        if (($output -join ' ') -notmatch $expectedThumb) { throw 'Thumbnail aspect ratio changed' }
        if ((Get-FileHash -LiteralPath $file).Hash -ne $original) { throw 'Original changed' }
    }
}
$bad = Join-Path $folder 'truncated.ARW'
[IO.File]::WriteAllBytes($bad,[byte[]](73,73,42,0,255,255,255,255))
& $extract $bad ($bad+'.jpg')
if ($LASTEXITCODE -ne 5) { throw 'Truncated fixture was not rejected correctly' }
if (!$ComponentsOnly) {
    $installer = Join-Path $build 'ARW-Preview-Setup-x64.exe'
    $p = Start-Process -FilePath $installer -ArgumentList '--self-test' -WindowStyle Hidden -Wait -PassThru
    if ($p.ExitCode -ne 0) { throw "Installer self-test failed with code $($p.ExitCode)" }
}
foreach ($entry in [IO.Directory]::EnumerateFiles($folder)) { [IO.File]::Delete($entry) }
[IO.Directory]::Delete($folder,$false)
Write-Host 'All smoke tests passed.'
exit 0
