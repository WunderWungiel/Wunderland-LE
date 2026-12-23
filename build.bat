@echo off
:: SPDX-FileCopyrightText: 2026 Wunder Wungiel
:: SPDX-License-Identifier: GPL-3.0-or-later
:: build.bat - build WunderlandLE and package it as an unsigned .sis
::
:: Usage (from an SDK command prompt, project on the same drive as the SDK):
::   build.bat                 GCCE UREL with abld   (S60 3rd/5th Edition SDKs)  <- release builds
::   build.bat sbs             GCCE UREL with Raptor (Symbian^3 / Qt SDK)        <- compile check only
::   build.bat clean
::
:: Requires EPOCROOT (e.g. \Symbian\9.1\S60_3rd\) - set by "devices -setdefault" or the SDK env.
setlocal
set ROOT=%~dp0
if "%EPOCROOT%"=="" (
    echo EPOCROOT is not set. Run from an SDK command prompt or "devices -setdefault @..." first.
    exit /b 1
)

if /i "%1"=="clean" goto clean
:: abld returns success even when the link fails, and makesis would then
:: package the previous exe or DLL: delete them first and check that new ones are there.
set EXENAME=WunderlandLE_0xE4F76EAD.exe
set DLLNAME=WunderlandScheme_0xE4F76EAE.dll
if /i "%1"=="sbs" goto sbs

:abld
set PLATFORM=gcce
if exist "%EPOCROOT%epoc32\release\gcce\urel\%EXENAME%" del /q "%EPOCROOT%epoc32\release\gcce\urel\%EXENAME%"
if exist "%EPOCROOT%epoc32\release\gcce\urel\%DLLNAME%" del /q "%EPOCROOT%epoc32\release\gcce\urel\%DLLNAME%"
:: The 9.1 SDK has no import library for the SIS registry client: use ours (from the Symbian^3 SDK).
set LIBDIR=%EPOCROOT%epoc32\release\armv5\lib
if not exist "%LIBDIR%\sisregistryclient.dso" copy /y "%ROOT%lib\sisregistryclient.dso" "%LIBDIR%\sisregistryclient.dso" >nul || goto fail
if not exist "%LIBDIR%\sisregistryclient{000a0000}.dso" copy /y "%ROOT%lib\sisregistryclient.dso" "%LIBDIR%\sisregistryclient{000a0000}.dso" >nul || goto fail
:: Nor for the SW installer launcher: ours is made by elf2e32 from lib\swinstcliu.def.
copy /y "%ROOT%lib\swinstcli.dso" "%LIBDIR%\swinstcli.dso" >nul || goto fail
copy /y "%ROOT%lib\swinstcli.dso" "%LIBDIR%\swinstcli{000a0000}.dso" >nul || goto fail
pushd "%ROOT%group"
call bldmake bldfiles || goto fail
call .\abld.bat build gcce urel || goto fail
popd
goto package

:sbs
set PLATFORM=armv5
if exist "%EPOCROOT%epoc32\release\armv5\urel\%EXENAME%" del /q "%EPOCROOT%epoc32\release\armv5\urel\%EXENAME%"
if exist "%EPOCROOT%epoc32\release\armv5\urel\%DLLNAME%" del /q "%EPOCROOT%epoc32\release\armv5\urel\%DLLNAME%"
pushd "%ROOT%group"
call sbs -c arm.v5.urel.gcce4_4_1 || goto fail
popd
goto package

:package
set TARGET=urel
if not exist "%EPOCROOT%epoc32\release\%PLATFORM%\urel\%EXENAME%" (
    echo No %EXENAME% was built: see the compiler and linker errors above.
    goto fail
)
if not exist "%EPOCROOT%epoc32\release\%PLATFORM%\urel\%DLLNAME%" (
    echo No %DLLNAME% was built: see the compiler and linker errors above.
    goto fail
)
pushd "%ROOT%sis"
:: Substitute the Carbide.c++ variables so plain makesis can read the PKG.
perl -pe "s/\$\(EPOCROOT\)/$ENV{EPOCROOT}/gi; s/\$\(PLATFORM\)/$ENV{PLATFORM}/gi; s/\$\(TARGET\)/$ENV{TARGET}/gi" WunderlandLE.pkg > WunderlandLE_resolved.pkg || goto fail
makesis WunderlandLE_resolved.pkg WunderlandLE.sis || goto fail
del WunderlandLE_resolved.pkg
popd
echo.
echo Done: %ROOT%sis\WunderlandLE.sis (unsigned)
exit /b 0

:clean
pushd "%ROOT%group"
if exist abld.bat call .\abld.bat reallyclean
call bldmake clean
popd
del /q "%ROOT%sis\*.sis" 2>nul
exit /b 0

:fail
echo BUILD FAILED
exit /b 1
