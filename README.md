# Weather Forecaster - BMP180 + NeoPixel

NeoPixel weather indicator using BMP180 barometric pressure sensor and Zambretti forecasting algorithm.

![Weather Forecaster Device](images/IMG_2983.jpeg)

## Hardware

- **Arduino Pro Mini 3.3V @ 16MHz** (or compatible clone)
- **FTDI USB-Serial adapter** (for uploading)
- **BMP180** barometric pressure sensor (I2C)
- **NeoPixel** WS2812B LED (single pixel or strip)

## Wiring

```
Pro Mini    ->  Device
A4 (SDA)    ->  BMP180 SDA
A5 (SCL)    ->  BMP180 SCL
D9          ->  NeoPixel Data In
3.3V        ->  BMP180 VCC, NeoPixel VCC
GND         ->  BMP180 GND, NeoPixel GND
```

## How It Works

1. Reads barometric pressure (every 5 minutes initially, then hourly)
2. Adjusts pressure to sea level equivalent using temperature compensation
3. Stores last 4 readings to calculate pressure trend (rising/falling/steady)
4. Uses enhanced Zambretti algorithm to forecast weather based on:
   - Current barometric pressure (low/medium/high)
   - Rate of pressure change (fast/slow rising or falling)
5. Displays forecast as color across all 7 NeoPixels
6. Updates forecast at each new reading

## Color Code

The forecast uses all 10 colors based on current pressure and rate of change:

**High Pressure (>1023 hPa) - Good Weather:**
- **Bright Blue** - Settled fine (fast rising >1.5 hPa/hr): Very stable conditions
- **Sky Blue** - Fine weather (slow rising or steady): Good weather continuing
- **Yellow-Green** - Becoming unsettled (falling): High pressure breaking down

**Medium Pressure (1005-1023 hPa) - Variable:**
- **Green** - Fair conditions (rising or steady): Typical fair weather
- **Yellow** - Unsettled (slow falling -1.5 to -0.5 hPa/hr): Getting unsettled
- **Orange** - Rain likely (fast falling <-1.5 hPa/hr): Rain approaching

**Low Pressure (<1005 hPa) - Poor Weather:**
- **Cyan** - Becoming fine (rising): Weather improving
- **Red-Orange** - Rain (steady): Rainy conditions persist
- **Red** - Very unsettled (slow falling): Very poor weather
- **Purple** - Stormy (fast falling <-1.5 hPa/hr): Storm warning

## Startup Sequence

1. **Pixel 1 turns white (0.5s)** - System booting
2. **Pixel 2 turns green (0.5s)** - BMP180 sensor connected successfully
3. **Pixels turn off** - Taking initial reading
4. **All 7 pixels light up (at 5 minutes)** - First forecast ready, displays forecast color

## Error Indicators

- **All pixels flash red** - BMP180 sensor not detected (system halts)

## Building & Uploading

```bash
# Build for Pro Mini
pio run -e pro_mini_3v3_16mhz

# Upload via FTDI (connect FTDI adapter first)
pio run -e pro_mini_3v3_16mhz --target upload
```

## FTDI Connection

```
FTDI    ->  Pro Mini
DTR     ->  GRN (or DTR)
TXD     ->  RXI
RXD     ->  TXO
VCC     ->  VCC
GND     ->  GND
```

**Note:** Make sure your FTDI is set to 3.3V mode!

## Notes

- **Voltage:** 3.3V system (safe for BMP180)
- **Clock:** 16MHz (overclocked but works on most clones)
- **Altitude:** Set to 200m - pressure readings are automatically adjusted to sea level for accurate forecasting

## Reading Schedule

- **t = 0:00** - Boot, initial reading
- **t = 5:00** - 2nd reading, **first forecast displays**
- **t = 10:00** - 3rd reading, forecast updates
- **t = 15:00** - 4th reading, forecast updates
- **t = 1:15:00+** - Hourly readings from this point
- Needs at least 2 readings to calculate pressure trend
- More accurate forecasts after 4+ hours of operation
- **Resource usage:**
  - Flash: 9078 / 30720 bytes (29.6%)
  - RAM: 334 / 2048 bytes (16.3%)
  - Supports 7 NeoPixels with enhanced 10-color forecast system

## Customization

Edit `src/main.cpp`:
- **Set your altitude:** Update `#define ALTITUDE_METERS 200.0` with your elevation in meters
- Change NeoPixel pin: Update `#define NEO_PIN 9`
- Adjust brightness: `pixel.setBrightness(50)` (0-255)
- Modify color scheme in `forecastToColor()`
- Tune Zambretti thresholds in `getZambrettiForecast()` (pressure bands and trend rates)
- Change reading interval: `#define READING_INTERVAL 3600000UL` (milliseconds)

## Troubleshooting

**Red LED on startup:** BMP180 sensor not detected
- Check wiring (SDA/SCL connections)
- Verify BMP180 is powered at 3.3V
- Try adding 4.7kΩ pull-up resistors on SDA and SCL lines

**No NeoPixel response:**
- Check data pin connection (D9)
- Verify NeoPixel is powered
- Some NeoPixels are finicky with 3.3V logic - may need 5V data signal

## Alternative: ATtiny85 Version

See `[env:attiny85]` in `platformio.ini` for ATtiny85 configuration (requires ISP programmer and dummy SPI library).
