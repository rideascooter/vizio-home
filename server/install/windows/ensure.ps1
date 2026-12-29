# Starts vizio-home only if it isn't already listening on its port.
# Used by the keep-alive scheduled task so a crash or missed login still recovers.
$ErrorActionPreference = 'SilentlyContinue'
$port = 8777
$here = Split-Path -Parent $MyInvocation.MyCommand.Path
$server = (Resolve-Path (Join-Path $here '..\..')).Path
$listening = Get-NetTCPConnection -State Listen -LocalPort $port -EA SilentlyContinue
if (-not $listening) {
    Start-Process -WindowStyle Hidden -FilePath 'python' `
        -ArgumentList ('"{0}\kiosk.py"' -f $server) -WorkingDirectory $server
}
