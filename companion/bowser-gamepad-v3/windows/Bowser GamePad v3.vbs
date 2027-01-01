Set WshShell = CreateObject("WScript.Shell")
Set FSO = CreateObject("Scripting.FileSystemObject")
ScriptDir = FSO.GetParentFolderName(WScript.ScriptFullName)
AppDir = FSO.GetParentFolderName(ScriptDir)
PywPath = AppDir & "\.venv\Scripts\pythonw.exe"
BatPath = ScriptDir & "\Bowser GamePad v3.bat"

If FSO.FileExists(PywPath) Then
    WshShell.CurrentDirectory = AppDir
    WshShell.Run """" & PywPath & """ """ & AppDir & "\bowser_app.py""", 0, False
Else
    WshShell.Run """" & BatPath & """", 1, False
End If
