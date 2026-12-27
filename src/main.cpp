#include <Arduino.h>
#include <WiFi.h>
#include "AsyncWebSocket.h"
#include "IPAddress.h"
#include "esp32-hal-gpio.h"
#include "esp32-hal.h"
#include "pgmspace.h"
#include "secret.h"
#include "esp_camera.h"
#include "sensor.h"
#include <ESPAsyncWebServer.h>
#include <LittleFS.h>
#include <FS.h>

const int flashPin = 4;

void Flash();
void CaptureCamera();
void FlashHTML();
void onWsEvent(AsyncWebSocket *srv, AsyncWebSocketClient *client,
             AwsEventType type, void *arg, uint8_t *data, size_t len);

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
    camera_config_t config = {};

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

    config.frame_size = FRAMESIZE_HD;
    config.jpeg_quality = 12;

    config.fb_count = 3;
    config.grab_mode = CAMERA_GRAB_LATEST;

    esp_err_t result = esp_camera_init(&config);

    if (result != ESP_OK)
    {
        Serial.printf("Camera failed: 0x%x\n", result);
        return false;
    }

    Flash();
    Serial.println("Camera on");
    return true;
}



void Flash()
{
    digitalWrite(flashPin, HIGH);
    delay(500);
    digitalWrite(flashPin, LOW);
}

void FlashHTML()
{
	if (!LittleFS.begin(false))
	{
		Serial.println("Little fs failed");
		return;
	}
}

// address the esp32 uses
IPAddress localAddress;

// inits webserver and defines port
AsyncWebServer server(80);
AsyncWebSocket ws("/ws");
AsyncEventSource events("/events");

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
    WiFi.setSleep(false);

    FlashHTML();

    localAddress = WiFi.localIP();
    Serial.printf("Local address: http://%s\n", localAddress.toString().c_str());

    server.on("/", HTTP_GET, [](AsyncWebServerRequest *request) {
      request->send(LittleFS, "/index.html", "text/html");
    });

    server.on("/flash", HTTP_GET, [](AsyncWebServerRequest *request)
    {
    	Flash();
    });

    server.serveStatic("/", LittleFS, "/");

    ws.onEvent(onWsEvent);
    server.addHandler(&ws);

    server.begin();

    initialiseCamera();
}

void loop()
{

}

bool isSendingBinary = false;

void CaptureCamera()
{
	if (isSendingBinary) return;
	isSendingBinary = true;

	delay(500);
	camera_fb_t *frame = esp_camera_fb_get();
	digitalWrite(4, LOW);


	if (!frame)
	{
		ESP_LOGE("camera", "frame failed");
		isSendingBinary = false;
		return;
	}

	ws.binaryAll(frame->buf, frame->len);

	esp_camera_fb_return(frame);

	isSendingBinary = false;
}

void onWsEvent(AsyncWebSocket *srv, AsyncWebSocketClient *client,
             AwsEventType type, void *arg, uint8_t *data, size_t len)
{
	Serial.println("event happened");
	if (type == WS_EVT_DATA)
	{
		if (len == 5 && memcmp(data, "flash", 5) == 0)
		{
			Serial.println("recieved flash");
			Flash();
		}

		if (len == 7 && memcmp(data, "capture", 7) == 0)
		{
			digitalWrite(4, HIGH);
			Serial.println("recieved capture");
			CaptureCamera();
		}
	}

}
