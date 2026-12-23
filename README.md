# Smart Radar System

An STM32F411 measures distance with an ultrasonic sensor, calculates relative speed and draws a radar view on an ST7735 display using LVGL. An ESP32 forwards the readings over Wi-Fi to a live web dashboard.

| Folder | What it does |
| --- | --- |
| [Smart_Radar_System](Smart_Radar_System) | STM32 firmware, CubeMX project, HAL drivers and LVGL 9.2.2 |
| [Smart_Radar_ESP32](Smart_Radar_ESP32) | PlatformIO firmware that reads UART data and publishes it over MQTT |
| [Smart_Dashboard](Smart_Dashboard) | FastAPI server and React client with a live radar view, five minutes of history and CSV export |

## Data flow

The STM32 sends one JSON object per line from USART1 TX (PA9) to ESP32 RX2 (GPIO 16) at 115200 baud, 8N1. The boards share a common ground. The ESP32 publishes the same JSON to `radar/data`. The API exposes the latest reading at `/api/radar` and streams updates over `/ws/radar`.

```json
{"distance":45,"speed":-3,"range":100}
```

Distance and range are in centimetres. Speed is in centimetres per second. A negative speed means the object is approaching the sensor.

## Run the dashboard

Use an isolated development network. The included Mosquitto configuration allows anonymous clients on port 1884. Keep the broker and API off the public internet.

Run the following in separate terminals from the repository root. The Python commands use PowerShell on Windows.

**1. Start the MQTT broker** with Mosquitto installed.

```sh
mosquitto -c Smart_Radar_ESP32/mosquitto.conf
```

**2. Start the API** on the same machine as the broker.

```powershell
cd Smart_Dashboard/server
python -m venv .venv
.\.venv\Scripts\python.exe -m pip install -r requirements.txt
.\.venv\Scripts\python.exe -m uvicorn main:app --port 8000
```

**3. Start the React client** with Node.js and npm installed.

```sh
cd Smart_Dashboard/client
npm ci
npm run dev
```

Open the local URL printed by Vite. To try the dashboard before connecting the boards, publish a sample reading with the Mosquitto client tools.

```powershell
'{"distance":45,"speed":-3,"range":100}' | mosquitto_pub -h localhost -p 1884 -t radar/data -s
```

## Build the firmware

**STM32** requires CMake, Ninja and the GNU Arm Embedded toolchain on your PATH.

```sh
cd Smart_Radar_System
cmake --preset Debug
cmake --build --preset Debug --target Smart_Radar_System
```

The firmware is written to `build/Debug/Smart_Radar_System.elf`. The CubeMX pin configuration is in [Smart_Radar_System.ioc](Smart_Radar_System/Smart_Radar_System.ioc).

**ESP32** uses PlatformIO and the Arduino framework. Copy [radar_config.example.h](Smart_Radar_ESP32/include/radar_config.example.h) to `Smart_Radar_ESP32/include/radar_config.h`. Set your Wi-Fi name, password and the broker computer's LAN address in that local file. Git ignores it.

```sh
cd Smart_Radar_ESP32
pio run
```

Check the upload and monitor ports in `platformio.ini` before flashing your board. They default to `COM5`.
