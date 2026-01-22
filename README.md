# ESP32-C3 Web-Based NeoPixel LED Controller  
### Embedded Web UI • No LittleFS • No BLE • PlatformIO Friendly

A lightweight, **Wi-Fi controlled LED controller** for **WS2812 / NeoPixel LEDs** built on the **Seeed Studio XIAO ESP32-C3**.  
The entire **HTML/CSS/JavaScript web interface is embedded directly into firmware**, eliminating filesystem dependencies and common build issues—especially on **Windows ARM64 systems**.

Control LEDs from **any modern browser** without installing apps, BLE stacks, or filesystem tools.

---

## ✨ Features

- 🌐 **Web-based control over Wi-Fi**
- 🧠 **Embedded Web UI (served from flash memory)**
- ❌ No LittleFS / SPIFFS
- ❌ No BLE / Bluetooth
- ❌ No AsyncTCP / ESPAsyncWebServer
- 💡 **WS2812 / NeoPixel support via FastLED**
- 🎛 **REST-style HTTP API**
- ⚡ Non-blocking animations
- 🖥 **Windows ARM64 compatible**
- 📱 Mobile-friendly browser UI

---

## 🧰 Hardware Requirements

| Component | Description |
|---------|-------------|
| MCU | Seeed Studio XIAO ESP32-C3 |
| LEDs | WS2812 / NeoPixel (tested with 4×4 matrix – 16 LEDs) |
| Power | 5V (USB or external supply) |
| Data Pin | GPIO3 (configurable in code) |

---

## 🔌 Wiring

| NeoPixel | ESP32-C3 |
|--------|----------|
| DIN | GPIO3 |
| GND | GND |
| 5V | 5V |

> **Recommendations**
> - Add a **330–470Ω resistor** in series with DIN  
> - Use a **common ground**  
> - For larger LED counts, use an **external 5V supply**

---

## 🧪 Tested Environment

- PlatformIO (VS Code extension)
- ESP32 Arduino Core (`espressif32`)
- Windows 11 (ARM64 / Snapdragon)
- Chrome / Edge / Mobile browsers

---

## 🧠 Architecture Overview

1. ESP32 connects to Wi-Fi in **station mode**
2. Starts an HTTP server on port **8080**
3. Serves a fully embedded HTML UI from flash
4. Browser UI communicates via REST endpoints
5. LED animations rendered using **FastLED** in a non-blocking loop

No external server, filesystem, or mobile app required.

---

## 🎨 Supported Effects

| Mode | Description |
|----|-------------|
| Solid | Fixed RGB color |
| Rainbow | Continuous rainbow cycle |
| Chase | Moving pixel animation |
| Breath | Smooth brightness breathing |

---

## 🌐 REST API

### Health & State
```http
GET /api/ping
GET /api/state
```

### Power
```http
GET /api/power?on=1
GET /api/power?on=0
```

### Brightness
```http
GET /api/brightness?value=128
```

### Color
```http
GET /api/color?r=255&g=0&b=0
```

### Effects
```http
GET /api/effect?mode=2
```

---

## 🚀 Getting Started

### 1️⃣ Clone the Repository
```bash
git clone https://github.com/<your-username>/<repo-name>.git
cd <repo-name>
```

---

### 2️⃣ Configure Wi-Fi
Edit `src/main.cpp`:

```cpp
static const char* WIFI_SSID = "YOUR_WIFI_SSID";
static const char* WIFI_PASSWORD = "YOUR_WIFI_PASSWORD";
```

> ⚠ ESP32-C3 supports **2.4 GHz Wi-Fi only**

---

### 3️⃣ Build & Upload (PlatformIO)

```bash
pio run
pio run -t upload
```

---

### 4️⃣ Open Web Interface

Check Serial Monitor for IP address, then open:

```
http://<ESP_IP>:8080
```

---

## 📂 Project Structure

```text
.
├── platformio.ini
├── src
│   └── main.cpp
└── README.md
```

> No `data/` folder required – UI is embedded in firmware.

---

## 🧩 Why Embedded UI?

This design deliberately avoids:

- LittleFS / SPIFFS
- AsyncTCP / ESPAsyncWebServer
- BLE / Mobile apps
- Platform-specific filesystem tools

### Benefits
- Fewer build failures
- Faster iteration
- Maximum portability
- Ideal for Windows ARM64 systems
- Simpler deployment and maintenance

---

## 🔮 Future Improvements

- 💾 Persist settings using ESP32 NVS
- 📶 Wi-Fi AP fallback mode
- 🔄 OTA firmware updates via browser
- 🎨 Matrix-aware 2D animations
- 🗜 Gzipped embedded UI for larger interfaces

---

## 📜 License

Open-source.  
Free for personal and commercial use.  
Attribution appreciated but not required.

---

## 🙌 Acknowledgements

- FastLED community
- PlatformIO ecosystem
- ESP32 Arduino Core contributors

---

## 📬 Feedback & Contributions

Pull requests and suggestions are welcome.  
If you build something cool with this, feel free to share it!
