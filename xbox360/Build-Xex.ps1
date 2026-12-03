param(
    [string]$XdkRoot = $env:XEDK,
    [string]$RuntimeRoot = (Join-Path $PSScriptRoot '..\..\Wii2Xenon\x360-runtime'),
    [string]$OutputDirectory = (Join-Path $PSScriptRoot 'build'),
    [switch]$SmokeMixedScene,
    [switch]$SmokeAudio
)

$ErrorActionPreference = 'Stop'
$XdkRoot = (Resolve-Path -LiteralPath $XdkRoot).Path
$runtime = (Resolve-Path -LiteralPath $RuntimeRoot).Path
$client = Join-Path $PSScriptRoot 'client'
$tools = Join-Path $XdkRoot 'bin\win32'
$output = (New-Item -ItemType Directory -Path $OutputDirectory -Force).FullName
$assets = (New-Item -ItemType Directory -Path (Join-Path $output 'assets') -Force).FullName
$objects = (New-Item -ItemType Directory -Path (Join-Path $env:TEMP ("wii2xenon-240p-" + [Guid]::NewGuid()))).FullName
$previousInclude = $env:INCLUDE
$previousLib = $env:LIB
Push-Location $objects
try {
    $env:INCLUDE = Join-Path $XdkRoot 'include\xbox'
    $extraHeaders = Join-Path $XdkRoot 'TechPreview\Jul12Compiler\include\xbox'
    if (Test-Path -LiteralPath $extraHeaders) { $env:INCLUDE += ";$extraHeaders" }
    $env:LIB = Join-Path $XdkRoot 'lib\xbox'

    & (Join-Path $runtime 'Build-Lib.ps1') -XdkRoot $XdkRoot -OutputDirectory $objects | Out-Host
    $compileFlags = @('/c', '/nologo', '/W3', '/Ox', '/DNDEBUG', '/D_XBOX', '/MT', '/GS-', '/GR-', '/TP', "/I$runtime")

    $clientDefines = @()
    if ($SmokeMixedScene) { $clientDefines += '/DWII2XENON_SMOKE_MIXED_SCENE' }
    if ($SmokeAudio) { $clientDefines += '/DWII2XENON_SMOKE_AUDIO' }
    & (Join-Path $tools 'cl.exe') @compileFlags @clientDefines "$client\main.cpp"
    if ($LASTEXITCODE) { throw "240p Test Suite compilation failed ($LASTEXITCODE)." }

    & (Join-Path $tools 'link.exe') /NOLOGO /OUT:Test240p.exe /INCREMENTAL:NO /MANIFEST:NO '/STACK:262144,262144' /OPT:REF /OPT:ICF /RELEASE main.obj Wii2Xenon.lib xapilib.lib d3d9.lib d3dx9.lib xgraphics.lib xboxkrnl.lib xnet.lib xaudio2.lib xact3.lib x3daudio.lib xmcore.lib vcomp.lib
    if ($LASTEXITCODE) { throw "Xbox 360 linking failed ($LASTEXITCODE)." }

    & (Join-Path $tools 'imagexex.exe') /out:Test240p.xex Test240p.exe
    if ($LASTEXITCODE) { throw "XEX generation failed ($LASTEXITCODE)." }

    $sourceAssets = Join-Path $PSScriptRoot 'assets'
    Get-ChildItem -LiteralPath $sourceAssets -Filter '*.png' -File |
        Where-Object Name -ne 'grayramp.png' | Copy-Item -Destination $assets

    Copy-Item -LiteralPath (Join-Path $sourceAssets 'diagnostic-mesh.obj') -Destination $assets

    # D3DX on Xbox 360 does not load the indexed Gray Ramp PNG in this path.
    Add-Type -AssemblyName System.Drawing
    $indexedRamp = [Drawing.Bitmap]::new((Join-Path $sourceAssets 'grayramp.png'))
    try {
        $bounds = [Drawing.Rectangle]::new(0, 0, $indexedRamp.Width, $indexedRamp.Height)
        $rgbRamp = $indexedRamp.Clone($bounds, [Drawing.Imaging.PixelFormat]::Format24bppRgb)
        try {
            $rgbRamp.Save((Join-Path $assets 'grayramp.png'), [Drawing.Imaging.ImageFormat]::Png)
        } finally {
            $rgbRamp.Dispose()
        }
    } finally {
        $indexedRamp.Dispose()
    }

    Copy-Item -LiteralPath 'Test240p.xex', 'Wii2Xenon.lib' -Destination $output
    Write-Output (Join-Path $output 'Test240p.xex')
} finally {
    Pop-Location
    $env:INCLUDE = $previousInclude
    $env:LIB = $previousLib
}
