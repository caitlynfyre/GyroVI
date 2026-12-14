# Makes release\GyroVI-<version>.zip from a finished Release build. Extract it into the folder with vise_core.dll.
$ErrorActionPreference = 'Stop'
$root = Split-Path $PSScriptRoot
$version = [regex]::Match((Get-Content "$root\CMakeLists.txt" -Raw), 'VERSION (\d+\.\d+\.\d+) LANGUAGES').Groups[1].Value
$asi = "$root\build\Release\gyro-aim.asi"
$text = [Text.Encoding]::ASCII.GetString([IO.File]::ReadAllBytes($asi))
if (-not $text.Contains($version)) { throw "gyro-aim.asi does not say $version" }
if ($text -match '[A-Z]:\\Users\\') { throw 'gyro-aim.asi contains a path from this PC' }
$out = "$root\release"
$stage = "$out\stage"
if (Test-Path $stage) { Remove-Item $stage -Recurse -Force }
New-Item -ItemType Directory "$stage\plugins\gyro-aim" -Force | Out-Null
Copy-Item $asi "$stage\plugins"
Copy-Item "$root\LICENSE" "$stage\plugins\gyro-aim\LICENSE.txt"
$parts = foreach ($f in 'vise\LICENSE', 'motion\GamepadMotion-LICENSE', 'minhook\LICENSE.txt') { "==== $f ====`r`n" + (Get-Content "$root\third_party\$f" -Raw) }
Set-Content "$stage\plugins\gyro-aim\THIRD-PARTY.txt" ($parts -join "`r`n") -Encoding utf8
$zip = "$out\GyroVI-$version.zip"
if (Test-Path $zip) { Remove-Item $zip }
Compress-Archive "$stage\*" $zip
Remove-Item $stage -Recurse -Force
"$((Get-FileHash $zip).Hash.ToLower())  GyroVI-$version.zip" | Set-Content "$zip.sha256" -Encoding ascii
Write-Output $zip
