# 8 x 32 LED PIXEL MARQUEE for ESP32
Standalone firmware for a 32 × 8 WS2812B display with an on-device playlist editor, weather, market quotes, animated icons and Q-SYS UDP interrupts. Inspired by [PixelIt](https://pixelit-project.github.io/). No MQTT broker or Node-RED server is required.

For an existing Marquee Web installation, download [Marquee-Web.bin](Marquee-Web.bin) and upload it under Firmware update. For first-time USB installation, download the full repository ZIP and follow the instructions below.

Playlist timing includes a 0–5 second dissolve. Use Save timing only to apply without restarting. Default 0.5 seconds. Scrolling messages keep up to two characters visible at each end when enabled.

Choose Playlist icon motion under Playlist & icons. BTC and ETH stay static. Slides enter once in 336 ms. Still messages retain their icon setting. Previously animated messages inherit the playlist effect. Select Original to restore looping animations.

## Playlist editor
From Marquee Web, install Marquee-Web.bin in Firmware update. Use Playlist & icons → New message. Add up to eight custom items of 120 printable ASCII characters each. Scroll speed 0 inherits the global setting. Still pages hold four characters next to an icon or five without. The page breakdown appears in the editor.

Choose a gallery icon or Draw your own. Paint with the brush, erase and undo. Built-in animations and blinking custom drawings can be disabled. Saved drawings appear in the editor for reuse as independent copies. Removing the last message containing a drawing removes it from the gallery.

Add to playlist, move with arrows and select Save & restart to persist edits. Disabled entries are retained. Timing-only save does not publish message edits. The LED budget defaults to 300 mA, excluding the controller. This software estimate is not overcurrent protection. Use a rated external supply.

## Upgrade from Marquee-COM6
Extract this entire ZIP into a new folder. Close serial monitors. Run install.cmd on Windows with Python 3.11 or 3.12 and the py launcher. Internet access is needed to install esptool. Confirm COM6 is the correct board. Enter FLASH. Keep the board powered until verification finishes. If stuck connecting, hold BOOT, tap EN and release BOOT when writing starts. GPIO 2 must be low or floating during download mode.

The installer replaces the partition table and writes two boot components and the application separately, leaving flash 0x9000–0xdfff alone. Back up anything important first. It imports previous Marquee serial settings if present. Do not erase flash or use a merged image. Marquee-Web.bin alone is an application at 0x10000, never flash it at address zero.

## Access
Copy the admin password from the installer window. LOGIN resets the ESP32 and prints it again without flashing. Physical serial access at 115200 exposes this password. Protect the USB connection.

Open http://marquee.local/ or the IP printed by the installer. Sign in as admin. If the ESP32 cannot join Wi-Fi within about 25 seconds, connect to Marquee-Setup using the same password, stay connected despite any no-internet warning, then visit http://192.168.4.1/ and sign in. Set your 2.4 GHz network under Wi-Fi & security. Save & restart, reconnect your computer to your LAN and open the new address. For an unreachable static IP, temporarily turn off the configured network until setup starts. A fallback AP shuts down when station Wi-Fi connects.

Keep this on an isolated trusted LAN. HTTP authentication, key display, firmware upload and UDP have no transport encryption. Never expose ports to the internet. Only use trusted application images. Stored settings are not encrypted.

## Dashboard
The sampled preview shows the logical frame. Adjust wiring pattern for the physical panel. Messages interrupt immediately and resume automatically. Save & restart applies settings, clears live alerts and refreshes feeds. Credentials left blank are retained unless cleared. Changing the admin password may require reopening the browser in a private window. Keep address settings blank for DHCP unless assigning an appropriate static IP.

Defaults are New York, Fahrenheit, BTC and ETH. Set coordinates and POSIX time zone, select symbols and add your Finnhub API token for stocks. Weather by Open-Meteo under CC BY 4.0. Check feed licensing and quotas. Clock sync and HTTPS feeds need internet. Missing data is skipped, cached data expires after three refresh intervals. Live prices may be delayed.

## Q-SYS
Open Q-SYS control and choose Reveal key or Copy. Regenerate immediately revokes the previous key after confirmation and saves the replacement without a reboot. Update qsys.lua on your Core after changing the key, address or port. If copy is blocked by your browser, select the revealed text manually. The key hides after one minute.

Use a Text Controller with Message (text) and Send and Clear (momentary buttons). Paste qsys.lua with the correct host, port and key. UDP defaults to 4210. Each packet is one line without newline, e.g. MYKEY 10 LIVE or MYKEY CLEAR. Use 1–120 printable ASCII characters. Duration 0 uses the configured default, then automatic scrolling if the default is also zero. UDP is best effort. Do not rely on this for emergency alerts.

## Later updates
After this USB upgrade, upload future compatible application binaries through Firmware update. Never upload a ZIP, bootloader, partition table or merged flash image there. Keep power connected and allow the board to reboot. A firmware upload may pause playback. To rebuild locally use PlatformIO with pio run. The resulting .pio/build/esp32dev/firmware.bin is the application. The USB installer uses the bundled binaries.

## Dashboard updates from GitHub

Install build 1 once through the existing manual upload. On build 1 or later, open **Firmware update → Check GitHub**. If a higher build is available, select **Install update** and confirm. Keep power connected until the device restarts. Reload to verify the installed build. The browser needs internet access and a connection to the marquee. No GitHub token is required.

The dashboard fetches firmware.json and Marquee-Web.bin over HTTPS from the public lsdave/esp32-marquee main branch. The ESP32 checks the SHA-256 of the uploaded bytes against the manifest before activating the update. A stale cache can cause a mismatch. Wait a few minutes and retry. Manual upload remains available. The checksum checks file integrity, not publisher identity. Use a trusted LAN because the dashboard itself uses HTTP.

For maintainers, increment MARQUEE_BUILD in src/version.h, run `pio run` then `python3 publish_build.py`. Commit the source, firmware.json and Marquee-Web.bin together. The dashboard only offers newer numbered builds.

## Daily price colors

Build 3 stores the first valid quote received each local calendar day for each enabled stock and cryptocurrency. Each subsequent refresh compares the live quote with the previous calendar day's saved sample. Higher prices display green, lower prices red. Ties, the first day and gaps use the playlist color. This comparison uses local observations, so weekends and holidays may reflect the last price provided by the exchange. The dashboard refresh intervals still control polling. Samples persist across normal restarts and OTA updates.
