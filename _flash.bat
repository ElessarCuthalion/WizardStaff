:Boot
"C:\Program Files (x86)\STMicroelectronics\STM32 ST-LINK Utility\ST-LINK Utility\ST-LINK_CLI.exe" -c SWD -P BootloaderF072\Release\BootF072.hex 0x08000000 -V
@if %ERRORLEVEL% EQU 0 echo Done

:Flash
"C:\Program Files (x86)\STMicroelectronics\STM32 ST-LINK Utility\ST-LINK Utility\ST-LINK_CLI.exe" -c SWD -P Firmware\FromBoot\WizardStaff.hex 0x08002000 -V -Rst
@if %ERRORLEVEL% EQU 0 echo Done



@pause
