#!/usr/bin/env bash
# Install vizio-home as a systemd service on a Raspberry Pi / Linux box.
# Run from the repo: bash server/install/linux/install.sh
set -e

REPO="$(cd "$(dirname "$0")/../../.." && pwd)"
USER_NAME="$(whoami)"
SERVICE=/etc/systemd/system/vizio-home.service

echo "Installing vizio-home service for user $USER_NAME from $REPO"

sudo tee "$SERVICE" >/dev/null <<EOF
[Unit]
Description=vizio-home TV launcher
After=network-online.target
Wants=network-online.target

[Service]
Type=simple
User=$USER_NAME
WorkingDirectory=$REPO/server
ExecStart=$(command -v python3) $REPO/server/kiosk.py
Restart=always
RestartSec=5

[Install]
WantedBy=multi-user.target
EOF

sudo systemctl daemon-reload
sudo systemctl enable vizio-home
sudo systemctl restart vizio-home
echo
echo "Done. vizio-home is running and will start on boot."
echo "Open http://$(hostname -I | awk '{print $1}'):8777/setup to configure."
echo "Logs:   journalctl -u vizio-home -f"
