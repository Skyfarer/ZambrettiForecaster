#include <Arduino.h>
#include <SPI.h>
#include <Wire.h>
#include <Adafruit_NeoPixel.h>
#include <Adafruit_BMP085.h>

// Pin definitions
#ifndef NEO_PIN
#define NEO_PIN 1
#endif
#define NUM_PIXELS 7

// Timing
#define READING_INTERVAL 3600000UL  // 1 hour
#define STARTUP_INTERVAL 300000UL   // 5 minutes for first few readings

// Location
#define ALTITUDE_METERS 200.0  // Elevation above sea level

// Pressure history (reduced to save flash)
#define HISTORY_SIZE 4
float pressureHistory[HISTORY_SIZE];
uint8_t historyIndex = 0;
uint8_t historyCount = 0;
unsigned long lastReadingTime = 0;

// Objects
// Try NEO_RGB if colors are wrong, or NEO_GRBW for RGBW strips
Adafruit_NeoPixel pixel(NUM_PIXELS, NEO_PIN, NEO_GRB + NEO_KHZ800);
Adafruit_BMP085 bmp;

// Zambretti forecast codes
enum Forecast {
  SETTLED_FINE,
  FINE_WEATHER,
  BECOMING_FINE,
  FAIR,
  BECOMING_UNSETTLED,
  UNSETTLED,
  RAIN_LIKELY,
  RAIN,
  VERY_UNSETTLED,
  STORMY
};

// Forward declarations
float getPressureTrend();
Forecast getZambrettiForecast(float currentPressure, float trend);
uint32_t forecastToColor(Forecast forecast);

void setup() {
  // Initialize NeoPixel
  pixel.begin();
  pixel.setBrightness(50);
  pixel.clear();

  // Stage 1: Boot - Light up first pixel (white)
  pixel.setPixelColor(0, pixel.Color(255, 255, 255));
  pixel.show();
  delay(500);

  // Initialize BMP180
  if (!bmp.begin()) {
    // Red = sensor error - flash all pixels
    for(int i = 0; i < 5; i++) {
      for(int p = 0; p < NUM_PIXELS; p++) {
        pixel.setPixelColor(p, pixel.Color(255, 0, 0));
      }
      pixel.show();
      delay(200);
      pixel.clear();
      pixel.show();
      delay(200);
    }
    while(1); // Halt
  }

  // Stage 2: BMP180 connected - Light up second pixel (green)
  pixel.setPixelColor(1, pixel.Color(0, 255, 0));
  pixel.show();
  delay(500);

  // Initial reading
  pressureHistory[0] = bmp.readSealevelPressure(ALTITUDE_METERS) / 100.0; // Convert to hPa (sea level)
  historyCount = 1;
  lastReadingTime = millis();

  // Stage 3: Show initial forecast immediately
  float trend = getPressureTrend(); // Will be 0 with only 1 reading
  Forecast forecast = getZambrettiForecast(pressureHistory[0], trend);
  uint32_t color = forecastToColor(forecast);
  for(int i = 0; i < NUM_PIXELS; i++) {
    pixel.setPixelColor(i, color);
  }
  pixel.show();
}

// Calculate pressure trend in hPa/hour
float getPressureTrend() {
  if (historyCount < 2) return 0;

  float oldestPressure = pressureHistory[(historyIndex + HISTORY_SIZE - historyCount + 1) % HISTORY_SIZE];
  float newestPressure = pressureHistory[historyIndex];
  float hoursElapsed = (historyCount - 1);

  return (newestPressure - oldestPressure) / hoursElapsed;
}

// Enhanced Zambretti algorithm with rate-of-change sensitivity
Forecast getZambrettiForecast(float currentPressure, float trend) {
  // Pressure thresholds in hPa
  const float PRESSURE_LOW = 1005.0;
  const float PRESSURE_HIGH = 1023.0;

  // Trend thresholds in hPa/hour (now with fast/slow distinctions)
  const float TREND_FAST_RISING = 1.5;
  const float TREND_RISING = 0.5;
  const float TREND_FALLING = -0.5;
  const float TREND_FAST_FALLING = -1.5;

  // Determine pressure category
  bool isLow = currentPressure < PRESSURE_LOW;
  bool isHigh = currentPressure > PRESSURE_HIGH;

  // HIGH PRESSURE: Generally good weather, watch for deterioration
  if (isHigh) {
    if (trend > TREND_FAST_RISING) return SETTLED_FINE;      // Fast rise: Very stable
    if (trend > TREND_RISING) return FINE_WEATHER;           // Slow rise: Good weather
    if (trend > TREND_FALLING) return FINE_WEATHER;          // Steady: Still fine
    return BECOMING_UNSETTLED;                               // Falling: Weather changing
  }

  // LOW PRESSURE: Generally poor weather, watch for improvement
  if (isLow) {
    if (trend < TREND_FAST_FALLING) return STORMY;           // Fast fall: Storms coming
    if (trend < TREND_FALLING) return VERY_UNSETTLED;        // Slow fall: Very poor
    if (trend < TREND_RISING) return RAIN;                   // Steady: Rainy conditions
    return BECOMING_FINE;                                    // Rising: Improving
  }

  // MEDIUM PRESSURE: Depends heavily on trend
  if (trend > TREND_RISING) return FAIR;                     // Rising: Fair conditions
  if (trend > TREND_FALLING) return FAIR;                    // Steady: Fair conditions
  if (trend > TREND_FAST_FALLING) return UNSETTLED;          // Slow fall: Getting unsettled
  return RAIN_LIKELY;                                        // Fast fall: Rain approaching
}

// Map forecast to NeoPixel color
uint32_t forecastToColor(Forecast forecast) {
  switch(forecast) {
    case SETTLED_FINE:
      return pixel.Color(0, 0, 255);      // Bright Blue
    case FINE_WEATHER:
      return pixel.Color(0, 100, 255);    // Sky Blue
    case BECOMING_FINE:
      return pixel.Color(0, 255, 200);    // Cyan
    case FAIR:
      return pixel.Color(0, 255, 0);      // Green
    case BECOMING_UNSETTLED:
      return pixel.Color(200, 255, 0);    // Yellow-Green
    case UNSETTLED:
      return pixel.Color(255, 200, 0);    // Yellow
    case RAIN_LIKELY:
      return pixel.Color(255, 100, 0);    // Orange
    case RAIN:
      return pixel.Color(255, 50, 0);     // Red-Orange
    case VERY_UNSETTLED:
      return pixel.Color(255, 0, 0);      // Red
    case STORMY:
      return pixel.Color(150, 0, 150);    // Purple
    default:
      return pixel.Color(255, 255, 255);  // White (error)
  }
}

void loop() {
  unsigned long currentTime = millis();
  unsigned long interval = (historyCount < HISTORY_SIZE) ? STARTUP_INTERVAL : READING_INTERVAL;

  // Check if it's time for a new reading
  if (currentTime - lastReadingTime >= interval) {
    // Read current pressure
    float currentPressure = bmp.readSealevelPressure(ALTITUDE_METERS) / 100.0; // hPa (sea level)

    // Store in history
    historyIndex = (historyIndex + 1) % HISTORY_SIZE;
    pressureHistory[historyIndex] = currentPressure;
    if (historyCount < HISTORY_SIZE) historyCount++;

    lastReadingTime = currentTime;

    // Calculate trend and get forecast
    float trend = getPressureTrend();
    Forecast forecast = getZambrettiForecast(currentPressure, trend);

    // Update all NeoPixels with forecast color
    uint32_t color = forecastToColor(forecast);
    for(int i = 0; i < NUM_PIXELS; i++) {
      pixel.setPixelColor(i, color);
    }
    pixel.show();
  }

  // Small delay to prevent tight looping
  delay(100);
}
