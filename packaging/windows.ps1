# Run from the repository root on a clean Windows x64 runner with GCC and WiX 3.
$ErrorActionPreference = 'Stop'
$PSNativeCommandUseErrorActionPreference = $true
New-Item -ItemType Directory -Path build,build/dist,build/portable -Force | Out-Null
windres packaging/chinar.rc -O coff -o build/chinar-icon.o
gcc -std=c11 -O2 -Wall -Wextra -Werror -static -s -Isrc src/lexer.c src/parser.c src/compiler.c src/vm.c cli/main.c build/chinar-icon.o -o build/chinar.exe -lm
$version = (.\build\chinar.exe --version).Split(' ')[1]
if ($version -notmatch '^\d+\.\d+\.\d+$') { throw 'Invalid Chinar version' }
$name = "chinar-$version-windows-x64"
$wix = Join-Path $env:WIX 'bin'
& "$wix\candle.exe" -nologo -arch x64 "-dVersion=$version" -out build\chinar.wixobj packaging\windows.wxs
& "$wix\light.exe" -nologo -ext WixUIExtension -out "build\dist\$name.msi" -spdb build\chinar.wixobj

Copy-Item -LiteralPath build/chinar.exe,examples -Destination build/portable -Recurse -Force
Compress-Archive -Path build/portable/* -DestinationPath "build/dist/$name.zip" -Force
Write-Output "Created $name.msi and $name.zip"
