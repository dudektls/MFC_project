@echo off
setlocal
cd /d "%~dp0"
set "VSWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
if not exist "%VSWHERE%" exit /b 1
if not exist "test-output\ui" mkdir "test-output\ui"
"%VSWHERE%" -latest -version "[17.0,18.0)" -products * -requires Microsoft.VisualStudio.Component.VC.ATLMFC -property installationPath > "test-output\ui\vs-location.txt"
for /f "usebackq tokens=*" %%I in ("test-output\ui\vs-location.txt") do set "SHOP_VS=%%I"
if not defined SHOP_VS (
    echo Install Visual Studio 2022 C++ and MFC first.
    exit /b 1
)
call "%SHOP_VS%\Common7\Tools\VsDevCmd.bat" -arch=x64 -host_arch=x64
if errorlevel 1 exit /b 1
if not exist "test-output\ui" mkdir "test-output\ui"
pushd "test-output\ui"
rc /nologo /c65001 /i ..\..\ShoppingMall /fo UiTests.res ..\..\ShoppingMall\ShoppingMall.rc
if errorlevel 1 goto failed
cl /nologo /std:c++17 /EHsc /utf-8 /W4 /WX /MT /O2 /D_WINDOWS /DUNICODE /D_UNICODE /DNOMINMAX /D_WIN32_WINNT=0x0A00 /DSHOP_UI_TESTS ..\..\ShoppingMall\ShopStore.cpp ..\..\ShoppingMall\FileStorage.cpp ..\..\ShoppingMall\PasswordHash.cpp ..\..\ShoppingMall\MembershipDlg.cpp ..\..\ShoppingMall\ShoppingMallDlg.cpp ..\..\tests\MfcUiTests.cpp UiTests.res /Fe:ShopUiTests.exe /link /SUBSYSTEM:WINDOWS /ENTRY:wWinMainCRTStartup /MANIFEST:EMBED /MANIFESTINPUT:..\..\ShoppingMall\app.manifest Comctl32.lib Shell32.lib Ole32.lib Uuid.lib
if errorlevel 1 goto failed
ShopUiTests.exe
set "SHOP_RESULT=%ERRORLEVEL%"
if exist ui-tests-result.txt type ui-tests-result.txt
popd
exit /b %SHOP_RESULT%
:failed
popd
exit /b 1
