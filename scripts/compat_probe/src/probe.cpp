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
    Serial.begin(snapdoor::cfg::SERIAL_BAUD_RATE);
    if (g_never) {  // never runs: only forces symbols to link
        cam_cfg.pixel_format = PIXFORMAT_JPEG; cam_cfg.frame_size = FRAMESIZE_VGA; cam_cfg.fb_count = 1; esp_camera_init(&cam_cfg);
        camera_fb_t* fb = esp_camera_fb_get(); esp_camera_fb_return(fb);
        SD_MMC.begin(snapdoor::cfg::SD_MOUNT_POINT, snapdoor::cfg::SD_MODE == snapdoor::cfg::SdMode::OneBit);
        WiFiClientSecure c; c.setCACert(""); HTTPClient h; h.begin(c, "https://example.invalid"); h.setConnectTimeout(snapdoor::cfg::HTTP_CONNECT_TIMEOUT_MS); h.setTimeout(snapdoor::cfg::HTTP_RESPONSE_TIMEOUT_MS);
        Preferences p; p.begin("probe", true);
        JsonDocument d; d["armed"] = true;
        configTime(0, 0, "pool.ntp.org");
        QueueHandle_t q = xQueueCreate(4, sizeof(int)); SemaphoreHandle_t m = xSemaphoreCreateMutex(); (void)q; (void)m;
        Serial.println(psramFound()); Serial.println(ESP.getFreePsram());
        snapdoor::DoorState s = snapdoor::DoorState::Unknown; (void)s;
    }
}
void loop() { yield(); }

