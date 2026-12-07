$ErrorActionPreference = 'Stop'
Set-Location $PSScriptRoot
Start-Transcript -Path "$PSScriptRoot\resultado-compilacao.txt" -Force
try {
  $sdk = Join-Path $PSScriptRoot 'sdk'
  $env:Path = "$sdk\mingw64\bin;$sdk\qt\bin;$sdk\cmake\bin;$sdk\ninja;$sdk\assimp\bin;$sdk\python;$env:Path"
  function Run($exe, [string[]]$arguments) {
    & $exe @arguments
    if ($LASTEXITCODE -ne 0) { throw "$exe failed: $LASTEXITCODE" }
  }
  Get-CimInstance Win32_Processor | Select-Object Name,NumberOfCores
  Get-CimInstance Win32_VideoController | Select-Object Name,DriverVersion
  Get-CimInstance Win32_ComputerSystem | Select-Object TotalPhysicalMemory
  Run 'cmake' @('-S','.','-B','build-win','-G','Ninja','-DCMAKE_BUILD_TYPE=Release',"-DCMAKE_PREFIX_PATH=$sdk/qt;$sdk/assimp;$sdk/glm",'-DCMAKE_CXX_COMPILER=g++','-DDSP_MANUAL_WINDOWS_DEPLOY=ON')
  Run 'cmake' @('--build','build-win','--parallel','2')
  $env:QT_PLUGIN_PATH = "$sdk\qt\plugins"
  Run 'ctest' @('--test-dir','build-win','--output-on-failure')
  Run 'cmake' @('--install','build-win','--prefix',"$PSScriptRoot/staging/DSP-Windows-x64")
  $bin = "$PSScriptRoot\staging\DSP-Windows-x64\bin"
  Run 'windeployqt' @('--release','--compiler-runtime',"$bin\DSP.exe")
  Get-ChildItem "$sdk\assimp\bin" -Filter *.dll | Copy-Item -Destination $bin
  Compress-Archive -Path "$PSScriptRoot\staging\DSP-Windows-x64" -DestinationPath "$PSScriptRoot\DSP-Windows-x64.zip" -Force
} finally { Stop-Transcript }
