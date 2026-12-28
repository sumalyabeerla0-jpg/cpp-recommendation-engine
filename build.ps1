param(
    [Parameter(Mandatory=$true)]
    [string]$ConnectorDir
)

$ErrorActionPreference = "Stop"
$root = Split-Path -Parent $MyInvocation.MyCommand.Path
$build = Join-Path $root "build"

if (-not (Test-Path (Join-Path $ConnectorDir "include/mysqlx/xdevapi.h"))) {
    throw "Cannot find include/mysqlx/xdevapi.h under ConnectorDir: $ConnectorDir"
}

cmake -S $root -B $build -G "Visual Studio 18 2026" -A x64 "-DMYSQL_CONCPP_DIR=$ConnectorDir"
if ($LASTEXITCODE -ne 0) { throw "CMake configuration failed." }

cmake --build $build --config Release
if ($LASTEXITCODE -ne 0) { throw "Build failed." }

Write-Host "`nBuild complete. Run:"
Write-Host "  .\build\Release\recommendation_engine.exe"
