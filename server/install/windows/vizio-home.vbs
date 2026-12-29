' Launches the vizio-home server hidden (no console window).
' Self-locating: this file lives in server\install\windows.
Set fso = CreateObject("Scripting.FileSystemObject")
Set sh  = CreateObject("WScript.Shell")
scriptDir = fso.GetParentFolderName(WScript.ScriptFullName)
serverDir = fso.GetAbsolutePathName(scriptDir & "\..\..")   ' ...\server
pyScript  = serverDir & "\kiosk.py"
sh.CurrentDirectory = serverDir
sh.Run "python """ & pyScript & """", 0, False
