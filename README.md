# 🌤️ ESP32-C6 Weather Display

A compact, real-time weather dashboard built using the **Waveshare ESP32-C6 with a 1.47-inch LCD display**.

The project automatically detects the device's approximate geographical location using its public IP address and retrieves local weather information from the Open-Meteo API. Weather conditions, temperature, humidity, wind speed, and other details are displayed on the LCD in a clean, custom-designed dashboard.

The device also features automatic Wi-Fi reconnection, periodic weather updates, local weather data caching, and a real-time clock.

---

<p align="center">
<img src="images/Example.jpg" alt="Example Demo Image" width="400">
</p>

---

## 📸 Project Overview

This project transforms the Waveshare ESP32-C6 development board into a standalone desktop weather station.

Once connected to Wi-Fi, the device automatically:
- Detects its approximate location.
- Retrieves current weather information for that location.
- Displays weather conditions and environmental information.
- Synchronizes the clock using an NTP server.
- Periodically refreshes weather information.
- Stores the latest weather data locally so it can be displayed after restarting or when an internet connection is unavailable.

No manually configured latitude or longitude is required.

---

## ✨ Features

### 🌡️ Weather Information

The dashboard displays the following information:

| Information | Description |
|---|---|
| Current Temperature | Current outdoor temperature in °C |
| Feels Like | Apparent temperature |
| Weather Condition | Clear sky, cloudy, rain, drizzle, fog, thunderstorm, etc. |
| Daily High | Forecast maximum temperature for the day |
| Daily Low | Forecast minimum temperature for the day |
| Humidity | Current relative humidity (%) |
| Wind Speed | Current wind speed (km/h) |
| UV Index | Maximum UV index for the day |
| Weather Icon | Graphical representation of current weather conditions |

### 🌍 Automatic Location Detection

The device automatically determines its approximate geographical location using the [IPWho.is](https://ipwho.is/) IP geolocation service.

It retrieves:
- City name
- Latitude
- Longitude

These coordinates are subsequently used to request location-specific weather information from Open-Meteo.

Location information is saved locally, so the device does not need to perform a new location lookup every time it restarts.

### 🕒 Real-Time Clock

- Synchronizes time using an NTP server.
- Displays the current time in 12-hour format (AM/PM).
- Displays the current date.
- Updates automatically.

**Note:** The current firmware is configured for (UTC+6). Users in other time zones will need to modify the time configuration in the sketch.

### 📡 Wi-Fi Management

- Connects to a configured Wi-Fi network.
- Displays Wi-Fi connection status.
- Displays Wi-Fi signal strength (RSSI).
- Automatically attempts to reconnect when the connection is lost.
- Periodically retries location detection if the initial lookup fails.

### 💾 Local Data Storage

The ESP32's built-in non-volatile storage is used to save:
- Previously detected city.
- Latitude and longitude.
- Latest weather response.
- Last successful weather update time.

This allows the device to restore previously retrieved weather information after restarting.

If the internet connection is temporarily unavailable, the last saved weather information can still be displayed.

### 🔄 Automatic Weather Updates

Weather information is refreshed automatically every **10 minutes (600 seconds)**.

---

## 🛠️ Hardware Requirements

| Component | Description |
|---|---|
| Development Board | Waveshare ESP32-C6 |
| Display | Integrated 1.47-inch LCD |
| Display Resolution | 320 × 172 pixels |
| Connectivity | 2.4 GHz Wi-Fi network |
| Programming Interface | USB |

No additional sensors or external modules are required.

---

## 💻 Software Requirements

### 1. Arduino IDE

Download and install the Arduino IDE:

https://www.arduino.cc/en/software

### 2. ESP32 Board Package

Install the ESP32 board package provided by Espressif Systems.

In Arduino IDE:

1. Open **File → Preferences**.
2. Locate **Additional Boards Manager URLs**.
3. Add the following URL if it is not already present:

   `https://espressif.github.io/arduino-esp32/package_esp32_index.json`

4. Open **Tools → Board → Boards Manager**.
5. Search for `esp32`.
6. Install the package published by Espressif Systems.

Select the appropriate ESP32-C6 board definition for your Waveshare hardware. If your exact board is not listed, consult the Waveshare documentation for the recommended Arduino board configuration.

### 3. Required Arduino Library

Install the following library using Arduino IDE's Library Manager:

| Library | Purpose |
|---|---|
| ArduinoJson | Parsing location and weather API responses |

To install:

1. Open Arduino IDE.
2. Navigate to **Sketch → Include Library → Manage Libraries**.
3. Search for `ArduinoJson`.
4. Install the library.

The other libraries used by the sketch, including WiFi, SPI, HTTPClient, WiFiClientSecure, Preferences, and time, are provided by the ESP32 Arduino core.

---

## ⚙️ Arduino IDE Configuration

Before compiling and uploading the firmware, make sure Arduino IDE is configured correctly for the Waveshare ESP32-C6 board.

The following settings are recommended for this project.

### 1. Select the ESP32-C6 Board

Connect your Waveshare ESP32-C6 to your computer using a USB cable.

In Arduino IDE:

1. Navigate to **Tools → Board → esp32**.
2. Select the appropriate ESP32-C6 board definition.

If the specific Waveshare board definition is unavailable, **ESP32C6 Dev Module** can be used as a starting point, provided it is compatible with your board's hardware and USB configuration.

### 2. Configure Arduino IDE Tools Settings

Open the **Tools** menu and check the following settings.

| Setting | Recommended Configuration |
|---|---|
| Board | ESP32C6 Dev Module (or the appropriate Waveshare board profile) |
| Port | COM port corresponding to your ESP32-C6 |
| Upload Speed | 460800 |
| CPU Frequency | Default board setting |
| Flash Frequency | Default board setting |
| Flash Mode | Default board setting |
| Flash Size | Match your board's actual flash capacity |
| Partition Scheme | Default |
| Core Debug Level | None |
| USB CDC On Boot | Enable if required by your board's USB serial configuration |

**Note:** Available options may vary depending on the installed ESP32 Arduino core version and selected board definition. If your Waveshare board documentation specifies different settings, follow those recommendations.

If firmware uploading fails at the selected upload speed, try reducing it to **115200**.

### 3. Serial Monitor Baud Rate

The firmware initializes serial communication using:

```cpp
Serial.begin(115200);
```

Therefore, the Arduino IDE Serial Monitor must also be configured to **115200 baud**.

To configure it:

1. Open **Tools → Serial Monitor** (or click the Serial Monitor icon).
2. Locate the baud rate selector at the bottom of the Serial Monitor.
3. Select **115200 baud**.

The Serial Monitor provides useful debugging information, including:

- Wi-Fi connection status.
- Location detection results.
- Weather API responses and update status.
- Weather data caching information.
- Connection and retry messages.

Using an incorrect baud rate may result in unreadable or garbled serial output.


### 4. Uploading the Firmware

Once the settings are configured:

1. Make sure your Wi-Fi credentials have been entered in the sketch.
2. Select the correct ESP32-C6 board.
3. Select the correct COM port.
4. Click **Verify** to compile the firmware.
5. Click **Upload** to flash the firmware onto the device.
6. Open the Serial Monitor at **115200 baud** to monitor the startup process.

If the board does not enter download mode automatically, follow the Waveshare documentation for the appropriate BOOT and RESET button sequence.

Once the firmware has uploaded successfully, the weather dashboard should initialize and begin connecting to Wi-Fi.

---

## 🚀 Installation & Setup

### Step 1: Download the Project

Download the project from this GitHub repository.

You can either:

- Click the green **Code** button and select **Download ZIP**.
- Download the `Weather_ESP32.ino` file directly.

Extract the ZIP file if necessary.

### Step 2: Configure Wi-Fi Credentials

Before uploading the firmware, you must enter your own Wi-Fi credentials.

1. Open `Weather_ESP32.ino` in Arduino IDE.
2. Locate the **WIFI CREDENTIALS** section near the beginning of the sketch.
3. Enter your Wi-Fi network name and password.

Find the following lines:

```cpp
const char* WIFI_SSID = "YOUR_WIFI_NAME";
const char* WIFI_PASSWORD = "YOUR_WIFI_PASSWORD";
```

Replace them with your own credentials:


### Step 3: Configure the Board

Connect your Waveshare ESP32-C6 to your computer using a USB cable.

In Arduino IDE:

1. Select the appropriate ESP32-C6 board.
2. Select the correct COM port.
3. Configure the upload settings according to your board and Waveshare documentation.

### Step 4: Upload the Firmware

1. Open `Weather_ESP32.ino`.
2. Verify that the Wi-Fi credentials are configured.
3. Click **Verify** to compile the sketch.
4. Click **Upload** to flash the firmware onto the ESP32-C6.

Once the upload is complete, open the Serial Monitor at **115200 baud** to view connection status and debugging information.

### Step 5: Initial Startup

After restarting, the device will:

1. Initialize the LCD display.
2. Restore previously saved weather and location information, if available.
3. Connect to the configured Wi-Fi network.
4. Synchronize the system clock.
5. Detect the approximate location if no saved location is available.
6. Retrieve current weather information.
7. Display the weather dashboard.

The initial location and weather lookup requires an active internet connection.

---

## 🌐 APIs & External Services

This project uses the following external services:

### 1. IPWho.is – IP Geolocation

Website: https://ipwho.is/

Used to determine the approximate geographical location of the device based on its public IP address.

The service provides the city name and geographical coordinates required for weather retrieval.

### 2. Open-Meteo – Weather Data

Website: https://open-meteo.com/

API: https://api.open-meteo.com/v1/forecast

Used to retrieve current weather conditions and daily forecast information.

The project requests the following weather parameters:

**Current weather:**
- Temperature (2 metres)
- Relative humidity (2 metres)
- Apparent temperature
- Weather condition code
- Wind speed (10 metres)

**Daily forecast:**
- Maximum temperature
- Minimum temperature
- Maximum UV index
- Sunrise time
- Sunset time

The API automatically determines the appropriate local time zone using the detected geographical coordinates.

### 3. NTP – Time Synchronization

The project uses an NTP server to synchronize the ESP32's internal clock.

Current configuration:

`pool.ntp.org`

---

## ⚙️ Technical Details

### Display Configuration

The LCD is controlled directly through SPI communication without relying on an external graphics library.

The sketch implements custom low-level display functions for:
- LCD initialization.
- SPI communication.
- Drawing pixels and rectangles.
- Rendering text using a custom 5×7 bitmap font.
- Drawing weather icons.
- Updating individual dashboard sections.

**Display specifications:**

| Parameter | Configuration |
|---|---|
| Resolution | 320 × 172 |
| Orientation | Landscape |
| Colour Format | RGB565 |
| SPI Clock | 40 MHz |
| SPI MOSI | GPIO 6 |
| SPI SCLK | GPIO 7 |
| LCD CS | GPIO 14 |
| LCD DC | GPIO 15 |
| LCD Reset | GPIO 21 |
| LCD Backlight | GPIO 22 |

### Weather Update Interval

The weather update interval is configured using:

```cpp
const unsigned long WEATHER_INTERVAL = 600000UL;
```

The value is expressed in milliseconds.

To change the refresh interval, modify this value accordingly.

### Wi-Fi Retry Configuration

The firmware uses automatic retry mechanisms:

| Operation | Retry Interval |
|---|---|
| Wi-Fi reconnection | 15 seconds |
| Location detection | 5 minutes |
| Weather refresh | 10 minutes |

### Persistent Storage

The ESP32 Preferences library is used to store weather information and location data in non-volatile memory.

This avoids unnecessary location lookups after restarting and allows the dashboard to restore its previous weather information.

---

## 🔒 Security & Privacy Notice

Please read the following information before using this project.

### Wi-Fi Credentials

Wi-Fi credentials are configured directly in the Arduino sketch.

Users must enter their own network credentials before uploading the firmware.

Never share or publish a modified sketch containing your personal Wi-Fi password.

### HTTPS Certificate Verification

This project uses HTTPS connections to communicate with external services.

For compatibility and simplicity, SSL/TLS certificate verification is currently disabled using:

```cpp
client.setInsecure();
```

Consequently, the ESP32 does not verify the identity of the remote servers when establishing HTTPS connections.

This introduces a potential man-in-the-middle security risk.

The implementation is intended for personal, hobbyist, and educational use. Users should understand this limitation before deploying the device in environments where secure communications are required.

### Location Privacy

The project uses IPWho.is to determine the approximate geographical location of the internet connection.

This involves sending the device's public IP address to the geolocation provider.

The resulting latitude and longitude are then sent to Open-Meteo to retrieve location-specific weather information.

No personal account or API key is required for the current implementation.

---

## 🐛 Troubleshooting

### Display remains blank

- Check that the ESP32-C6 is powered correctly.
- Verify that the selected board configuration matches your hardware.
- Check the display pin configuration.
- Ensure that the USB cable supports data transfer.

### Wi-Fi connection fails

- Verify the Wi-Fi SSID and password.
- Ensure that the network is available.
- Make sure your router provides a compatible 2.4 GHz Wi-Fi network.
- Check the Serial Monitor for connection errors.

### Location cannot be detected

- Check your internet connection.
- Verify that IPWho.is is accessible.
- Check the Serial Monitor for location lookup errors.

### Weather information is unavailable

- Verify that the ESP32 has an active internet connection.
- Check whether the Open-Meteo API is accessible.
- Review the Serial Monitor for HTTP or JSON parsing errors.

### Incorrect clock or date

The current firmware is configured for (UTC+6).

If you are using the project in another time zone, modify the `configTime()` configuration in the sketch.

---


## 🙏 Acknowledgements

This project uses and builds upon the following platforms and services:

- [Waveshare](https://www.waveshare.com/) – ESP32-C6 development board and LCD hardware.
- [Espressif Systems](https://www.espressif.com/) – ESP32 Arduino core.
- [Arduino](https://www.arduino.cc/) – Development environment.
- [ArduinoJson](https://arduinojson.org/) – JSON parsing library.
- [Open-Meteo](https://open-meteo.com/) – Weather data API.
- [IPWho.is](https://ipwho.is/) – IP-based geolocation.
- [NTP Pool Project](https://www.ntppool.org/) – Network time synchronization.

---


## ⭐ Support

If you find this project useful, consider giving the repository a ⭐ on GitHub.

Feel free to fork the repository, experiment with the code, and improve the project.

Contributions, suggestions, and feedback are always welcome!

