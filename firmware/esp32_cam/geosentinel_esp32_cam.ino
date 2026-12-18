#include "esp_camera.h"
#include <WiFi.h>
#include <ESPmDNS.h>
#include "esp_http_server.h"
#include "mbedtls/base64.h"
#include <cstring>
#include <cstdlib>

// ==========================================
// 1. WiFi Credentials
// Keep real credentials out of public GitHub repositories.
// ==========================================
const char* WIFI_SSID = "YOUR_WIFI_SSID";
const char* WIFI_PASS = "YOUR_WIFI_PASSWORD";

// ==========================================
// 2. Camera Stream Authentication
// Change both values before using the camera.
// Use a long, unique password.
// ==========================================
const char* STREAM_USERNAME = "YOUR_CAMERA_USERNAME";
const char* STREAM_PASSWORD = "CHANGE_THIS_TO_A_LONG_RANDOM_PASSWORD";

// ==========================================
// 3. ESP32-S3-CAM (OV2640) Pin Definitions
// ==========================================
#define PWDN_GPIO_NUM     -1
#define RESET_GPIO_NUM    -1
#define XCLK_GPIO_NUM     15
#define SIOD_GPIO_NUM      4
#define SIOC_GPIO_NUM      5

#define Y9_GPIO_NUM       16
#define Y8_GPIO_NUM       17
#define Y7_GPIO_NUM       18
#define Y6_GPIO_NUM       12
#define Y5_GPIO_NUM       10
#define Y4_GPIO_NUM        8
#define Y3_GPIO_NUM        9
#define Y2_GPIO_NUM       11

#define VSYNC_GPIO_NUM     6
#define HREF_GPIO_NUM      7
#define PCLK_GPIO_NUM     13

httpd_handle_t stream_httpd = NULL;

// ==========================================
// 4. HTTP Basic Authentication
// ==========================================
static bool isAuthenticated(httpd_req_t *req) {
  size_t header_len = httpd_req_get_hdr_value_len(req, "Authorization");

  if (header_len == 0 || header_len > 512) {
    return false;
  }

  char *auth_header = (char *)malloc(header_len + 1);
  if (auth_header == NULL) {
    return false;
  }

  if (httpd_req_get_hdr_value_str(req, "Authorization",
                                 auth_header, header_len + 1) != ESP_OK) {
    free(auth_header);
    return false;
  }

  const char prefix[] = "Basic ";
  if (strncmp(auth_header, prefix, sizeof(prefix) - 1) != 0) {
    free(auth_header);
    return false;
  }

  const char *encoded = auth_header + sizeof(prefix) - 1;
  size_t encoded_len = strlen(encoded);

  unsigned char decoded[256];
  size_t decoded_len = 0;

  int result = mbedtls_base64_decode(
    decoded, sizeof(decoded) - 1, &decoded_len,
    (const unsigned char *)encoded, encoded_len
  );

  free(auth_header);

  if (result != 0 || decoded_len >= sizeof(decoded)) {
    return false;
  }

  decoded[decoded_len] = '\0';

  char expected[256];
  int expected_len = snprintf(
    expected, sizeof(expected), "%s:%s",
    STREAM_USERNAME, STREAM_PASSWORD
  );

  if (expected_len <= 0 || expected_len >= (int)sizeof(expected)) {
    return false;
  }

  // Compare the complete decoded username:password value.
  bool valid = (decoded_len == (size_t)expected_len) &&
               (memcmp(decoded, expected, decoded_len) == 0);

  // Clear temporary credential buffers.
  memset(decoded, 0, sizeof(decoded));
  memset(expected, 0, sizeof(expected));

  return valid;
}

static esp_err_t sendUnauthorized(httpd_req_t *req) {
  httpd_resp_set_status(req, "401 Unauthorized");
  httpd_resp_set_hdr(req, "WWW-Authenticate",
                     "Basic realm=\"GeoSentinel Camera\", charset=\"UTF-8\"");
  httpd_resp_set_type(req, "text/plain");
  return httpd_resp_send(req, "Authentication required", HTTPD_RESP_USE_STRLEN);
}

// ==========================================
// 5. MJPEG Stream Handler
// ==========================================
static esp_err_t stream_handler(httpd_req_t *req) {
  if (!isAuthenticated(req)) {
    return sendUnauthorized(req);
  }

  camera_fb_t *fb = NULL;
  esp_err_t res = ESP_OK;
  char part_buf[64];

  httpd_resp_set_type(req, "multipart/x-mixed-replace;boundary=frame");

  // Do not enable wildcard CORS by default.
  // Add a specific trusted Origin only if your web dashboard requires it.

  while (true) {
    fb = esp_camera_fb_get();
    if (!fb) {
      res = ESP_FAIL;
      break;
    }

    size_t hlen = snprintf(
      part_buf,
      sizeof(part_buf),
      "--frame\r\nContent-Type: image/jpeg\r\nContent-Length: %u\r\n\r\n",
      (unsigned int)fb->len
    );

    res = httpd_resp_send_chunk(req, part_buf, hlen);
    if (res == ESP_OK) {
      res = httpd_resp_send_chunk(req, (const char *)fb->buf, fb->len);
    }
    if (res == ESP_OK) {
      res = httpd_resp_send_chunk(req, "\r\n", 2);
    }

    esp_camera_fb_return(fb);
    fb = NULL;

    if (res != ESP_OK) {
      break;
    }
  }

  if (fb != NULL) {
    esp_camera_fb_return(fb);
  }

  return res;
}

// ==========================================
// 6. Start Camera HTTP Server
// ==========================================
void startCameraServer() {
  httpd_config_t config = HTTPD_DEFAULT_CONFIG();
  config.server_port      = 81;
  config.ctrl_port        = 32769;
  config.lru_purge_enable = true;

  httpd_uri_t stream_uri = {
    .uri       = "/stream",
    .method    = HTTP_GET,
    .handler   = stream_handler,
    .user_ctx  = NULL
  };

  if (httpd_start(&stream_httpd, &config) == ESP_OK) {
    esp_err_t result = httpd_register_uri_handler(stream_httpd, &stream_uri);
    if (result == ESP_OK) {
      Serial.println("Protected camera stream endpoint registered.");
    } else {
      Serial.printf("Failed to register stream handler: %d\n", result);
    }
  } else {
    Serial.println("Failed to start camera HTTP server.");
  }
}

// ==========================================
// 7. Setup
// ==========================================
void setup() {
  Serial.begin(115200);
  delay(1000);

  // Prevent accidental use of unchanged default credentials.
  if (strcmp(STREAM_USERNAME, "YOUR_CAMERA_USERNAME") == 0 ||
      strcmp(STREAM_PASSWORD, "CHANGE_THIS_TO_A_LONG_RANDOM_PASSWORD") == 0 ||
      strlen(STREAM_PASSWORD) < 16) {
    Serial.println("ERROR: Set a unique camera username and a password of at least 16 characters.");
    while (true) {
      delay(1000);
    }
  }

  camera_config_t config;
  config.ledc_channel = LEDC_CHANNEL_0;
  config.ledc_timer   = LEDC_TIMER_0;
  config.pin_d0       = Y2_GPIO_NUM;
  config.pin_d1       = Y3_GPIO_NUM;
  config.pin_d2       = Y4_GPIO_NUM;
  config.pin_d3       = Y5_GPIO_NUM;
  config.pin_d4       = Y6_GPIO_NUM;
  config.pin_d5       = Y7_GPIO_NUM;
  config.pin_d6       = Y8_GPIO_NUM;
  config.pin_d7       = Y9_GPIO_NUM;
  config.pin_xclk     = XCLK_GPIO_NUM;
  config.pin_pclk     = PCLK_GPIO_NUM;
  config.pin_vsync    = VSYNC_GPIO_NUM;
  config.pin_href     = HREF_GPIO_NUM;
  config.pin_sccb_sda = SIOD_GPIO_NUM;
  config.pin_sccb_scl = SIOC_GPIO_NUM;
  config.pin_pwdn     = PWDN_GPIO_NUM;
  config.pin_reset    = RESET_GPIO_NUM;
  config.xclk_freq_hz = 20000000;
  config.pixel_format = PIXFORMAT_JPEG;
  config.frame_size   = FRAMESIZE_VGA;
  config.jpeg_quality = 12;

  if (psramFound()) {
    config.fb_count    = 2;
    config.fb_location = CAMERA_FB_IN_PSRAM;
    config.grab_mode   = CAMERA_GRAB_LATEST;
  } else {
    config.fb_count    = 1;
    config.fb_location = CAMERA_FB_IN_DRAM;
    config.grab_mode   = CAMERA_GRAB_WHEN_EMPTY;
  }

  esp_err_t err = esp_camera_init(&config);
  if (err != ESP_OK) {
    Serial.printf("Camera init failed with error 0x%x\n", err);
    return;
  }

  WiFi.mode(WIFI_STA);
  WiFi.setSleep(false);
  WiFi.begin(WIFI_SSID, WIFI_PASS);

  Serial.print("Connecting to WiFi");
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }

  Serial.println();
  Serial.print("Protected stream URL: http://");
  Serial.print(WiFi.localIP());
  Serial.println(":81/stream");

  if (MDNS.begin("geosentinel-cam")) {
    Serial.println("mDNS URL: http://geosentinel-cam.local:81/stream");
  }

  startCameraServer();
}

// ==========================================
// 8. Main Loop
// ==========================================
void loop() {
  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("WiFi disconnected. Reconnecting...");
    WiFi.disconnect();
    WiFi.begin(WIFI_SSID, WIFI_PASS);
  }

  delay(5000);
}
