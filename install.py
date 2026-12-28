import subprocess
import sys
import time
import serial

def main():
    print("Marquee Web | ESP32-WROOM 4 MB | GPIO 2 | COM6")
    print("Close other serial monitors. This replaces firmware and the partition table.")
    print("The previous Marquee settings area is skipped. Keep power connected.")
    mode = input("Enter FLASH to upgrade or LOGIN to read the dashboard login: ").strip()
    if mode == "FLASH":
        subprocess.run([sys.executable, "-m", "esptool", "--chip", "esp32",
                        "--port", "COM6", "write_flash",
                        "0x1000", "bootloader.bin", "0x8000", "partitions.bin",
                        "0xe000", "boot_app0.bin", "0x10000", "Marquee-Web.bin"], check=True)
    elif mode != "LOGIN":
        print("Cancelled.")
        return
    print("Reading login. If nothing appears, tap EN / RESET once.")
    with serial.Serial("COM6", 115200, timeout=0.5) as dev:
        dev.dtr = False
        dev.rts = True
        time.sleep(0.15)
        dev.rts = False
        end = time.monotonic()+48
        while time.monotonic()<end:
            line = dev.readline().decode(errors="ignore").strip()
            if line.startswith("Marquee admin password:"):
                print("Dashboard username: admin")
                print(line)
                print("Save this password. It also protects the Marquee-Setup Wi-Fi network.")
            if line.count(".")==3 and line.replace(".","").isdigit():
                print("Open http://"+line+"/ or http://marquee.local/ on the same LAN.")
                return
            if line.startswith("Setup:"):
                print("Join Marquee-Setup Wi-Fi and open http://192.168.4.1/")
                return
    print("No address received. Run again with LOGIN and press EN if necessary.")

if __name__ == "__main__":
    main()
