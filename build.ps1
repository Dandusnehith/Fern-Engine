# Build script for Fernhollow
# Sets up Visual Studio environment and configures CMake

$vsPath = "C:\Program Files\Microsoft Visual Studio\18\Community"
$vsDevCmd = Join-Path $vsPath "Common7\Tools\LaunchDevCmd.bat"

if (Test-Path $vsDevCmd) {
    Write-Host "Loading Visual Studio environment..."
    cmd /c "`"$vsDevCmd`" -arch=amd64 && cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=Debug"
} else {
    Write-Host "Visual Studio environment not found, trying direct cmake..."
    cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=Debug
}