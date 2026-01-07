@echo off
REM flash.bat - Wrapper to run flash.ps1
REM Usage: flash.bat [COM3] [nomonitor] [nobuild]

setlocal

set PORT=
set NOMONITOR=
set NOBUILD=

:parse_args
if "%1"=="" goto run
if /i "%1"=="nomonitor" (
    set NOMONITOR=-NoMonitor
    shift
    goto parse_args
)
if /i "%1"=="nobuild" (
    set NOBUILD=-NoBuild
    shift
    goto parse_args
)
set PORT=-Port %1
shift
goto parse_args

:run
powershell -ExecutionPolicy Bypass -File "%~dp0flash.ps1" %PORT% %NOMONITOR% %NOBUILD%
