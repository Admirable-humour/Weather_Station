# Weather Station

An Arduino Nano (ATmega328P) weather station that measures temperature, relative humidity, barometric pressure, mean sea level (MSL) pressure, and estimated altitude using an AHT10, a BMP280, and an SSD1306 128x64 OLED display. All calculations use fixed-point integer arithmetic to keep flash and RAM usage low.

## Features

- Dual-sensor temperature fusion using a fixed-point scalar Kalman filter
- Automatic online bias estimation and compensation for the BMP280 temperature sensor
- Sensor health tracking, plausibility filtering, and automatic I2C re-initialization on repeated failures
- Sea-level pressure (MSL) reduction and barometric altitude estimation using integer math
- 128x64 SSD1306 OLED dashboard with a 2x2 reading grid and sample countdown bar
- Serial telemetry output at 115200 baud

## Hardware Requirements

- Arduino Nano (ATmega328P) or compatible 5V/16MHz AVR board
- AHT10 (or AHT20) temperature and humidity sensor (I2C address `0x38`)
- BMP280 (or BME280) barometric pressure sensor (I2C address `0x76`)
- SSD1306 128x64 I2C OLED display (I2C address `0x3C`)

Note: Check the voltage rating of your sensor breakout boards. Use 3.3V logic level shifting or 5V-tolerant breakout modules when connecting to an Arduino Nano.

## Pinout

All peripherals share the hardware I2C bus on the Arduino Nano:

| Peripheral | Signal | Arduino Nano Pin | Default I2C Address |
| :--- | :--- | :--- | :--- |
| AHT10 / BMP280 / SSD1306 | SDA | `A4` | `0x38` / `0x76` / `0x3C` |
| AHT10 / BMP280 / SSD1306 | SCL | `A5` | `0x38` / `0x76` / `0x3C` |
| AHT10 / BMP280 / SSD1306 | VCC | `5V` or `3V3` (per module) | - |
| AHT10 / BMP280 / SSD1306 | GND | `GND` | - |

## Software Dependencies

Install the following libraries via the Arduino IDE Library Manager or `arduino-cli`:

- `Adafruit GFX Library`
- `Adafruit SSD1306`
- `Wire` (included with the Arduino AVR core)

## Project Structure

```text
WeatherStation/
├── WeatherStation.ino              # Main sketch setup, sampling loop, and serial logging
├── LICENSE                         # MIT License
├── README.md                       # Project documentation
└── src/
    ├── config/
    │   ├── Config.h                # Hardware addresses, timing, Kalman tuning, sanity limits
    │   ├── LocalConfig.example.h   # Template for local station configuration
    │   └── LocalConfig.h           # Local station settings (gitignored, user-created)
    ├── display/
    │   ├── Dashboard.cpp           # SSD1306 layout and tile rendering
    │   ├── Dashboard.h
    │   └── Icons.h                 # 12x12 monochrome PROGMEM icons
    ├── fusion/
    │   ├── TempFusion.cpp          # Fixed-point Kalman filter and bias learning
    │   └── TempFusion.h
    ├── i2c/
    │   ├── I2cBus.cpp              # Wire I2C read/write helpers
    │   └── I2cBus.h
    ├── math/
    │   ├── FixedMath.cpp           # Integer sqrt, altitude, MSL pressure, formatting
    │   └── FixedMath.h
    ├── model/
    │   └── WeatherData.h           # Shared snapshot struct for validated readings
    └── sensors/
        ├── Sensors.cpp             # AHT10 and BMP280 drivers with health & recovery
        └── Sensors.h
```

## Configuration Before Running

1. Create your local configuration file by copying the example template:

   ```bash
   cp src/config/LocalConfig.example.h src/config/LocalConfig.h
   ```

2. Edit `src/config/LocalConfig.h` for your location:

   - `SEA_LEVEL_PA`: Local sea-level pressure (QNH) in Pascals (e.g., `101325L` for 1013.25 hPa). Used to compute barometric altitude.
   - `STATION_ELEVATION_M`: Station elevation above mean sea level in whole metres (valid range: `-500` to `4500`). Used to reduce station pressure to MSL pressure.

3. Optional adjustments in `src/config/Config.h`:

   - `AHT_ADDR`, `BMP_ADDR`, `OLED_ADDR`: Change if your modules use alternate I2C addresses (for example `0x77` for BMP280 or `0x3D` for SSD1306).
   - `SAMPLE_INTERVAL_MS`: Sensor sampling period in milliseconds (default `60000UL`).
   - `UI_REFRESH_MS`: Display refresh interval in milliseconds (default `1000UL`).
   - `SERIAL_BAUD`: Serial monitor baud rate (default `115200UL`).

`src/config/LocalConfig.h` is listed in `.gitignore` so personal location settings are not committed to public repositories.

## Building and Uploading

1. Open `WeatherStation.ino` in the Arduino IDE (or use `arduino-cli`).
2. Select **Arduino Nano** (`arduino:avr:nano`) and the appropriate serial port.
3. Compile and upload the sketch.
4. Open the Serial Monitor at `115200` baud to view sensor initialization status and periodic sample logs.

## How It Works Internally

1. **Integer-Only Arithmetic**: All physical quantities are stored in scaled integers (`0.01 C`, `0.01 %RH`, `Pa`, `cm`) so the AVR binary never links the soft-float library.
2. **Sensor Acquisition and Validation**: Each sample interval, the sketch triggers an AHT10 reading and then a forced-mode BMP280 reading. Both drivers verify raw ranges and check for stuck or implausible values (such as sudden pressure spikes or large temperature divergence between sensors). After consecutive failures (`REINIT_AFTER_FAILS`), the driver automatically re-initializes the sensor.
3. **Kalman Temperature Fusion**: `TempFusion` combines the AHT10 and BMP280 temperature readings using a scalar Kalman filter. Innovation gating rejects single-sensor spikes while allowing real temperature shifts confirmed by both sensors. When both sensors are healthy, the filter continuously learns the BMP280's temperature offset via an exponential moving average so the BMP280 can act as a calibrated backup if the AHT10 drops offline.
4. **Derived Metrics**: Validated pressure and fused temperature are passed to `FixedMath` to compute barometric altitude (hypsometric approximation) and MSL-reduced pressure using fixed-point Taylor series expansions.
5. **Display and Logging**: The `Dashboard` module renders a 2x2 grid of temperature (with 1-sigma uncertainty), humidity, MSL pressure, and altitude on the SSD1306 OLED, updating a sample-countdown progress bar every second.

## Contributing

Contributions are welcome. Please open an issue to discuss significant changes before submitting a pull request, and verify that the sketch compiles cleanly for `arduino:avr:nano` without introducing floating-point dependencies or committing `src/config/LocalConfig.h`.

## License

This project is licensed under the Zero-Clause BSD (0BSD) License. See [LICENSE](LICENSE) for details.
