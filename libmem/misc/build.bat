@echo off
setlocal
 
:: Setup Root
set ROOT=
for %%i in ( "%~dp0.." ) do set "ROOT=%%~fi"
 
:: Setup our directories
set INC=%ROOT%\include
set SRC=%ROOT%\src
set MISC=%ROOT%\misc
set OUT=%ROOT%\out
set DEP=%ROOT%\deps
  
:: Run vcvarsall.bat if it hasn't been opened.
if not defined LIB ( call "%MISC%\setup_cl.bat" x64 )
if not defined LIB (
    echo FAILURE: Unable to find compatible VC batch file. Is it installed?
    echo          MSVC Homepage: https://visualstudio.microsoft.com/
    echo.
    echo          If so, the Latest MSVC for this project: VS 2022.
    echo          If you have a compiler later than that, you must first
    echo          open up your version of "vcvarsall.bat", then re-run the
    echo          build.bat script in order for it to be recognized.
    echo.
 
    ENDLOCAL
    exit 1
)

:: The compilation

::call :compile "sv8"
::call :compile "sv8_extra"
::call :compile "s8"
::call :compile "s8_extra"

::call :compile "LAlloc"
::call :compile "SAlloc"
::call :compile "PAlloc"
::call :compile "FAlloc"
::call :compile "BAlloc"
::call :compile "VAlloc"

::call :compile "alloc"
::call :compile "alloc_s8"

call :compile "mem_avx2"
call :compile "str_avx2"
call :compile "conv_avx2"
call :compile "ctok_avx2"

:: Script Finished
endlocal
goto :eof
 
:::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::
:::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::
:::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::
 
:: Helper Function - Validate Directory
:validate_directory
    if not exist %1 ( mkdir %1 )
goto :eof
 
:: Helper Function - Compile
:compile_test
    set NAME=%~1
    set CONFIG=%~2

    set DIR=%OUT%\%CONFIG%
    call :validate_directory "%DIR%"
 
    pushd "%SRC%"
	set PFLAGS=%~3
	set LFLAGS=%~4
        cl /std:c11 %CFLAGS% %PFLAGS% /I "%INC%" ^
        %NAME%.c ^
        /link /out:"%DIR%\%NAME%-compile.exe" %LFLAGS%
    popd
goto :eof

:compile_validation_test
    set NAME=%~1
    set CONFIG=%~2

    set DIR=%OUT%\%CONFIG%
    call :validate_directory "%DIR%"
 
    pushd "%SRC%"
	set PFLAGS=%~3
	set LFLAGS=%~4
        cl /std:c11 %CFLAGS% %PFLAGS% /I "%INC%" ^
        %NAME%.c ^
        /link /out:"%DIR%\%NAME%.exe" %LFLAGS%
    popd
goto :eof

:compile_config
    call :%~1 "%~2" "debug" "/Z7 /Od /D_DEBUG" "/DEBUG:FULL"
    call :%~1 "%~2" "release" "/O2 /D_RELEASE" "/DEBUG:NONE"
    call :%~1 "%~2" "debug_release" "/Zi /O2 /D_DEBUG_RELEASE" "/DEBUG:FULL"
goto :eof

:compile
    call :compile_config compile_test "%~1"
    call :compile_config compile_validation_test "%~1"
goto :eof
