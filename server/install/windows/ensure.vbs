' Runs ensure.ps1 hidden (used by the keep-alive scheduled task).
Set fso = CreateObject("Scripting.FileSystemObject")
Set sh  = CreateObject("WScript.Shell")
scriptDir = fso.GetParentFolderName(WScript.ScriptFullName)
ps = scriptDir & "\ensure.ps1"
sh.Run "powershell -NoProfile -ExecutionPolicy Bypass -File """ & ps & """", 0, False
