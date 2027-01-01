# Builds the EXEpress 6 installer and a zip from release/RelWithDebInfo (run build-local-vs18.cmd first).
[CmdletBinding()]
param(
    [string] $PackageVersion = '0.5.1c',
    [string] $ExepressDir = "${env:ProgramFiles(x86)}\OPTPiX\EXEpress 6"
)
$ErrorActionPreference = 'Stop'

$Root = Split-Path -Parent $PSScriptRoot
$Release = Join-Path $Root 'release'
$Plugin = Join-Path $Release 'RelWithDebInfo\source-dock'
$Stage = Join-Path $Release 'exepress'
$Cab = Join-Path $Release 'OBS-Source-Dock.cab'
$Exe = Join-Path $Release "OBS-Source-Dock-$PackageVersion.exe"
$Zip = Join-Path $Release "OBS-Source-Dock-$PackageVersion.zip"

foreach ( $File in 'source-dock.dll', 'data\manifest.json', 'data\locale\en-US.ini' ) {
    if ( ! ( Test-Path "$Plugin\$File" ) ) { throw "$Plugin\$File not found. Run build-local-vs18.cmd first." }
}

foreach ( $Old in $Stage, $Cab, $Exe, $Zip ) {
    if ( Test-Path $Old ) { Remove-Item $Old -Recurse -Force }
}
New-Item -ItemType Directory -Path $Stage | Out-Null
Copy-Item "$Plugin\*" $Stage -Recurse
Copy-Item "$Root\LICENSE" "$Stage\LICENSE.txt"

# The zip is for portable OBS: extract into its "plugins" folder.
New-Item -ItemType Directory -Path "$Release\zip" -Force | Out-Null
Copy-Item $Stage "$Release\zip\source-dock" -Recurse
Compress-Archive -Path "$Release\zip\source-dock" -DestinationPath $Zip
Remove-Item "$Release\zip" -Recurse -Force

Copy-Item "$PSScriptRoot\cleanup-legacy.cmd" $Stage

function Invoke-Tool([string] $Path, [string[]] $Arguments) {
    $Process = Start-Process -FilePath $Path -ArgumentList $Arguments -Wait -PassThru
    if ( $Process.ExitCode -ne 0 ) { throw "$Path failed with exit code $($Process.ExitCode)" }
}
Invoke-Tool "$ExepressDir\epcomp.exe" @('/silent', "`"$Stage`"", "`"$Cab`"")
# EXEpress needs absolute paths, so build from a copy of the settings with them filled in.
$Ini = Join-Path $Release 'OBS-SourceDock.build.ini'
$Settings = Get-Content "$PSScriptRoot\OBS-SourceDock.ini" -Encoding unicode | ForEach-Object {
    if ( $_ -like 'SrcArchiveFile=*' ) { "SrcArchiveFile=$Cab" }
    elseif ( $_ -like 'DstExeFile=*' ) { "DstExeFile=$Exe" }
    else { $_ }
}
Set-Content $Ini $Settings -Encoding unicode
Invoke-Tool "$ExepressDir\EXEpress.exe" @("`"$Ini`"")
if ( ! ( Test-Path $Exe ) ) { throw "EXEpress did not create $Exe" }

Get-Item $Exe, $Zip | Select-Object Name, Length
