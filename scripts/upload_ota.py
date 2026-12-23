"""Upload the built LEOTRO firmware via the Arduino ESP32 OTA tool."""
import argparse
import getpass
import importlib.util
import os
from pathlib import Path


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("ip", help="LEOTRO IP address shown by 'wifi status'")
    args = parser.parse_args()
    root = Path(__file__).resolve().parents[1]
    firmware = root / ".pio" / "build" / "leotro-c3" / "firmware.bin"
    core = Path(os.environ.get("PLATFORMIO_CORE_DIR", Path.home() / ".platformio"))
    tool = core / "packages" / "framework-arduinoespressif32" / "tools" / "espota.py"
    if not firmware.is_file() or not tool.is_file():
        parser.error("Build firmware with PlatformIO first and check the PlatformIO installation")
    spec = importlib.util.spec_from_file_location("espota", tool)
    espota = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(espota)
    password = getpass.getpass("OTA password: ")
    # The upstream entry point initializes TIMEOUT before calling serve().
    # Arguments are passed in memory, keeping the password out of the process list.
    return espota.main(["-i", args.ip, "-a", password, "-f", str(firmware)])


if __name__ == "__main__":
    raise SystemExit(main())
