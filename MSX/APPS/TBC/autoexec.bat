@echo off

pasmo -I SRC SRC\TBC.ASM .dist\TBC.COM .dist\TBC.sym
if errorlevel 1 exit /b %errorlevel%

copy /Y .dist\TBC.COM DOS\A\TBC.COM >nul
if errorlevel 1 exit /b %errorlevel%

echo Iniciando openMSX com DOS/A na unidade A: e DOS/B na unidade B:...
openMSX -machine Gradiente_Expert_GPC-1 -ext Mitsubishi_ML-30DC_ML-30FD -diska "DOS/A" -diskb "DOS/B" %*
exit /b %errorlevel%
