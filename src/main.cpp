#include <Arduino.h>
#include "esp_camera.h"
#include <WiFi.h>
#include <WebServer.h>

// Select your camera model
#define CAMERA_MODEL_AI_THINKER
#include "camera_pins.h"

// Optional: set your WiFi credentials here. If left empty, the device starts an AP.
static const char* WIFI_SSID = "";   // e.g. "MyWiFi"
static const char* WIFI_PASS = "";   // e.g. "password123"

static const int FLASH_LED_PIN = 4; // AI Thinker flash LED

WebServer httpServer(80);

static void handleRoot();
static void handleJpg();
static void handleFlash();

static void startHttpServer() {
  httpServer.on("/", HTTP_GET, handleRoot);
  httpServer.on("/jpg", HTTP_GET, handleJpg);
  httpServer.on("/flash", HTTP_GET, handleFlash);
  httpServer.begin();
}

static void configureCamera() {
  camera_config_t config;
  config.ledc_channel = LEDC_CHANNEL_0;
  config.ledc_timer = LEDC_TIMER_0;
  config.pin_d0 = Y2_GPIO_NUM;
  config.pin_d1 = Y3_GPIO_NUM;
  config.pin_d2 = Y4_GPIO_NUM;
  config.pin_d3 = Y5_GPIO_NUM;
  config.pin_d4 = Y6_GPIO_NUM;
  config.pin_d5 = Y7_GPIO_NUM;
  config.pin_d6 = Y8_GPIO_NUM;
  config.pin_d7 = Y9_GPIO_NUM;
  config.pin_xclk = XCLK_GPIO_NUM;
  config.pin_pclk = PCLK_GPIO_NUM;
  config.pin_vsync = VSYNC_GPIO_NUM;
  config.pin_href = HREF_GPIO_NUM;
  config.pin_sscb_sda = SIOD_GPIO_NUM;
  config.pin_sscb_scl = SIOC_GPIO_NUM;
  config.pin_pwdn = PWDN_GPIO_NUM;
  config.pin_reset = RESET_GPIO_NUM;
  config.xclk_freq_hz = 20000000;
  config.pixel_format = PIXFORMAT_JPEG;

  if (psramFound()) {
    config.frame_size = FRAMESIZE_SVGA; // 800x600
    config.jpeg_quality = 10;           // Lower is higher quality
    config.fb_count = 2;
  } else {
    config.frame_size = FRAMESIZE_VGA;  // 640x480
    config.jpeg_quality = 12;
    config.fb_count = 1;
  }

  esp_err_t err = esp_camera_init(&config);
  if (err != ESP_OK) {
    Serial.printf("Camera init failed with error 0x%x\n", err);
    for (;;) {
      delay(1000);
    }
  }
}

static void connectOrStartAP() {
  // Try station if credentials are provided
  bool haveCreds = (WIFI_SSID && strlen(WIFI_SSID) > 0);
  if (haveCreds) {
    Serial.printf("Connecting to WiFi SSID: %s\n", WIFI_SSID);
    WiFi.mode(WIFI_STA);
    WiFi.begin(WIFI_SSID, WIFI_PASS);

    uint32_t startMs = millis();
    const uint32_t timeoutMs = 20000; // 20s
    while (WiFi.status() != WL_CONNECTED && (millis() - startMs) < timeoutMs) {
      delay(250);
      Serial.print(".");
    }
    Serial.println();

    if (WiFi.status() == WL_CONNECTED) {
      Serial.print("WiFi connected, IP: ");
      Serial.println(WiFi.localIP());
      return;
    }
    Serial.println("WiFi connect timeout. Falling back to AP mode.");
  }

  // Start AP mode
  WiFi.mode(WIFI_AP);
  char apSsid[32];
  uint64_t mac = ESP.getEfuseMac();
  uint32_t macLow = (uint32_t)(mac & 0xFFFFFFFFULL);
  snprintf(apSsid, sizeof(apSsid), "ESP32CAM-%06X", macLow & 0xFFFFFF);
  const char* apPass = "12345678"; // Minimum 8 chars
  bool apOk = WiFi.softAP(apSsid, apPass);
  if (apOk) {
    Serial.printf("AP started: %s  pass: %s\n", apSsid, apPass);
    Serial.print("AP IP: ");
    Serial.println(WiFi.softAPIP());
  } else {
    Serial.println("Failed to start AP.");
  }
}

static void handleRoot() {
  String html;
  html.reserve(1024);
  html += F("<!doctype html><html><head><meta name='viewport' content='width=device-width,initial-scale=1'>");
  html += F("<style>body{font-family:Arial,sans-serif;margin:16px}img{max-width:100%;height:auto}button{margin:4px;padding:8px 12px}</style>");
  html += F("</head><body>");
  html += F("<h2>ESP32-CAM</h2>");
  html += F("<p>Snapshot endpoint: <a href='/jpg'>/jpg</a></p>");
  html += F("<p><button onclick=\"fetch('/flash?on=1')\">Flash ON</button><button onclick=\"fetch('/flash?on=0')\">Flash OFF</button></p>");
  html += F("<img id='i' src='/jpg'><script>setInterval(()=>{const i=document.getElementById('i');i.src='/jpg?_='+(Date.now());},800);</script>");
  html += F("</body></html>");
  httpServer.send(200, "text/html", html);
}

static void handleJpg() {
  camera_fb_t* fb = esp_camera_fb_get();
  if (!fb) {
    httpServer.send(503, "text/plain", "Camera capture failed");
    return;
  }

  // Manually write response to avoid buffering issues
  WiFiClient client = httpServer.client();
  client.print(F("HTTP/1.1 200 OK\r\n"));
  client.print(F("Content-Type: image/jpeg\r\n"));
  client.print(F("Content-Disposition: inline; filename=capture.jpg\r\n"));
  client.print(F("Content-Length: "));
  client.print(fb->len);
  client.print(F("\r\nConnection: close\r\n\r\n"));
  client.write(fb->buf, fb->len);
  client.flush();

  esp_camera_fb_return(fb);
}

static void handleFlash() {
  bool turnOn = false;
  if (httpServer.hasArg("on")) {
    String v = httpServer.arg("on");
    turnOn = (v == "1" || v.equalsIgnoreCase("true"));
  }
  digitalWrite(FLASH_LED_PIN, turnOn ? HIGH : LOW);
  httpServer.send(200, "application/json", String("{\"flash\":") + (turnOn?"true":"false") + "}");
}

void setup() {
  Serial.begin(115200);
  delay(200);
  Serial.println();
  Serial.println("Booting ESP32-CAM...");

  pinMode(FLASH_LED_PIN, OUTPUT);
  digitalWrite(FLASH_LED_PIN, LOW);

  configureCamera();
  connectOrStartAP();
  startHttpServer();

  Serial.println("HTTP server started. Open http://<ip>/ in your browser.");
}

void loop() {
  httpServer.handleClient();
}
