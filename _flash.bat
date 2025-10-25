@echo off

:Boot
"C:\Program Files (x86)\STMicroelectronics\STM32 ST-LINK Utility\ST-LINK Utility\ST-LINK_CLI.exe" -c SWD -P BootloaderF072\Release\BootF072.hex 0x08000000 -V
if %ERRORLEVEL% EQU 0 goto Flash
@REM next command this is pause
ping 10.25.11.254 -n 1 -w 2000 > nul
goto Boot

:Flash
echo Boot Done
"C:\Program Files (x86)\STMicroelectronics\STM32 ST-LINK Utility\ST-LINK Utility\ST-LINK_CLI.exe" -c SWD -P Firmware\FromBoot\WizardStaff.hex 0x08002000 -V -Rst
if %ERRORLEVEL% EQU 0 @goto End
@REM next command this is pause
ping 10.25.11.254 -n 1 -w 2000 > nul
goto Flash

:End
echo Flash Done
@pause