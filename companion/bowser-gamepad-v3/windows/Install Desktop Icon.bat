@echo off
setlocal
cd /d "%~dp0.."
set "APP_DIR=%CD%"
set "ICON_PATH=%APP_DIR%\assets\bowser_icon.ico"
set "HOST_VBS=%APP_DIR%\windows\Bowser GamePad v3.vbs"
set "REMOTE_BAT=%APP_DIR%\windows\Bowser Remote v3.bat"

echo Creating Desktop shortcuts for Bowser GamePad v3 (Live 3D View)...
powershell -NoProfile -ExecutionPolicy Bypass -Command ^
  "$ws = New-Object -ComObject WScript.Shell; $desk = [Environment]::GetFolderPath('Desktop');" ^
  "$s1 = $ws.CreateShortcut((Join-Path $desk 'Bowser GamePad v3 (Live 3D).lnk'));" ^
  "$s1.TargetPath = 'wscript.exe'; $s1.Arguments = '\"%HOST_VBS%\"'; $s1.WorkingDirectory = '%APP_DIR%'; $s1.IconLocation = '%ICON_PATH%'; $s1.Description = 'Bowser GamePad v3 (Live 3D View) - Secret-Safe Host Control Panel'; $s1.Save();" ^
  "$s2 = $ws.CreateShortcut((Join-Path $desk 'Bowser Remote v3.lnk'));" ^
  "$s2.TargetPath = '%REMOTE_BAT%'; $s2.WorkingDirectory = '%APP_DIR%'; $s2.IconLocation = '%ICON_PATH%'; $s2.Description = 'Bowser Remote v3 - 60Hz Background Controller Client'; $s2.Save();"

echo Done! Double-click "Bowser GamePad v3 (Live 3D)" on your Desktop to launch.
pause
endlocal
