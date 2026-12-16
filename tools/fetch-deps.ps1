# Downloads the third-party libraries into .deps/ with PowerShell, for networks
# where CMake's own download fails (e.g. behind a filtering proxy).
# CMake uses .deps/<name> automatically when it exists. Safe to run again.
#
#   .\tools\fetch-deps.ps1

$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot
$depsDir = Join-Path $root '.deps'

$deps = @(
    @{
        Name   = 'googletest'
        Url    = 'https://github.com/google/googletest/archive/refs/tags/v1.18.0.zip'
        Sha256 = '63B9C77751A5B8F492486005F67533FDC58682B67476FCB91650BE5958D5195A'
    }
    @{
        Name   = 'raylib'
        Url    = 'https://github.com/raysan5/raylib/archive/refs/tags/6.2.zip'
        Sha256 = '7A0BC2D6AD385F244FAC2947F9584520B654FB4FB7D6575856247F323CECB63A'
    }
    @{
        Name   = 'nlohmann_json'
        Url    = 'https://github.com/nlohmann/json/archive/refs/tags/v3.12.0.zip'
        Sha256 = '34660B5E9A407195D55E8DA705ED26CC6D175CE5A6B1FB957E701FB4D5B04022'
    }
)

New-Item -ItemType Directory -Force $depsDir | Out-Null

foreach ($dep in $deps) {
    $target = Join-Path $depsDir $dep.Name
    $stamp = Join-Path $target '.fetched-from'
    if ((Test-Path $stamp) -and ((Get-Content $stamp) -eq $dep.Url)) {
        Write-Host "$($dep.Name): already present"
        continue
    }

    $zip = Join-Path $depsDir "$($dep.Name).zip"
    Write-Host "$($dep.Name): downloading $($dep.Url)"
    Invoke-WebRequest -Uri $dep.Url -OutFile $zip -UseBasicParsing

    $hash = (Get-FileHash $zip -Algorithm SHA256).Hash
    if ($hash -ne $dep.Sha256) {
        Remove-Item $zip
        throw "$($dep.Name): SHA256 mismatch (expected $($dep.Sha256), got $hash)"
    }

    # The zip holds a single top-level folder (e.g. googletest-1.18.0); unpack and rename it.
    $tmp = Join-Path $depsDir "$($dep.Name).tmp"
    if (Test-Path $tmp) { Remove-Item -Recurse -Force $tmp }
    Expand-Archive $zip -DestinationPath $tmp
    if (Test-Path $target) { Remove-Item -Recurse -Force $target }
    Move-Item (Get-ChildItem $tmp -Directory | Select-Object -First 1).FullName $target
    Remove-Item -Recurse -Force $tmp
    Remove-Item $zip
    Set-Content $stamp $dep.Url
    Write-Host "$($dep.Name): ready in .deps\$($dep.Name)"
}
