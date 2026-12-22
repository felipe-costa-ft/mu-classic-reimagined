# Windows PowerShell 5.1+ / PowerShell 7. Run with the game closed.
[CmdletBinding(SupportsShouldProcess)]
param(
    [Parameter(Mandatory)][string]$Source,
    [Parameter(Mandatory)][string]$Target
)

Set-StrictMode -Version Latest
$ErrorActionPreference = 'Stop'

function Resolve-ClientData([string]$Path) {
    $root = Get-Item -LiteralPath $Path
    if ($root.Name -ne 'Data') {
        $root = Get-Item -LiteralPath (Join-Path $root.FullName 'Data')
    }
    if (!$root.PSIsContainer) { throw "Pasta Data invalida em $Path" }
    return $root.FullName
}

$sourceData = Resolve-ClientData $Source
$targetData = Resolve-ClientData $Target
if ($sourceData -eq $targetData) { throw 'Use clientes diferentes para origem e destino.' }

$assets = @(Import-Csv -LiteralPath (Join-Path $PSScriptRoot 'classic-assets.csv'))
if ($assets.Count -ne 43) { throw 'Manifesto incompleto.' }
$problems = @()
$files = @(foreach ($asset in $assets) {
    if ($asset.Destination -notin 'Interface/Classic099','ClassicHarbor','ClassicSelection' -or
        $asset.Folder -notin 'Interface','Object6','Logo' -or
        $asset.Name -notmatch '^[a-z0-9_]+\.(ozj|ozt|bmd)$' -or
        $asset.SHA256 -notmatch '^[0-9a-f]{64}$') {
        throw "Entrada invalida no manifesto: $($asset.Name)"
    }
    $folder = $asset.Destination
    $inputPath = Join-Path $sourceData "$($asset.Folder)/$($asset.Name)"
    $outputPath = Join-Path $targetData "$folder/$($asset.Name)"
    if (!(Test-Path -LiteralPath $inputPath -PathType Leaf)) {
        $problems += "Ausente: $inputPath"
    } elseif ((Get-FileHash -LiteralPath $inputPath -Algorithm SHA256).Hash -ne $asset.SHA256) {
        $problems += "Versao diferente da validada: $inputPath"
    } elseif (Test-Path -LiteralPath $outputPath) {
        if (!(Test-Path -LiteralPath $outputPath -PathType Leaf) -or
            (Get-FileHash -LiteralPath $outputPath -Algorithm SHA256).Hash -ne $asset.SHA256) {
            $problems += "Conflito no destino: $outputPath"
        }
    } else {
        [pscustomobject]@{ Source = $inputPath; Target = $outputPath; Hash = $asset.SHA256 }
    }
})
if ($problems.Count) { throw ($problems -join [Environment]::NewLine) }

if (!$files.Count) { Write-Output '43 arquivos ja instalados e verificados.'; return }
if ($PSCmdlet.ShouldProcess($targetData, "Instalar $($files.Count) arquivos da HUD, login e selecao")) {
    foreach ($file in $files) {
        [void][IO.Directory]::CreateDirectory([IO.Path]::GetDirectoryName($file.Target))
        [IO.File]::Copy($file.Source, $file.Target, $false)
        if ((Get-FileHash -LiteralPath $file.Target -Algorithm SHA256).Hash -ne $file.Hash) {
            throw "Falha na verificacao da copia: $($file.Target)"
        }
    }
    Write-Output "$($files.Count) copiados. 43 arquivos verificados."
}
