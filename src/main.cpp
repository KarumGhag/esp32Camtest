#include <Arduino.h>
#include <WiFi.h>
#include "IPAddress.h"
#include "WiFiServer.h"
#include "WiFiType.h"
#include "http_parser.h"
#include "secret.h"
#include "esp_camera.h"
#include <WebServer.h>

const int flashPin = 4;

void flash();


// maps all the gpio pins
#define PWDN_GPIO_NUM     32
#define RESET_GPIO_NUM    -1
#define XCLK_GPIO_NUM      0
#define SIOD_GPIO_NUM     26
#define SIOC_GPIO_NUM     27

#define Y9_GPIO_NUM       35
#define Y8_GPIO_NUM       34
#define Y7_GPIO_NUM       39
#define Y6_GPIO_NUM       36
#define Y5_GPIO_NUM       21
#define Y4_GPIO_NUM       19
#define Y3_GPIO_NUM       18
#define Y2_GPIO_NUM        5
#define VSYNC_GPIO_NUM    25
#define HREF_GPIO_NUM     23
#define PCLK_GPIO_NUM     22

// maps pins to camera config
bool initialiseCamera()
{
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

    config.pin_sccb_sda = SIOD_GPIO_NUM;
    config.pin_sccb_scl = SIOC_GPIO_NUM;

    config.pin_pwdn = PWDN_GPIO_NUM;
    config.pin_reset = RESET_GPIO_NUM;

    config.xclk_freq_hz = 20000000;
    config.pixel_format = PIXFORMAT_JPEG;

    config.frame_size = FRAMESIZE_VGA;
    config.jpeg_quality = 12;
    config.fb_count = 1;

    esp_err_t result = esp_camera_init(&config);

    if (result != ESP_OK)
    {
        Serial.printf("Camera failed: 0x%x\n", result);
        return false;
    }

    flash();
    Serial.println("Camera on");
    return true;
}



void flash()
{
    digitalWrite(flashPin, HIGH);
    delay(500);
    digitalWrite(4, LOW);
}

// address the esp32 uses
IPAddress localAddress;

// inits webserver and defines port
WebServer server(80);

void setup()
{
	Serial.begin(115200);
    pinMode(flashPin, OUTPUT);


    WiFi.begin(WIFI_NAME, WIFI_PASSWORD);
    while(WiFi.status() != WL_CONNECTED)
    {
    	delay(500);
     	Serial.println("connecting");
    }

    Serial.println("connected to wifi");


    // when the webserver is opened return this
    server.on("/", HTTP_GET, []()
    {
    	server.send(200, "text/html", R"rawliteral(
             <!DOCTYPE html>
             <html>
             <head>
                 <title>ESP32 Camera</title>
             </head>

             <body>
                 <h1>ESP32 Camera</h1>

                 <button onclick="takePicture()">Take Picture</button>

                 <script>
                     async function takePicture()
                     {
                         const response = await fetch("/flash");
                         const message = await response.text();
                     }
                 </script>
             </body>
             </html>
         )rawliteral");
    });

    // when a request is sent to flash do this
    server.on("/flash", HTTP_GET, []
    {
    	server.send(200, "text/plain", "flashing");
     	flash();

    });

    localAddress = WiFi.localIP();
    Serial.printf("Local address: %s\n", localAddress.toString().c_str());

    server.begin();

    initialiseCamera();
}

void loop()
{
	server.handleClient();
}
