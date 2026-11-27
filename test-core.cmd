@echo off
setlocal
cd /d "%~dp0"
set "VSWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
if not exist "%VSWHERE%" (
    echo Visual Studio Installer / vswhere.exe was not found.
    exit /b 1
)
if not exist "test-output\core" mkdir "test-output\core"
"%VSWHERE%" -latest -version "[17.0,19.0)" -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath > "test-output\core\vs-location.txt"
for /f "usebackq tokens=*" %%I in ("test-output\core\vs-location.txt") do set "SHOP_VS=%%I"
if not defined SHOP_VS (
    echo Install the Desktop development with C++ workload first.
    exit /b 1
)
call "%SHOP_VS%\Common7\Tools\VsDevCmd.bat" -arch=x64 -host_arch=x64
if errorlevel 1 exit /b 1
if not exist "test-output\core" mkdir "test-output\core"
pushd "test-output\core"
cl /nologo /std:c++17 /EHsc /utf-8 /W4 /WX /MT /DNOMINMAX ..\..\ShoppingMall\ShopStore.cpp ..\..\ShoppingMall\FileStorage.cpp ..\..\ShoppingMall\PasswordHash.cpp ..\..\tests\ShopStoreTests.cpp /Fe:ShopStoreTests.exe
if errorlevel 1 (
    popd
    exit /b 1
)
ShopStoreTests.exe
set "SHOP_RESULT=%ERRORLEVEL%"
popd
exit /b %SHOP_RESULT%
