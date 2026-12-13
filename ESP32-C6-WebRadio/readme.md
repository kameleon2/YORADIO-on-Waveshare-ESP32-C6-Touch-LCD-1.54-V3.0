# ESP32-C6-WebRadio (Waveshare ESP32-C6-Touch-LCD-1.54)

[🇬🇧 English](#english) | [🇭🇺 Magyar](#magyar)

---

<a name="english"></a>
## 🇬🇧 English

A standalone, stuttering-free internet radio firmware built specifically for the single-core **Waveshare ESP32-C6-Touch-LCD-1.54** development board (with onboard ES8311 audio codec, NS4150B amplifier, 240×240 ST7789 IPS LCD, and CST816 capacitive touch controller).

Since popular dual-core ESP32 radio projects (such as *yoRadio* or *ESP32-audioI2S*) do not support the single-core RISC-V **ESP32-C6** without PSRAM, this project provides a clean, custom-tuned solution using native ESP-IDF I2S drivers and a 128 KB internal SRAM ring buffer.

### ✨ Features
* **Stutter-Free Audio Engine:** Uses raw `HTTP/1.0` streaming (eliminating HTTP/1.1 chunked-encoding glitches), a **128 KB internal SRAM ring cache** (~8 seconds of pre-buffered audio), and 16×512 native ESP-IDF DMA buffers.
* **Automatic Mono/Stereo Sync:** Dynamically adapts I2S sample rates and duplicates mono streams (e.g., talk radio) to stereo without audio artifacts.
* **Pop-Free Channel Switching:** Automatically mutes the onboard NS4150B power amplifier (`GPIO15`) during station switching until the new buffer is ready.
* **Standalone On-Screen Wi-Fi Setup:** Built-in Wi-Fi scanner with RSSI signal strength and a touch-friendly character picker keyboard. Credentials are saved permanently to internal Flash (`Preferences`)—no smartphone or SD card required.
* **Winamp-Style Spectrum Visualizer & Marquee:** Real-time 12-band peak-hold spectrum analyzer paired with a smooth scrolling station marquee.
* **Full Touch & Hardware Control:** On-screen `Volume -`, `MUTE`, `Volume +`, touch station switching, top-bar Wi-Fi menu trigger, plus physical `BOOT/USER` button (`GPIO9`) support.

### 🛠 Hardware Pinout (Waveshare ESP32-C6-Touch-LCD-1.54)

| Function | Pin / Address | Notes |
| :--- | :--- | :--- |
| **LCD (ST7789 SPI)** | `SCK=1`, `MOSI=2`, `DC=3`, `RST=4`, `CS=5`, `BL=6` | 240×240 IPS |
| **Touch (CST816 I2C)** | `SDA=8`, `SCL=7` (`0x15`) | Shared I2C bus |
| **Audio Codec (ES8311)** | `MCLK=19`, `BCLK=20`, `LRCK=22`, `DOUT=23` (`0x30`) | I2S + I2C control |
| **Audio Amp Enable** | `GPIO15` (`PA_CTRL`) | NS4150B Class-D amp |
| **User Button** | `GPIO9` | Next station |

### 📦 Required Libraries & Arduino IDE Setup
1. **Board Package:** `esp32` by Espressif Systems (`v3.0.0` or newer)
2. **Libraries:**
   * [`Arduino_GFX_Library`](https://github.com) (included in the Waveshare demo package or via Library Manager)
   * [`arduino-libhelix`](https://github.com) by Phil Schatzmann (MP3 decoder)
3. **Arduino IDE Tools Settings:**
   * **Board:** `ESP32C6 Dev Module`
   * **USB CDC On Boot:** `Enabled`
   * **Flash Mode:** `DIO`
   * **Flash Size:** `16MB (128Mb)`
   * **Partition Scheme:** `Huge APP (3MB No OTA/1MB SPIFFS)`

### 📁 Project Structure
Make sure the folder name matches the main sketch file (`ESP32-C6-WebRadio`—if downloaded as a ZIP from GitHub, rename `ESP32-C6-WebRadio-main` to `ESP32-C6-WebRadio`):
* `ESP32-C6-WebRadio.ino` – Main application, native I2S driver, ES8311 codec setup, Helix MP3 decoder, and 128 KB ring buffer.
* `kepernyo.h` – ST7789 graphics, Winamp spectrum renderer, marquee, and touch Wi-Fi keyboard.

---

<a name="magyar"></a>
## 🇭🇺 Magyar

Önálló, akadás- és pattanásmentes internetes zsebrádió firmware kifejezetten az egymagos **Waveshare ESP32-C6-Touch-LCD-1.54** fejlesztőpanelhez (beépített ES8311 hangkodekkel, NS4150B erősítővel, 240×240-es ST7789 IPS kijelzővel és CST816 érintőpanellel).

Mivel a népszerű kétmagos projektek (*yoRadio*, *ESP32-audioI2S*) nem támogatják az egymagos, PSRAM nélküli **ESP32-C6** chipet, ez a projekt natív ESP-IDF I2S meghajtóval és egy 128 KB-os belső SRAM körpufferrel oldja meg a folyamatos lejátszást.

### ✨ Főbb funkciók
* **Akadás- és kuttyogásmentes hangmotor:** Nyers `HTTP/1.0` adatfolyam-kezelés (kiküszöbölve a HTTP/1.1 chunked kódolásból adódó zavarokat), **128 KB-os belső RAM gyorsítótár** (~8 másodperc előpufferelt hang) és 16×512-es natív DMA puffer.
* **Automatikus Mono/Sztereó szinkron:** Dinamikusan követi a mintavételi frekvenciát, a mono beszédadókat (pl. Kossuth Rádió) pedig hibamentesen sztereóra duplázza.
* **Pattanásmentes csatornaváltás:** Váltáskor automatikusan némítja a beépített NS4150B erősítőt (`GPIO15`), amíg az új állomás pufferelése be nem fejeződik.
* **Telefon és SD kártya nélküli Wi-Fi beállítás:** Képernyős Wi-Fi kereső jelerősség-kijelzéssel (`dBm`) és érintőképernyős jelszóbevitellel. A belépési adatokat a belső Flash memóriába (`Preferences`) menti.
* **Winamp spektrumanalizátor és fényújság:** Valós idejű, 12 sávos, csúcstartó pöttyös spektrum kijelzés és egysoros görgetett csatornanév.
* **Teljes érintés- és gombvezérlés:** Képernyős `Hangerő -`, `MUTE`, `Hangerő +`, csatornaváltás középre koppintással, Wi-Fi menü a felső sávon, valamint a fizikai `BOOT/USER` gomb (`GPIO9`) támogatása.

### 📦 Szükséges könyvtárak és Arduino IDE beállítások
1. **Alaplap csomag:** `esp32` by Espressif Systems (`v3.0.0` vagy újabb)
2. **Könyvtárak:**
   * [`Arduino_GFX_Library`](https://github.com)
   * [`arduino-libhelix`](https://github.com) (MP3 dekóder)
3. **Arduino IDE → Eszközök (Tools) beállítások:**
   * **Board:** `ESP32C6 Dev Module`
   * **USB CDC On Boot:** `Enabled`
   * **Flash Mode:** `DIO`
   * **Flash Size:** `16MB (128Mb)`
   * **Partition Scheme:** `Huge APP (3MB No OTA/1MB SPIFFS)`

### 📁 Fájlfelépítés
A mappa nevének egyeznie kell a fő `.ino` fájl nevével (`ESP32-C6-WebRadio` – ha ZIP-ként töltöd le a GitHubról, nevezd át az `ESP32-C6-WebRadio-main` mappát `ESP32-C6-WebRadio`-ra):
* `ESP32-C6-WebRadio.ino` – Főprogram, natív I2S, ES8311 vezérlés, Helix MP3 dekóder és 128 KB cache.
* `kepernyo.h` – Kijelzőkezelés, Winamp vizualizer, fényújság és érintős Wi-Fi billentyűzet.
