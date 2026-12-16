# Paketoi Kotiruutu.exe kansioon: Qt:n tarvittavat osat ja MSVC-ajonaikainen kirjasto exen viereen.
# Sama CI:ssä ja paikallisesti (Ullakon mallin mukaan).
#   pwsh scripts/paketoi.ps1 -Exe build/Release/Kotiruutu.exe -Kohde dist
param([Parameter(Mandatory)][string]$Exe, [Parameter(Mandatory)][string]$Kohde)
$ErrorActionPreference = 'Stop'
New-Item -ItemType Directory -Force $Kohde | Out-Null
Copy-Item $Exe $Kohde
$kohdeExe = Join-Path $Kohde (Split-Path $Exe -Leaf)
windeployqt --release --no-translations --no-system-d3d-compiler --no-system-dxc-compiler --no-opengl-sw `
    --no-compiler-runtime --skip-plugin-types tls,networkinformation,generic,iconengines $kohdeExe
if ($LASTEXITCODE -ne 0) { throw "windeployqt failed" }

# MSVC-ajonaikainen kirjasto: ilman sitä ohjelma ei käynnisty koneella, jolta Visual C++ -paketti puuttuu.
$vswhere = "${env:ProgramFiles(x86)}\Microsoft Visual Studio\Installer\vswhere.exe"
$vs = & $vswhere -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
$crt = Get-ChildItem "$vs\VC\Redist\MSVC\*\x64\Microsoft.VC*.CRT" -Directory | Sort-Object FullName | Select-Object -Last 1
if (-not $crt) { throw "MSVC runtime not found under $vs" }
Copy-Item "$($crt.FullName)\msvcp140*.dll", "$($crt.FullName)\vcruntime140*.dll" $Kohde
