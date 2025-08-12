# ESP32-CAM Setup with PlatformIO

This guide covers setting up an ESP32-CAM module using PlatformIO for integration with the Wildlife Detection App. The ESP32-CAM will capture images and stream them to the main system for wildlife detection and analysis.

## Hardware Requirements

### ESP32-CAM Module
- **Recommended:** AI-Thinker ESP32-CAM (ESP32-S + OV2640 camera)
- **Alternative:** M5Stack Camera or similar ESP32-CAM variants
- **Camera:** OV2640 (2MP) or OV5640 (5MP) sensor
- **Flash:** 4MB SPIFFS (minimum)
- **PSRAM:** 4MB (recommended for better performance)

### Additional Components
- **USB-to-UART Converter:** FTDI232, CP2102, or CH340G
- **Breadboard & Jumper Wires:** For development and testing
- **3.3V Power Supply:** Stable power source (USB or external)
- **Reset Button:** For programming mode (optional but recommended)

## Hardware Connections

### Programming Mode (GPIO0 to GND)
```
ESP32-CAM Pin    Connection
GPIO0            GND (for programming)
GPIO0            NC/3.3V (for normal operation)
U0R (GPIO3)     USB-UART TX
U0T (GPIO1)     USB-UART RX
GND              USB-UART GND
5V               USB-UART 5V (or external 5V)
```

### Camera Module (Already connected on AI-Thinker)
The camera sensor is pre-wired on the AI-Thinker board. No additional connections needed.

## Software Setup

### 1. Install PlatformIO
- **VS Code Extension:** Install "PlatformIO IDE" extension
- **Standalone:** Download from [platformio.org](https://platformio.org/install)

### 2. Clone/Open Project
```bash
# Clone the repository
git clone <your-repo-url>
cd ESP32SETUP

# Or open existing project in PlatformIO
```

**Local Development Path:**
- **Windows:** `C:\Users\Edwin\Documents\PlatformIO\Projects\ESP32SETUP`
- **Linux/Mac:** `~/Documents/PlatformIO/Projects/ESP32SETUP`

**Note:** The exact path may vary based on your PlatformIO installation and username.

### 3. Install Dependencies
The project automatically installs required libraries:
- `espressif32` platform
- `arduino` framework
- `esp32-camera` library (included with framework)

## Configuration

### PlatformIO Configuration (`platformio.ini`)
```ini
[env:esp32cam]
platform = espressif32
board = esp32cam
framework = arduino
monitor_speed = 115200
upload_speed = 115200
```

### Camera Configuration (`include/camera_pins.h`)
The project includes pin definitions for AI-Thinker ESP32-CAM:
```cpp
#define PWDN_GPIO_NUM     32
#define RESET_GPIO_NUM    -1
#define XCLK_GPIO_NUM      0
#define SIOD_GPIO_NUM     26
#define SIOC_GPIO_NUM     27
// ... additional pin definitions
```

### WiFi Configuration (`src/main.cpp`)
Edit the WiFi credentials in the source file:
```cpp
static const char* WIFI_SSID = "YourWiFiName";
static const char* WIFI_PASS = "YourWiFiPassword";
```

**Note:** Leave empty to start in Access Point mode.

## Building and Uploading

### 1. Build the Project
```bash
# In PlatformIO CLI
pio run

# Or use VS Code PlatformIO extension
# Click "Build" button
```

### 2. Upload to ESP32-CAM
```bash
# In PlatformIO CLI
pio run --target upload

# Or use VS Code PlatformIO extension
# Click "Upload" button
```

### 3. Monitor Serial Output
```bash
# In PlatformIO CLI
pio device monitor

# Or use VS Code PlatformIO extension
# Click "Monitor" button
```

## Operation Modes

### Station Mode (WiFi Client)
- Connects to existing WiFi network
- Gets IP address from DHCP
- Accessible from any device on the network

### Access Point Mode (Fallback)
- Creates WiFi network: `ESP32CAM-XXXXXX`
- Password: `12345678`
- IP address: `192.168.4.1`
- Useful when no WiFi credentials provided

## Web Interface

### Available Endpoints
- **`/`** - Main camera view with live stream
- **`/jpg`** - Single JPEG image capture
- **`/flash?on=1`** - Turn on flash LED
- **`/flash?on=0`** - Turn off flash LED

### Live Stream
- Auto-refreshes every 800ms
- JPEG format for compatibility
- Responsive design for mobile devices

## Integration with Wildlife Detection System

### 1. MotionEye Configuration
Add the ESP32-CAM as a network camera in MotionEye:
- **URL:** `http://<esp32-ip>/jpg`
- **Username:** (none)
- **Password:** (none)
- **Frame Rate:** 1 FPS (adjustable)

### 2. MotionEye Config Example
```ini
# In MotionEye camera configuration
netcam_url http://192.168.1.100/jpg
netcam_userpass
netcam_keepalive off
```

### 3. Wildlife Detection Pipeline
1. ESP32-CAM captures images
2. MotionEye detects motion and saves images
3. Backend processes images through SpeciesNet
4. Results displayed in web dashboard

## Troubleshooting

### Common Issues

#### Upload Failures
- **Error:** "Failed to connect to ESP32"
  - **Solution:** Hold GPIO0 to GND, press reset, release GPIO0
- **Error:** "Wrong chip ID"
  - **Solution:** Check board selection in platformio.ini

#### Camera Issues
- **No Image:** Check camera module connections
- **Blurry Images:** Adjust focus on camera lens
- **High Memory Usage:** Reduce frame size or JPEG quality

#### WiFi Issues
- **Connection Timeout:** Check SSID/password
- **AP Mode Not Starting:** Check WiFi credentials are empty

### Debug Information
Enable debug output by adding to `main.cpp`:
```cpp
#define DEBUG_CAMERA
#define DEBUG_WIFI
```

## Performance Optimization

### Memory Management
- **PSRAM:** Enable for larger frame buffers
- **Frame Size:** SVGA (800x600) with PSRAM, VGA (640x480) without
- **JPEG Quality:** Lower numbers = higher quality (10-12 recommended)

### Network Optimization
- **Keep-Alive:** Disable for MotionEye integration
- **Frame Rate:** Adjust based on network capacity
- **Image Size:** Balance quality vs. bandwidth

## Advanced Features

### Custom Camera Settings
Modify `configureCamera()` function for:
- Different frame sizes
- JPEG quality adjustments
- Camera sensor specific settings

### Additional Endpoints
Add custom HTTP handlers for:
- Configuration updates
- System status
- Remote control features

### OTA Updates
Enable Over-The-Air updates for remote firmware updates:
```cpp
#include <ArduinoOTA.h>
// Add OTA setup in main.cpp
```

## Security Considerations

### WiFi Security
- Use WPA2/WPA3 encryption
- Change default AP password
- Consider WPS for easy setup

### Network Access
- Restrict camera access to local network
- Use firewall rules if needed
- Consider VPN for remote access

## Maintenance

### Regular Tasks
- Clean camera lens
- Check WiFi signal strength
- Monitor memory usage
- Update firmware as needed

### Troubleshooting Logs
- Serial monitor output
- WiFi connection status
- Camera initialization errors
- Memory allocation issues

## Support

### Documentation
- [ESP32-CAM Datasheet](https://docs.ai-thinker.com/esp32-cam)
- [PlatformIO Documentation](https://docs.platformio.org/)
- [ESP32 Arduino Core](https://github.com/espressif/arduino-esp32)

### Community
- [ESP32 Forum](https://esp32.com/)
- [PlatformIO Community](https://community.platformio.org/)
- [GitHub Issues](https://github.com/your-repo/issues)

---

**Note:** This setup is specifically designed for the Wildlife Detection App. For other use cases, modify the code accordingly. 