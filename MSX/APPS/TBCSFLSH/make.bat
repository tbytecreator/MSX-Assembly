@echo off
setlocal

cd /d "%~dp0"

for %%T in (pasmo openmsx) do (
    where /q %%T
    if errorlevel 1 (
        echo Erro: %%T nao encontrado. 1>&2
        exit /b 1
    )
)

for %%F in ("DOS\A\MSXDOS.SYS" "DOS\A\COMMAND.COM" "DOS\A\AUTOEXEC.BAT" "DOS\A\WRTSST.COM") do (
    if not exist %%~F (
        echo Erro: %%~F nao encontrado. 1>&2
        exit /b 1
    )
)

echo Compilando TBCSFLSH...
if not exist ".dist" mkdir ".dist"
if not exist "DOS\B" mkdir "DOS\B"
pasmo -I SRC SRC\TBCSFLSH.ASM .dist\TBCSFLSH.COM .dist\TBCSFLSH.sym
if errorlevel 1 exit /b 1

set "SRC_FILE=.dist\TBCSFLSH.COM"
set "DST_FILE=DOS\A\TBCSFLSH.COM"

if not exist "%SRC_FILE%" (
    echo Erro: arquivo compilado nao encontrado em %SRC_FILE%. 1>&2
    exit /b 1
)

copy /b /y "%SRC_FILE%" "%DST_FILE%" >nul
if errorlevel 1 (
    echo Erro: falha ao copiar para %DST_FILE%. 1>&2
    exit /b 1
)

if not exist "%DST_FILE%" (
    echo Erro: copia nao encontrada em %DST_FILE%. 1>&2
    exit /b 1
)

for %%I in ("%SRC_FILE%") do set SRC_SIZE=%%~zI
for %%I in ("%DST_FILE%") do set DST_SIZE=%%~zI
if not "%SRC_SIZE%"=="%DST_SIZE%" (
    echo Erro: tamanho divergente apos copia. SRC=%SRC_SIZE% DST=%DST_SIZE%. 1>&2
    exit /b 1
)

echo Copiado: %DST_FILE% ^(%DST_SIZE% bytes^)

if exist DOS\A\TBCFLSH.COM del /q DOS\A\TBCFLSH.COM

echo Iniciando openMSX com o Gradiente GPC-1...
openmsx -machine Gradiente_Expert_GPC-1 -ext Mitsubishi_ML-30DC_ML-30FD -diska "%CD%\DOS\A" -diskb "%CD%\DOS\B" %*
exit /b %errorlevel%
