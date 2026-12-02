$ErrorActionPreference = 'Stop'
Push-Location -LiteralPath $PSScriptRoot
try {
    $resource = Join-Path ([System.IO.Path]::GetTempPath()) ("DeadShift-" + [guid]::NewGuid() + ".res")
    windres DeadShift.rc -O coff -o $resource
    if ($LASTEXITCODE -ne 0) { throw 'Resource compilation failed.' }
    g++ -std=c++1z -O2 -Wall -Wextra -Wpedantic -static -mwindows main.cpp $resource -o DeadShift.exe -lwinmm -lgdi32 -lgdiplus -lole32 -lopengl32
    if ($LASTEXITCODE -ne 0) { throw 'Dead Shift build failed.' }
} finally {
    if ($resource -and (Test-Path -LiteralPath $resource)) { Remove-Item -LiteralPath $resource }
    Pop-Location
}
