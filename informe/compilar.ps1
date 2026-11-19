[CmdletBinding()]
param(
    [string]$MainFile,
    [string]$OutputDirectory,
    [string]$TectonicPath = $env:TECTONIC_BIN
)

$ErrorActionPreference = 'Stop'
Set-StrictMode -Version Latest

if ([string]::IsNullOrWhiteSpace($MainFile)) {
    $MainFile = Join-Path $PSScriptRoot 'main.tex'
}
if ([string]::IsNullOrWhiteSpace($OutputDirectory)) {
    $OutputDirectory = Join-Path $PSScriptRoot 'build'
}

# Tectonic resuelve las pasadas y la bibliografia sin instalar TeX Live.
# Las rutas de cada PC se reciben por PATH o TECTONIC_BIN; no van al Git.
if ([string]::IsNullOrWhiteSpace($TectonicPath)) {
    $engine = Get-Command tectonic -CommandType Application -ErrorAction SilentlyContinue
    if ($null -eq $engine) {
        throw 'No se encontro Tectonic. Agregalo al PATH o defini TECTONIC_BIN con la ruta a tectonic.exe. Ver README.md.'
    }
    $TectonicPath = $engine.Source
}

$mainPath = (Resolve-Path -LiteralPath $MainFile).Path
$outPath = [System.IO.Path]::GetFullPath($OutputDirectory)
New-Item -ItemType Directory -Path $outPath -Force | Out-Null

# Los input y las figuras se resuelven desde el directorio del main.
Push-Location (Split-Path -Parent $mainPath)
try {
    & $TectonicPath --synctex --keep-logs --keep-intermediates --outdir $outPath $mainPath
    if ($LASTEXITCODE -ne 0) {
        throw "Tectonic termino con codigo $LASTEXITCODE. Revisar build/main.log."
    }
} finally {
    Pop-Location
}
