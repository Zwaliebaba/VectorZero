param(
  [ValidateSet('Debug', 'Release')][string] $Configuration = 'Debug',
  [string] $Output = (Join-Path ([IO.Path]::GetTempPath()) 'VectorZero-NativePreview')
)
$ErrorActionPreference = 'Stop'
$root = (Resolve-Path (Join-Path $PSScriptRoot '..\..')).Path
$vswhere = "${env:ProgramFiles(x86)}\Microsoft Visual Studio\Installer\vswhere.exe"
$install = & $vswhere -latest -products * -property installationPath
if (-not $install) { throw 'Visual Studio was not found.' }
$devcmd = Join-Path $install 'Common7\Tools\VsDevCmd.bat'
cmd /c "`"$devcmd`" -arch=amd64 -host_arch=amd64 -no_logo && set" | ForEach-Object {
  if ($_ -match '^([^=]+)=(.*)$') { [Environment]::SetEnvironmentVariable($Matches[1], $Matches[2], 'Process') }
}
Push-Location $root
try {
  # The solution owns all engine/game libraries and compiles the embedded shipping shaders.
  & msbuild VectorZero.slnx /p:Configuration=$Configuration /p:Platform=x64 /m /v:minimal /nologo
  if ($LASTEXITCODE -ne 0) { throw 'Solution build failed.' }
  New-Item -ItemType Directory -Force $Output | Out-Null
  $Output = (Resolve-Path $Output).Path
  $flags = @('/nologo', '/std:c++latest', '/permissive-', '/W4', '/WX', '/fp:precise', '/EHsc', '/utf-8', '/arch:AVX2', '/DVECTOR_ZERO_NATIVE_PREVIEW')
  if ($Configuration -eq 'Debug') { $flags += @('/MDd', '/D_DEBUG', '/Od') }
  else { $flags += @('/MD', '/DNDEBUG', '/O2') }
  $libraries = @('GameApp', 'GameLogic', 'CommonLogic', 'NeuronClient', 'NeuronServer', 'NeuronCore')
  $includes = $libraries | ForEach-Object { '/I' + (Join-Path $root $_) }
  $archives = $libraries | ForEach-Object { Join-Path $root "x64\$Configuration\$_.lib" }
  $compiler = Join-Path $env:VCToolsInstallDir 'bin\Hostx64\x64\cl.exe'
  $result = & $compiler @flags @includes "/Fo$Output\" "/Fe$Output\NativeDriver.exe" `
    Tools\ScreenPreview\Driver.cpp Tools\ScreenPreview\NativePreview.cpp @archives 2>&1
  $code = $LASTEXITCODE
  $result | ForEach-Object { Write-Output $_ }
  if ($code -ne 0) {
    $result | Select-String '(error|warning)\s+[A-Z]+\d+' | ForEach-Object { Write-Output "::error::$($_.Line)" }
    throw 'Native preview compilation failed.'
  }
  $smoke = & $compiler @flags @includes "/Fo$Output\" "/Fe$Output\ApplicationSmoke.exe" Tools\ScreenPreview\ApplicationSmoke.cpp user32.lib 2>&1
  $code = $LASTEXITCODE
  $smoke | ForEach-Object { Write-Output $_ }
  if ($code -ne 0) {
    $smoke | Select-String '(error|warning)\s+[A-Z]+\d+' | ForEach-Object { Write-Output "::error::$($_.Line)" }
    throw 'Application smoke compilation failed.'
  }

} finally { Pop-Location }
