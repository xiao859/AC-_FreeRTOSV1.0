@echo off
setlocal enabledelayedexpansion

set BOOTLOADER_HEX_PATH=.\output\bootloader.hex
set APP_HEX_PATH=.\charge_app.hex
set APP_BIN_PATH=.\charge_app.bin
set OUTAPP_HEX_PATH=.\output\charge_app.hex
set HEADER_FILE=..\CODE\APP\sys_config.h

set PROJECT_NAME=UnknownProject
set VERSION=0.0.0
set BUILD_TYPE=0
set PRD_TYPE=
set CONFIG_STRING=

if not exist "%HEADER_FILE%" (
    echo Error: Header file not found at %HEADER_FILE%
    pause
    exit /b 1
)

for /f "usebackq delims=" %%a in ("%HEADER_FILE%") do (
    set "line=%%a"
    
    :: Remove leading and trailing spaces
    for /f "tokens=*" %%l in ("!line!") do set "line=%%l"
    
    :: Check if it's a #define line
    echo !line! | findstr /r "^#define" >nul
    if !errorlevel! equ 0 (
        :: Remove comments at end of line
        for /f "tokens=1 delims=/" %%i in ("!line!") do set "line=%%i"
        
        :: Parse macro name and value
        for /f "tokens=1,2,*" %%b in ("!line!") do (
            if "%%b"=="#define" (
                set "macro_name=%%c"
                set "macro_value=%%d"
                
                :: Remove quotes and trim spaces/tabs from value
                set "macro_value=!macro_value:"=!"
                
                :: Remove all tabs from value
                call :RemoveTabs macro_value
                
                :: Trim leading and trailing spaces/tabs
                for /f "tokens=*" %%v in ("!macro_value!") do set "macro_value=%%v"
                
                if "!macro_name!"=="PROJECT_NAME" set "PROJECT_NAME=!macro_value!"
                if "!macro_name!"=="PROJECT_VERSION" set "VERSION=!macro_value!"
                if "!macro_name!"=="PROJECT_TYPE" set "BUILD_TYPE=!macro_value!"
                if "!macro_name!"=="PROJECT_PRD" set "PRD_TYPE=!macro_value!"
            
            )
        )
    )
)

:: Trim all variables to ensure no trailing spaces
for /f "tokens=*" %%v in ("!PROJECT_NAME!") do set "PROJECT_NAME=%%v"
for /f "tokens=*" %%v in ("!VERSION!") do set "VERSION=%%v"
for /f "tokens=*" %%v in ("!BUILD_TYPE!") do set "BUILD_TYPE=%%v"
for /f "tokens=*" %%v in ("!PRD_TYPE!") do set "PRD_TYPE=%%v"


echo %PRD_TYPE%| findstr 0 >nul && (
    set PRD_TYPE=D
) 


echo %PRD_TYPE%| findstr 1 >nul && (
    set PRD_TYPE=P
) 



echo PRD        !PRD_TYPE!
copy "%APP_HEX_PATH%" "%OUTAPP_HEX_PATH%"
echo Merging bootloader and APP HEX files...

echo project        !PROJECT_NAME!
echo project type   !BUILD_TYPE!
echo version        !VERSION!


if not exist ".\output\V!VERSION!\" mkdir ".\output\V!VERSION!\"

:: Create the output filename without spaces
set "OUTPUT_FILENAME= V!VERSION!\ac_!PROJECT_NAME!_!BUILD_TYPE!!PRD_TYPE!_v!VERSION!"
set "OUTPUT_FILENAME=!OUTPUT_FILENAME: =!"
set "OUTPUT_FILENAME=!OUTPUT_FILENAME:  =!"




:: Copy and rename the BIN file
if exist "%APP_BIN_PATH%" (
    copy "%APP_BIN_PATH%" ".\output\!OUTPUT_FILENAME!.bin" >nul
    echo output bin \output\!OUTPUT_FILENAME!.bin
) else (
    echo Warning: BIN file not found at %APP_BIN_PATH%
)

:: Merge HEX files
copy /b "%BOOTLOADER_HEX_PATH%"+"%OUTAPP_HEX_PATH%" ".\output\!OUTPUT_FILENAME!.hex" >nul

echo output hex \output\!OUTPUT_FILENAME!.hex

endlocal
goto :eof

:RemoveTabs
setlocal enabledelayedexpansion
set "var=!%1!"
:: This is a trick to remove tabs - we'll use a temporary file
echo !var!>temp.txt
for /f "delims=" %%i in ('type temp.txt') do set "result=%%i"
del temp.txt
endlocal & set "%1=%result%"
goto :eof