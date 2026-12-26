#include <Arduino.h>
#include <SPI.h>
#include <WiFi.h>
#include <time.h>
#include <math.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>
#include <Preferences.h>

// =====================================
// WIFI CREDENTIALS
// =====================================

const char* WIFI_SSID = "YOUR_WIFI_NAME";
const char* WIFI_PASSWORD = "YOUR_WIFI_PASSWORD";

// =====================================
// VARIABLES
// =====================================
double latitude = 0.0;
double longitude = 0.0;

String detectedCity = "Unknown";
bool locationReady = false;

unsigned long lastWeatherUpdate = 0;
const unsigned long WEATHER_INTERVAL = 600000UL;

// Reliability timers
unsigned long lastWiFiAttempt = 0;
unsigned long lastLocationAttempt = 0;

const unsigned long WIFI_RETRY_INTERVAL = 15000UL;
const unsigned long LOCATION_RETRY_INTERVAL = 300000UL;

// Sunrise and sunset as minutes after midnight
int sunriseMinutes = 360;
int sunsetMinutes = 1080;

// Persistent weather storage
Preferences weatherPrefs;
String cachedWeatherJson = "";
String lastUpdatedText = "UPD --";

// =====================================
// ESP32-C6 LCD PIN CONFIGURATION
// =====================================
#define LCD_MOSI  6
#define LCD_SCLK  7
#define LCD_CS    14
#define LCD_DC    15
#define LCD_RST   21
#define LCD_BL    22

// =====================================
// DISPLAY CONFIGURATION
// =====================================
#define LCD_WIDTH  320
#define LCD_HEIGHT 172
#define LCD_OFFSET_X 0
#define LCD_OFFSET_Y 34

SPIClass lcdSPI(FSPI);

// RGB565 colours
#define BLACK   0x0000
#define RED     0xF800
#define GREEN   0x07E0
#define BLUE    0x001F
#define WHITE   0xFFFF
#define YELLOW  0xFFE0

// =====================================
// LOW LEVEL DISPLAY FUNCTIONS
// =====================================
void lcdCommand(uint8_t cmd) {
  lcdSPI.beginTransaction(SPISettings(40000000, MSBFIRST, SPI_MODE0));
  digitalWrite(LCD_CS, LOW);
  digitalWrite(LCD_DC, LOW);
  lcdSPI.transfer(cmd);
  digitalWrite(LCD_CS, HIGH);
  lcdSPI.endTransaction();
}

void lcdData(uint8_t data) {
  lcdSPI.beginTransaction(SPISettings(40000000, MSBFIRST, SPI_MODE0));
  digitalWrite(LCD_CS, LOW);
  digitalWrite(LCD_DC, HIGH);
  lcdSPI.transfer(data);
  digitalWrite(LCD_CS, HIGH);
  lcdSPI.endTransaction();
}

// =====================================
// SET DISPLAY DRAWING WINDOW
// =====================================
void setWindow(uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1) {
  x0 += LCD_OFFSET_X;
  x1 += LCD_OFFSET_X;
  y0 += LCD_OFFSET_Y;
  y1 += LCD_OFFSET_Y;

  lcdCommand(0x2A);
  lcdData(x0 >> 8);
  lcdData(x0 & 0xFF);
  lcdData(x1 >> 8);
  lcdData(x1 & 0xFF);

  lcdCommand(0x2B);
  lcdData(y0 >> 8);
  lcdData(y0 & 0xFF);
  lcdData(y1 >> 8);
  lcdData(y1 & 0xFF);

  lcdCommand(0x2C);
}

// =====================================
// DRAW SOLID RECTANGLE
// =====================================
void fillRect(uint16_t x, uint16_t y, uint16_t w, uint16_t h, uint16_t colour) {
  if (x >= LCD_WIDTH || y >= LCD_HEIGHT) return;

  if (x + w > LCD_WIDTH) w = LCD_WIDTH - x;
  if (y + h > LCD_HEIGHT) h = LCD_HEIGHT - y;

  if (w == 0 || h == 0) return;

  setWindow(x, y, x + w - 1, y + h - 1);

  lcdSPI.beginTransaction(SPISettings(40000000, MSBFIRST, SPI_MODE0));
  digitalWrite(LCD_CS, LOW);
  digitalWrite(LCD_DC, HIGH);

  uint32_t pixels = (uint32_t)w * h;
  for (uint32_t i = 0; i < pixels; i++) {
    lcdSPI.transfer(colour >> 8);
    lcdSPI.transfer(colour & 0xFF);
  }

  digitalWrite(LCD_CS, HIGH);
  lcdSPI.endTransaction();
}

// =====================================
// DISPLAY INITIALIZATION
// =====================================
void initDisplay() {
  pinMode(LCD_CS, OUTPUT);
  pinMode(LCD_DC, OUTPUT);
  pinMode(LCD_RST, OUTPUT);
  pinMode(LCD_BL, OUTPUT);

  digitalWrite(LCD_CS, HIGH);
  digitalWrite(LCD_BL, LOW);

  lcdSPI.begin(LCD_SCLK, -1, LCD_MOSI, LCD_CS);

  // Hardware reset
  digitalWrite(LCD_RST, HIGH);
  delay(50);
  digitalWrite(LCD_RST, LOW);
  delay(50);
  digitalWrite(LCD_RST, HIGH);
  delay(150);

  // Sleep out
  lcdCommand(0x11);
  delay(120);

  // Landscape orientation — preserve working configuration
  lcdCommand(0x36);
  lcdData(0xA0);

  // RGB565 colour mode
  lcdCommand(0x3A);
  lcdData(0x05);

  // Display inversion
  lcdCommand(0x21);

  // Normal display mode
  lcdCommand(0x13);

  // Display on
  lcdCommand(0x29);
  delay(100);

  // Backlight
  analogWrite(LCD_BL, 128);
}

// =====================================
// BASIC 5x7 BITMAP FONT
// =====================================
const uint8_t font5x7[][5] = {
  {0x00,0x00,0x00,0x00,0x00}, // Space
  {0x3E,0x51,0x49,0x45,0x3E}, // 0
  {0x00,0x42,0x7F,0x40,0x00}, // 1
  {0x42,0x61,0x51,0x49,0x46}, // 2
  {0x21,0x41,0x45,0x4B,0x31}, // 3
  {0x18,0x14,0x12,0x7F,0x10}, // 4
  {0x27,0x45,0x45,0x45,0x39}, // 5
  {0x3C,0x4A,0x49,0x49,0x30}, // 6
  {0x01,0x71,0x09,0x05,0x03}, // 7
  {0x36,0x49,0x49,0x49,0x36}, // 8
  {0x06,0x49,0x49,0x29,0x1E}, // 9

  {0x7E,0x11,0x11,0x11,0x7E}, // A
  {0x7F,0x49,0x49,0x49,0x36}, // B
  {0x3E,0x41,0x41,0x41,0x22}, // C
  {0x7F,0x41,0x41,0x22,0x1C}, // D
  {0x7F,0x49,0x49,0x49,0x41}, // E
  {0x7F,0x09,0x09,0x09,0x01}, // F
  {0x3E,0x41,0x49,0x49,0x7A}, // G
  {0x7F,0x08,0x08,0x08,0x7F}, // H
  {0x00,0x41,0x7F,0x41,0x00}, // I
  {0x20,0x40,0x41,0x3F,0x01}, // J
  {0x7F,0x08,0x14,0x22,0x41}, // K
  {0x7F,0x40,0x40,0x40,0x40}, // L
  {0x7F,0x02,0x0C,0x02,0x7F}, // M
  {0x7F,0x04,0x08,0x10,0x7F}, // N
  {0x3E,0x41,0x41,0x41,0x3E}, // O
  {0x7F,0x09,0x09,0x09,0x06}, // P
  {0x3E,0x41,0x51,0x21,0x5E}, // Q
  {0x7F,0x09,0x19,0x29,0x46}, // R
  {0x46,0x49,0x49,0x49,0x31}, // S
  {0x01,0x01,0x7F,0x01,0x01}, // T
  {0x3F,0x40,0x40,0x40,0x3F}, // U
  {0x1F,0x20,0x40,0x20,0x1F}, // V
  {0x3F,0x40,0x38,0x40,0x3F}, // W
  {0x63,0x14,0x08,0x14,0x63}, // X
  {0x07,0x08,0x70,0x08,0x07}, // Y
  {0x61,0x51,0x49,0x45,0x43}  // Z
};

// =====================================
// DRAW ONE PIXEL
// =====================================
void drawPixel(uint16_t x, uint16_t y, uint16_t colour) {
  if (x >= LCD_WIDTH || y >= LCD_HEIGHT) return;
  fillRect(x, y, 1, 1, colour);
}

// =====================================
// DRAW CHARACTER
// =====================================
void drawChar(int x, int y, char c, uint16_t colour, uint8_t scale) {
  int index;

  if (c >= '0' && c <= '9')
    index = c - '0' + 1;
  else if (c >= 'A' && c <= 'Z')
    index = c - 'A' + 11;
  else if (c >= 'a' && c <= 'z')
    index = c - 'a' + 11;
  else
    index = 0;

  for (int col = 0; col < 5; col++) {
    for (int row = 0; row < 7; row++) {
      if (font5x7[index][col] & (1 << row)) {
        fillRect(
          x + col * scale,
          y + row * scale,
          scale,
          scale,
          colour
        );
      }
    }
  }
}

// =====================================
// DRAW TEXT
// =====================================
void drawText(int x, int y, const char* text, uint16_t colour, uint8_t scale) {
  while (*text) {
    drawChar(x, y, *text, colour, scale);
    x += 6 * scale;
    text++;
  }
}

// =====================================
// WIFI SIGNAL INDICATOR
// =====================================
void updateWiFiStatus() {
  static unsigned long lastUpdate = 0;

  if (millis() - lastUpdate < 5000 && lastUpdate != 0) return;
  lastUpdate = millis();

  fillRect(145, 3, 100, 23, BLACK);

  const uint16_t WIFI_GREEN = 0x07E0;
  const uint16_t WIFI_YELLOW = 0xFFE0;
  const uint16_t WIFI_RED = 0xF800;

  int rssi = -100;
  uint16_t signalColor = WIFI_RED;
  bool connected = (WiFi.status() == WL_CONNECTED);

  if (connected) {
    rssi = WiFi.RSSI();

    if (rssi >= -67) signalColor = WIFI_GREEN;
    else if (rssi >= -75) signalColor = WIFI_YELLOW;
  }

  if (connected) {
    const int centerX = 166;
    const int centerY = 21;

    // Three narrow curved Wi-Fi arcs
    for (int arc = 0; arc < 3; arc++) {
      int radius = 6 + (arc * 3);

      for (int px = -radius; px <= radius; px++) {
        int py = (int)sqrt((float)(radius * radius - px * px));
        drawPixel(centerX + px, centerY - py, signalColor);
      }
    }

    fillRect(centerX - 1, centerY, 3, 3, signalColor);

    char signalText[8];
    snprintf(signalText, sizeof(signalText), "%d", rssi);
    drawText(185, 8, signalText, WHITE, 1);
  } else {
    drawText(185, 8, "OFF", WIFI_RED, 1);
  }
}

// =====================================
// WIFI SETUP & LOCAL TIME
// =====================================
void connectWiFiAndTime() {
  Serial.println("Connecting to WiFi...");

  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);

  int attempts = 0;
  while (WiFi.status() != WL_CONNECTED && attempts < 40) {
    delay(500);
    Serial.print(".");
    attempts++;
  }

  if (WiFi.status() == WL_CONNECTED) {
    Serial.println("\nWiFi Connected!");
    Serial.print("IP Address: ");
    Serial.println(WiFi.localIP());

    // Time Set to: UTC+6 -- Make Changes according to desired TimeZone. 
    configTime(6 * 3600, 0, "pool.ntp.org");

    Serial.println("Synchronising time...");
    struct tm timeinfo;

    if (getLocalTime(&timeinfo, 15000)) {
      Serial.println("Time synchronised!");
      Serial.println(&timeinfo, "%A, %d %B %Y %H:%M:%S");
    } else {
      Serial.println("Time synchronisation failed.");
    }
  } else {
    Serial.println("\nWiFi connection failed!");
  }
}

// =====================================
// UPDATE CLOCK
// =====================================
void updateClock() {
  static int lastMinute = -1;
  static int lastDay = -1;

  struct tm timeinfo;

  if (getLocalTime(&timeinfo, 1000)) {
    if (timeinfo.tm_min != lastMinute || timeinfo.tm_yday != lastDay) {
      lastMinute = timeinfo.tm_min;
      lastDay = timeinfo.tm_yday;

      int hour12 = timeinfo.tm_hour % 12;
      if (hour12 == 0) hour12 = 12;

      char clockText[12];
      snprintf(
        clockText, sizeof(clockText), "%02d:%02d %s",
        hour12,
        timeinfo.tm_min,
        timeinfo.tm_hour >= 12 ? "PM" : "AM"
      );

      const char* months[] = {
        "JAN", "FEB", "MAR", "APR",
        "MAY", "JUN", "JUL", "AUG",
        "SEP", "OCT", "NOV", "DEC"
      };

      char dateText[16];
      snprintf(
        dateText, sizeof(dateText), "%02d %s %04d",
        timeinfo.tm_mday,
        months[timeinfo.tm_mon],
        timeinfo.tm_year + 1900
      );

      fillRect(246, 3, 70, 24, BLACK);
      drawText(250, 7, clockText, WHITE, 1);
      drawText(250, 17, dateText, GREEN, 1);
    }
  }
}

// =====================================
// DETECT LOCATION
// =====================================
void detectLocation() {
  Serial.println("Detecting location...");

  WiFiClientSecure client;
  client.setInsecure();

  HTTPClient http;

  if (!http.begin(client, "https://ipwho.is/")) {
    Serial.println("Location service unavailable.");
    return;
  }

  int httpCode = http.GET();

  if (httpCode == HTTP_CODE_OK) {
    JsonDocument doc;
    DeserializationError error = deserializeJson(doc, http.getString());

    if (!error) {
      bool success = doc["success"] | false;

      if (!success) {
        Serial.println("Location lookup was unsuccessful.");
        http.end();
        return;
      }

      latitude = doc["latitude"] | 0.0;
      longitude = doc["longitude"] | 0.0;
      detectedCity = doc["city"] | "Unknown";

      if (latitude != 0.0 && longitude != 0.0) {
        locationReady = true;

        weatherPrefs.putString("city", detectedCity);
        weatherPrefs.putString("lat", String(latitude, 6));
        weatherPrefs.putString("lon", String(longitude, 6));

        Serial.println("Location detected!");
        Serial.print("City: ");
        Serial.println(detectedCity);
        Serial.print("Latitude: ");
        Serial.println(latitude, 4);
        Serial.print("Longitude: ");
        Serial.println(longitude, 4);
      } else {
        Serial.println("Invalid location coordinates.");
      }
    } else {
      Serial.println("Could not read location data.");
    }
  } else {
    Serial.print("Location request failed: ");
    Serial.println(httpCode);
  }

  http.end();
}

// =====================================
// WEATHER ICONS
// =====================================
void drawWeatherIcon(int x, int y, int code, bool isNight) {
  const uint16_t ICON_CLOUD = 0xC618;
  const uint16_t ICON_HIGHLIGHT = 0xFFFF;
  const uint16_t ICON_RAIN = 0x07FF;
  const uint16_t ICON_SUN = 0xFEA0;
  const uint16_t ICON_LIGHTNING = 0xFD20;
  const uint16_t ICON_MOON = 0xFFE0;

  fillRect(x, y, 48, 48, BLACK);

  auto drawSun = [&](int sx, int sy) {
    fillRect(sx + 17, sy, 6, 7, ICON_SUN);
    fillRect(sx + 17, sy + 31, 6, 7, ICON_SUN);
    fillRect(sx, sy + 17, 7, 6, ICON_SUN);
    fillRect(sx + 33, sy + 17, 7, 6, ICON_SUN);

    fillRect(sx + 6, sy + 6, 6, 6, ICON_SUN);
    fillRect(sx + 28, sy + 6, 6, 6, ICON_SUN);
    fillRect(sx + 6, sy + 28, 6, 6, ICON_SUN);
    fillRect(sx + 28, sy + 28, 6, 6, ICON_SUN);

    fillRect(sx + 12, sy + 10, 16, 20, ICON_SUN);
    fillRect(sx + 10, sy + 12, 20, 16, ICON_SUN);
  };

  // Crescent made by subtracting one filled circle from another.
  // The moon remains inside the 48x48 icon area.
  auto drawMoon = [&](int mx, int my) {
    for (int row = -12; row <= 12; row++) {
      int halfWidth = (int)sqrt((float)(144 - row * row));
      fillRect(mx - halfWidth, my + row, halfWidth * 2 + 1, 1, ICON_MOON);
    }

    // Offset dark circle creates a crescent opening to the right.
    for (int row = -11; row <= 11; row++) {
      int halfWidth = (int)sqrt((float)(121 - row * row));
      fillRect(mx + 7 - halfWidth, my - 4 + row,
               halfWidth * 2 + 1, 1, BLACK);
    }

    // Stars
    fillRect(mx - 18, my - 10, 3, 3, WHITE);
    fillRect(mx + 15, my - 15, 3, 3, WHITE);
    fillRect(mx - 15, my + 13, 2, 2, WHITE);
  };

  auto drawCloud = [&](int cx, int cy) {
    fillRect(cx + 7, cy + 18, 34, 16, ICON_CLOUD);
    fillRect(cx + 11, cy + 11, 16, 18, ICON_CLOUD);
    fillRect(cx + 22, cy + 6, 16, 23, ICON_CLOUD);
    fillRect(cx + 33, cy + 15, 9, 15, ICON_CLOUD);

    fillRect(cx + 14, cy + 12, 9, 3, ICON_HIGHLIGHT);
    fillRect(cx + 26, cy + 8, 8, 3, ICON_HIGHLIGHT);
  };

  // CLEAR SKY
  if (code == 0) {
    if (isNight) drawMoon(x + 24, y + 24);
    else drawSun(x + 4, y + 4);
  }

  // MAINLY CLEAR
  else if (code == 1) {
    if (isNight) drawMoon(x + 23, y + 20);
    else drawSun(x + 1, y + 1);

    drawCloud(x + 2, y + 14);
  }

  // PARTLY CLOUDY / OVERCAST
  else if (code == 2 || code == 3) {
    drawCloud(x + 2, y + 5);
  }

  // FOG
  else if (code == 45 || code == 48) {
    fillRect(x + 5, y + 9, 37, 5, ICON_CLOUD);
    fillRect(x + 11, y + 19, 30, 5, ICON_CLOUD);
    fillRect(x + 4, y + 29, 38, 5, ICON_CLOUD);
    fillRect(x + 12, y + 39, 27, 4, ICON_CLOUD);
  }

  // DRIZZLE
  else if (code >= 51 && code <= 57) {
    drawCloud(x + 2, y + 2);

    fillRect(x + 12, y + 37, 4, 6, ICON_RAIN);
    fillRect(x + 10, y + 42, 3, 4, ICON_RAIN);
    fillRect(x + 26, y + 37, 4, 6, ICON_RAIN);
    fillRect(x + 24, y + 42, 3, 4, ICON_RAIN);
  }

  // RAIN / RAIN SHOWERS
  else if ((code >= 61 && code <= 67) || (code >= 80 && code <= 82)) {
    drawCloud(x + 2, y);

    fillRect(x + 9, y + 36, 4, 6, ICON_RAIN);
    fillRect(x + 6, y + 41, 4, 5, ICON_RAIN);
    fillRect(x + 23, y + 36, 4, 6, ICON_RAIN);
    fillRect(x + 20, y + 41, 4, 5, ICON_RAIN);
    fillRect(x + 37, y + 36, 4, 6, ICON_RAIN);
    fillRect(x + 34, y + 41, 4, 5, ICON_RAIN);
  }

  // SNOW
  else if ((code >= 71 && code <= 77) || (code >= 85 && code <= 86)) {
    drawCloud(x + 2, y);

    fillRect(x + 9, y + 38, 8, 3, ICON_HIGHLIGHT);
    fillRect(x + 12, y + 35, 3, 9, ICON_HIGHLIGHT);
    fillRect(x + 29, y + 38, 8, 3, ICON_HIGHLIGHT);
    fillRect(x + 32, y + 35, 3, 9, ICON_HIGHLIGHT);
  }

  // THUNDERSTORM
  else if (code >= 95 && code <= 99) {
    drawCloud(x + 2, y);

    fillRect(x + 25, y + 31, 8, 5, ICON_LIGHTNING);
    fillRect(x + 20, y + 36, 9, 5, ICON_LIGHTNING);
    fillRect(x + 17, y + 40, 8, 5, ICON_LIGHTNING);
    fillRect(x + 14, y + 44, 6, 3, ICON_LIGHTNING);
  }

  // UNKNOWN WEATHER
  else {
    drawCloud(x + 2, y + 5);
  }
}

// =====================================
// LIVE WEATHER
// =====================================
void fetchWeather(const String& savedJson = "") {
  bool usingSavedData = savedJson.length() > 0;
  String response;

  // RESTORE SAVED WEATHER
  if (usingSavedData) {
    Serial.println("Restoring saved weather...");
    response = savedJson;
  }

  // FETCH FRESH WEATHER
  else {
    if (WiFi.status() != WL_CONNECTED || !locationReady) {
      Serial.println("WiFi or location unavailable.");
      return;
    }

    Serial.println("Fetching local weather...");

    WiFiClientSecure client;
    client.setInsecure();

    HTTPClient http;

    String weatherURL =
      "https://api.open-meteo.com/v1/forecast?latitude=" +
      String(latitude, 4) +
      "&longitude=" + String(longitude, 4) +
      "&current=temperature_2m,relative_humidity_2m,"
      "apparent_temperature,weather_code,wind_speed_10m"
      "&daily=temperature_2m_max,temperature_2m_min,uv_index_max,sunrise,sunset"
      "&timezone=auto";

    if (!http.begin(client, weatherURL)) {
      Serial.println("Could not start weather request.");
      return;
    }

    int httpCode = http.GET();

    if (httpCode != HTTP_CODE_OK) {
      Serial.print("Weather request failed: ");
      Serial.println(httpCode);
      http.end();
      return;
    }

    response = http.getString();
    http.end();
  }

  // READ WEATHER JSON
  JsonDocument doc;
  DeserializationError error = deserializeJson(doc, response);

  if (error) {
    Serial.print("JSON error: ");
    Serial.println(error.c_str());
    return;
  }

  // Read current weather
  float temperature = doc["current"]["temperature_2m"] | 0.0;
  float feelsLike = doc["current"]["apparent_temperature"] | 0.0;
  int humidity = doc["current"]["relative_humidity_2m"] | 0;
  float wind = doc["current"]["wind_speed_10m"] | 0.0;
  int weatherCode = doc["current"]["weather_code"] | -1;

  // Today's forecast high and low
  float dailyHigh = 0.0;
  float dailyLow = 0.0;
  bool highAvailable = false;
  bool lowAvailable = false;

  if (!doc["daily"]["temperature_2m_max"][0].isNull()) {
    dailyHigh = doc["daily"]["temperature_2m_max"][0] | 0.0;
    highAvailable = true;
  }

  if (!doc["daily"]["temperature_2m_min"][0].isNull()) {
    dailyLow = doc["daily"]["temperature_2m_min"][0] | 0.0;
    lowAvailable = true;
  }

  // Today's maximum UV index
  float uvMax = 0.0;
  bool uvAvailable = false;

  if (!doc["daily"]["uv_index_max"][0].isNull()) {
    uvMax = doc["daily"]["uv_index_max"][0] | 0.0;
    uvAvailable = true;
  }

  // Today's sunrise and sunset
  // Keep defaults if the API fields are missing or malformed.
  sunriseMinutes = 360;
  sunsetMinutes = 1080;

  if (!doc["daily"]["sunrise"][0].isNull()) {
    String sunriseText = doc["daily"]["sunrise"][0].as<String>();

    if (sunriseText.length() >= 16) {
      int parsedHour = sunriseText.substring(11, 13).toInt();
      int parsedMinute = sunriseText.substring(14, 16).toInt();

      if (parsedHour >= 0 && parsedHour <= 23 &&
          parsedMinute >= 0 && parsedMinute <= 59) {
        sunriseMinutes = parsedHour * 60 + parsedMinute;
      }
    }
  }

  if (!doc["daily"]["sunset"][0].isNull()) {
    String sunsetText = doc["daily"]["sunset"][0].as<String>();

    if (sunsetText.length() >= 16) {
      int parsedHour = sunsetText.substring(11, 13).toInt();
      int parsedMinute = sunsetText.substring(14, 16).toInt();

      if (parsedHour >= 0 && parsedHour <= 23 &&
          parsedMinute >= 0 && parsedMinute <= 59) {
        sunsetMinutes = parsedHour * 60 + parsedMinute;
      }
    }
  }

  // Only save after JSON was parsed and readings extracted.
  if (!usingSavedData) {
    struct tm updateTime;

    if (getLocalTime(&updateTime, 1000)) {
      char timeText[20];

      snprintf(
        timeText, sizeof(timeText), "%02d:%02d %s",
        (updateTime.tm_hour % 12 == 0) ? 12 : updateTime.tm_hour % 12,
        updateTime.tm_min,
        updateTime.tm_hour >= 12 ? "PM" : "AM"
      );

      lastUpdatedText = "UPD " + String(timeText);
    } else {
      lastUpdatedText = "UPD --";
    }

    weatherPrefs.putString("weather_json", response);
    weatherPrefs.putString("updated", lastUpdatedText);
    Serial.println("Weather successfully saved to flash.");
  }

  // Interpret weather conditions
  const char* condition = "UNKNOWN";

  if (weatherCode == 0)
    condition = "CLEAR SKY";
  else if (weatherCode >= 1 && weatherCode <= 3)
    condition = "PARTLY CLOUDY";
  else if (weatherCode == 45 || weatherCode == 48)
    condition = "FOGGY";
  else if (weatherCode >= 51 && weatherCode <= 57)
    condition = "DRIZZLE";
  else if (weatherCode >= 61 && weatherCode <= 67)
    condition = "RAIN";
  else if (weatherCode >= 71 && weatherCode <= 77)
    condition = "SNOW";
  else if (weatherCode >= 80 && weatherCode <= 82)
    condition = "RAIN SHOWERS";
  else if (weatherCode >= 85 && weatherCode <= 86)
    condition = "SNOW SHOWERS";
  else if (weatherCode >= 95 && weatherCode <= 99)
    condition = "THUNDERSTORM";

  // Serial weather information
  Serial.println();
  Serial.println("===== LOCAL WEATHER =====");
  Serial.print("Location: ");
  Serial.println(detectedCity);
  Serial.printf("Temperature: %.1f C\n", temperature);
  Serial.printf("Feels like: %.1f C\n", feelsLike);
  Serial.printf("Humidity: %d%%\n", humidity);
  Serial.printf("Wind: %.1f km/h\n", wind);
  Serial.print("Condition: ");
  Serial.println(condition);

  if (uvAvailable) {
    Serial.printf("Today's maximum UV: %.1f\n", uvMax);
  }

  Serial.printf("Sunrise: %02d:%02d\n", sunriseMinutes / 60, sunriseMinutes % 60);
  Serial.printf("Sunset: %02d:%02d\n", sunsetMinutes / 60, sunsetMinutes % 60);
  Serial.println("=========================");

  // Clear main dashboard data areas
  fillRect(8, 30, 304, 65, BLACK);
  fillRect(8, 108, 304, 48, BLACK);

  // Determine local day/night using API sunrise/sunset
  struct tm currentTime;
  bool isNight = false;

  if (getLocalTime(&currentTime, 1000)) {
    int currentMinutes = currentTime.tm_hour * 60 + currentTime.tm_min;
    isNight = (currentMinutes < sunriseMinutes ||
               currentMinutes >= sunsetMinutes);
  }

  // Draw current weather icon
  drawWeatherIcon(82, 34, weatherCode, isNight);

  // Main temperature
  char tempText[12];
  snprintf(tempText, sizeof(tempText), "%.0fC", temperature);
  drawText(8, 34, tempText, YELLOW, 4);
  drawText(8, 66, lastUpdatedText.c_str(), WHITE, 1);

  // Condition and feels-like temperature
  drawText(140, 42, condition, WHITE, 1);

  char feelsText[24];
  snprintf(feelsText, sizeof(feelsText), "FEELS LIKE %.0fC", feelsLike);
  drawText(140, 60, feelsText, GREEN, 1);

  // Daily high
  drawText(235, 34, "HIGH", YELLOW, 1);

  char highText[10];
  if (highAvailable) {
    snprintf(highText, sizeof(highText), "%.0fC", dailyHigh);
  } else {
    snprintf(highText, sizeof(highText), "--");
  }
  drawText(235, 46, highText, YELLOW, 2);

  // Daily low
  drawText(235, 68, "LOW", 0x07FF, 1);

  char lowText[10];
  if (lowAvailable) {
    snprintf(lowText, sizeof(lowText), "%.0fC", dailyLow);
  } else {
    snprintf(lowText, sizeof(lowText), "--");
  }
  drawText(235, 80, lowText, 0x07FF, 2);

  // Humidity
  drawText(12, 115, "HUMIDITY", GREEN, 1);

  char humidityText[8];
  snprintf(humidityText, sizeof(humidityText), "%d%%", humidity);
  drawText(12, 140, humidityText, WHITE, 2);

  // Wind speed
  drawText(120, 115, "WIND", GREEN, 1);

  char windText[16];
  snprintf(windText, sizeof(windText), "%.0f KMH", wind);
  drawText(120, 140, windText, WHITE, 1);

  // UV maximum
  drawText(235, 115, "UV MAX", GREEN, 1);

  char uvText[8];
  if (uvAvailable) {
    snprintf(uvText, sizeof(uvText), "%.1f", uvMax);
  } else {
    snprintf(uvText, sizeof(uvText), "--");
  }
  drawText(235, 140, uvText, WHITE, 2);
}

// =====================================
// ARDUINO SETUP
// =====================================
void setup() {
  initDisplay();
  Serial.begin(115200);

  // Initialise flash storage
  weatherPrefs.begin("weather", false);

  // Restore saved weather and update label
  cachedWeatherJson = weatherPrefs.getString("weather_json", "");
  lastUpdatedText = weatherPrefs.getString("updated", "UPD --");

  // Restore saved city
  detectedCity = weatherPrefs.getString("city", "Unknown");

  // Restore saved coordinates
  String savedLat = weatherPrefs.getString("lat", "");
  String savedLon = weatherPrefs.getString("lon", "");

  if (savedLat.length() > 0 && savedLon.length() > 0) {
    latitude = savedLat.toDouble();
    longitude = savedLon.toDouble();

    if (latitude != 0.0 && longitude != 0.0) {
      locationReady = true;
    }
  }

  // Draw dashboard background and fixed labels
  fillRect(0, 0, 320, 172, BLACK);

  String cityLabel = detectedCity;
  cityLabel.toUpperCase();

  char cityText[15];
  cityLabel.toCharArray(cityText, sizeof(cityText));
  drawText(8, 5, cityText, YELLOW, 2);

  fillRect(8, 29, 304, 1, WHITE);
  fillRect(8, 100, 304, 1, WHITE);

  drawText(12, 115, "HUMIDITY", GREEN, 1);
  drawText(120, 115, "WIND", GREEN, 1);
  drawText(235, 115, "UV MAX", GREEN, 1);

  // Restore last weather from flash
  if (cachedWeatherJson.length() > 0) {
    Serial.println("Previous weather data found.");
    fetchWeather(cachedWeatherJson);
  } else {
    Serial.println("No saved weather data found.");
  }

  // Connect to Wi-Fi and synchronise clock
  connectWiFiAndTime();
  lastWiFiAttempt = millis();

  // Detect location if no saved location exists
  if (WiFi.status() == WL_CONNECTED && !locationReady) {
    detectLocation();
  }

  lastLocationAttempt = millis();

  // Fetch fresh weather if network and location are available
  if (WiFi.status() == WL_CONNECTED && locationReady) {
    fetchWeather();
    lastWeatherUpdate = millis();
  }

  // Draw current Wi-Fi status immediately
  updateWiFiStatus();
}

// =====================================
// MAIN LOOP
// =====================================
void loop() {
  updateClock();
  updateWiFiStatus();

  // Automatic Wi-Fi reconnection
  if (WiFi.status() != WL_CONNECTED) {
    if (millis() - lastWiFiAttempt >= WIFI_RETRY_INTERVAL) {
      Serial.println("WiFi disconnected. Reconnecting...");
      WiFi.reconnect();
      lastWiFiAttempt = millis();
    }

    // Preserve the last displayed weather.
    return;
  }

  // Location recovery
  if (!locationReady) {
    if (millis() - lastLocationAttempt >= LOCATION_RETRY_INTERVAL) {
      Serial.println("Location unavailable. Trying again...");
      detectLocation();
      lastLocationAttempt = millis();
    }

    return;
  }

  // Automatic weather updates
  if (lastWeatherUpdate == 0 ||
      millis() - lastWeatherUpdate >= WEATHER_INTERVAL) {
    fetchWeather();
    lastWeatherUpdate = millis();
  }
}
