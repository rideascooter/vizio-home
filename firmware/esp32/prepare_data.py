Import("env")
import os, shutil

# Copy the shared web assets (launcher + setup) into the firmware's LittleFS
# image so the ESP32 serves the exact same pages as the Python server.
here = os.path.dirname(os.path.abspath(__file__))
web = os.path.abspath(os.path.join(here, "..", "..", "server", "web"))
data = os.path.join(here, "data")
os.makedirs(data, exist_ok=True)
for name in ("launcher.html", "setup.html"):
    src = os.path.join(web, name)
    if os.path.exists(src):
        shutil.copy2(src, os.path.join(data, name))
        print("prepare_data: copied %s -> data/" % name)
    else:
        print("prepare_data: WARNING missing %s" % src)
