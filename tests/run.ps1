param([string]$Compiler='g++')
$ErrorActionPreference='Stop'
$compilerCommand=Get-Command $Compiler -ErrorAction SilentlyContinue
if (!$compilerCommand -and $Compiler -eq 'g++' -and (Test-Path 'C:/msys64/mingw64/bin/g++.exe')) {
  $compilerCommand=Get-Command 'C:/msys64/mingw64/bin/g++.exe'
}
if (!$compilerCommand) { throw 'g++ was not found; pass -Compiler with its path' }
$env:PATH="$(Split-Path $compilerCommand.Source);$env:PATH"
$binary=Join-Path $env:TEMP 'prdc-modbus-rtu-test.exe'
& $compilerCommand.Source -std=c++11 -Wall -Wextra -Werror "-I$PSScriptRoot/../src" "$PSScriptRoot/codec_test.cpp" -o $binary
if ($LASTEXITCODE -ne 0) { throw 'Modbus RTU test build failed' }
& $binary
if ($LASTEXITCODE -ne 0) { throw 'Modbus RTU tests failed' }
$streamBinary=Join-Path $env:TEMP 'prdc-modbus-rtu-stream-test.exe'
& $compilerCommand.Source -std=c++11 -Wall -Wextra -Werror "-I$PSScriptRoot/stubs" "-I$PSScriptRoot/../src" "$PSScriptRoot/stream_test.cpp" "$PSScriptRoot/../src/PRDC_ModbusRTU.cpp" -o $streamBinary
if ($LASTEXITCODE -ne 0) { throw 'Modbus RTU Stream test build failed' }
& $streamBinary
if ($LASTEXITCODE -ne 0) { throw 'Modbus RTU Stream tests failed' }
