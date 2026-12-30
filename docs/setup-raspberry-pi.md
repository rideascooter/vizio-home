# Setup on a Raspberry Pi

A Pi Zero 2 W (or any Pi) makes a great always-on vizio-home box: ~$15, USB-powered, runs the same Python code, and tucks behind the TV.

## 1. Prepare the Pi
Flash Raspberry Pi OS Lite (no desktop needed), enable WiFi + SSH in the imager, and boot it on the same network as the TV. SSH in.

## 2. Install
```bash
sudo apt update && sudo apt install -y git python3
git clone https://github.com/rideascooter/vizio-home
cd vizio-home
bash server/install/linux/install.sh
```

The installer writes a systemd service, enables it on boot, and starts it. It prints the setup URL, e.g. `http://192.168.1.x:8777/setup`.

## 3. Configure
Open that setup URL from any browser on your network and run the wizard (find TV → pair with PIN → add apps → choose look). Done.

## Managing the service
```bash
systemctl status vizio-home      # is it running?
journalctl -u vizio-home -f      # live logs
sudo systemctl restart vizio-home
```

## Power it from the TV
Run a USB cable from the TV's USB port to the Pi. If the TV offers **USB Power: Always On** (Menu → System → Power Mode), enable it so the Pi stays powered in standby. Otherwise use a small USB wall charger — when the TV is off, there's nothing to relaunch anyway, and the Pi comes back ~20–30s after the TV powers on.

## Keep the TV's IP stable
Reserve the TV's IP in your router (see [hardware.md](hardware.md)) so vizio-home always knows where to find it.
