@echo off
title Nap Code Nhanh - STM32 Clone
cd /d "%~dp0"
powershell -NoProfile -Command "$ocd = (Get-ChildItem -Path 'C:\ST' -Filter 'openocd.exe' -Recurse | Select-Object -First 1).FullName; $scripts = (Get-ChildItem -Path 'C:\ST' -Filter 'stlink-dap.cfg' -Recurse | Select-Object -First 1).Directory.Parent.FullName; $cfg = (Get-ChildItem -Filter '*Debug.cfg' | Select-Object -First 1).Name; $elf = (Get-ChildItem -Path 'Debug' -Filter '*.elf' | Select-Object -First 1).FullName -replace '\\', '/'; & $ocd -s $scripts -f $cfg -c \"program `\"$elf`\" verify reset exit\""
pause
