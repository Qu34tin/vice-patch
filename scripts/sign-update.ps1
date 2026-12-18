<#
.SYNOPSIS
  Signs a release for the in-game updater (see docs/UPDATING.md).

.EXAMPLE
  scripts\sign-update.ps1 -NewKey
  Makes the signing key once and prints the public half for src/features/update/config.h.

.EXAMPLE
  scripts\sign-update.ps1 -Name "Vice Patch" -Version 0.1.1 -Files build\dist\VicePatch.dll -Out dist [-Notes "a few lines about the release"]
  Writes update.json, update.json.sig and the files (each named <file>.upd) to dist. Upload all of them to the release.
  -Notes may also be one text per language, which the page shows in the player's language (English when there is none):
  -Notes @{ en = 'Fixes the Exit row.'; 'pt-BR' = 'Corrige a linha Sair.' }
#>
param(
    [switch]$NewKey,
    [string]$Name,
    [string]$Version,
    [string[]]$Files,
    $Notes,   # a text, or a hashtable of one text per locale: @{ en = '...'; 'pt-BR' = '...' }
    [string]$Out = 'dist',
    [string]$KeyFile = (Join-Path $env:USERPROFILE '.hexabyss\update-key.json')
)
$ErrorActionPreference = 'Stop'
Add-Type -AssemblyName System.Security
$curve = [System.Security.Cryptography.ECCurve]::CreateFromFriendlyName('nistP256')
function ToHex([byte[]]$b) { ($b | ForEach-Object { $_.ToString('x2') }) -join '' }
function FromHex([string]$s) { , [byte[]]($s -split '(?<=\G..)(?=.)' | ForEach-Object { [Convert]::ToByte($_, 16) }) }

if ($NewKey) {
    if (Test-Path $KeyFile) { throw "$KeyFile already exists. Delete it only if you mean to replace the key: every mod built with the old public key stops accepting updates." }
    $ec = [System.Security.Cryptography.ECDsa]::Create($curve)
    $p = $ec.ExportParameters($true)
    New-Item -ItemType Directory -Force (Split-Path $KeyFile) | Out-Null
    @{ d = ToHex $p.D; x = ToHex $p.Q.X; y = ToHex $p.Q.Y } | ConvertTo-Json | Set-Content -Encoding ascii $KeyFile
    Write-Host "Private key saved to $KeyFile. Back it up and never put it in a repository."
    $pub = (ToHex $p.Q.X) + (ToHex $p.Q.Y)
    Write-Host "Public key for config.h:"
    Write-Host ('    ' + (($pub -split '(?<=\G..)(?=.)' | ForEach-Object { '0x' + $_ }) -join ', '))
    return
}

if (-not ($Name -and $Version -and $Files)) { throw 'Give -Name, -Version and -Files (or -NewKey).' }
$k = Get-Content $KeyFile -Raw | ConvertFrom-Json
$params = New-Object System.Security.Cryptography.ECParameters
$params.Curve = $curve
$params.D = FromHex $k.d
$point = New-Object System.Security.Cryptography.ECPoint   # a struct: it is filled here and then assigned whole
$point.X = FromHex $k.x
$point.Y = FromHex $k.y
$params.Q = $point
$ec = [System.Security.Cryptography.ECDsa]::Create($params)

New-Item -ItemType Directory -Force $Out | Out-Null
$entries = foreach ($f in $Files) {
    $leaf = Split-Path $f -Leaf
    $asset = "$leaf.upd"
    Copy-Item $f (Join-Path $Out $asset) -Force
    $bytes = [IO.File]::ReadAllBytes((Resolve-Path $f))
    [ordered]@{ name = $leaf; asset = $asset; sha256 = (Get-FileHash $f -Algorithm SHA256).Hash.ToLower(); size = $bytes.Length }
}
$doc = [ordered]@{ name = $Name; version = $Version; tag = "v$Version"; files = @($entries) }
if ($Notes) {
    $texts = if ($Notes -is [System.Collections.IDictionary]) { @($Notes.Values) } else { @($Notes) }
    if ($Notes -is [System.Collections.IDictionary] -and $Notes.Count -gt 16) { throw 'At most 16 languages of notes.' }
    foreach ($t in $texts) { if (([string]$t).Length -gt 600) { throw 'Notes are limited to 600 characters each.' } }
    $doc['notes'] = $Notes
}
$manifest = $doc | ConvertTo-Json -Depth 4
$data = (New-Object System.Text.UTF8Encoding($false)).GetBytes($manifest)
[IO.File]::WriteAllBytes((Join-Path (Resolve-Path $Out) 'update.json'), $data)
$hash = [System.Security.Cryptography.SHA256]::Create().ComputeHash($data)
$sig = $ec.SignHash($hash)   # r then s, 32 bytes each
if ($sig.Length -ne 64) { throw "Unexpected signature length $($sig.Length)" }
[IO.File]::WriteAllBytes((Join-Path (Resolve-Path $Out) 'update.json.sig'), $sig)
Write-Host "Wrote update.json, update.json.sig and $($Files.Count) file(s) to $Out"
