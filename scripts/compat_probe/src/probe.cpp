// Compile+link compatibility probe (PRE-00). Not project firmware: the guarded branch never runs.
// Build: pio run -d scripts/compat_probe   (log: artifacts/build_logs/compat_probe.log)
#include <Arduino.h>
#include "esp_camera.h"
#include <FS.h>
#include <SD_MMC.h>
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include <Preferences.h>
#include <ArduinoJson.h>
#include <time.h>
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "freertos/semphr.h"
#include "config.h"
#include "models.h"
static camera_config_t cam_cfg;
volatile bool g_never = false;  // volatile: optimizer cannot drop the branch, so symbols are really linked
void setup() {
    Serial.begin(SERIAL_BAUD);
    if (g_never) {  // never runs: only forces symbols to link
        cam_cfg.pixel_format = PIXFORMAT_JPEG; esp_camera_init(&cam_cfg);
        camera_fb_t* fb = esp_camera_fb_get(); esp_camera_fb_return(fb);
        SD_MMC.begin("/sdcard", SD_MMC_ONE_BIT_MODE);
        WiFiClientSecure c; c.setCACert(""); HTTPClient h; h.begin(c, "https://example.invalid");
        Preferences p; p.begin("probe", true);
        JsonDocument d; d["armed"] = true;
        configTime(0, 0, "pool.ntp.org");
        QueueHandle_t q = xQueueCreate(4, sizeof(int)); SemaphoreHandle_t m = xSemaphoreCreateMutex(); (void)q; (void)m;
        Serial.println(psramFound()); Serial.println(ESP.getFreePsram());
        DoorState s = DoorState::Unknown; (void)s;
    }
}
void loop() { yield(); }

