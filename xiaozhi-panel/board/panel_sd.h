#pragma once
#include <cstdio>
#include <string>
#include <sys/stat.h>
#include <esp_log.h>
#include <esp_vfs_fat.h>
#include <sdmmc_cmd.h>
#include <driver/sdspi_host.h>
#include <driver/spi_master.h>
#include <cJSON.h>
#include "config.h"

namespace panel {

inline bool sd_ok = false;

inline void MountSd() {
    spi_bus_config_t bus = {};
    bus.mosi_io_num = SD_PIN_MOSI;
    bus.miso_io_num = SD_PIN_MISO;
    bus.sclk_io_num = SD_PIN_SCK;
    bus.quadwp_io_num = -1;
    bus.quadhd_io_num = -1;
    bus.max_transfer_sz = 4096;
    if (spi_bus_initialize(SPI2_HOST, &bus, SDSPI_DEFAULT_DMA) != ESP_OK) return;

    sdmmc_host_t host = SDSPI_HOST_DEFAULT();
    host.slot = SPI2_HOST;
    sdspi_device_config_t dev = SDSPI_DEVICE_CONFIG_DEFAULT();
    dev.gpio_cs = SD_PIN_CS;
    dev.host_id = SPI2_HOST;
    esp_vfs_fat_sdmmc_mount_config_t mnt = {};
    mnt.format_if_mount_failed = false;   // مهم: ما تمسحش الكارت أبدا
    mnt.max_files = 8;
    sdmmc_card_t* card = nullptr;
    for (int khz : {20000, 4000, 1000}) {     // الأسلاك الطويلة محتاجة سرعة أقل
        host.max_freq_khz = khz;
        sd_ok = esp_vfs_fat_sdspi_mount("/sdcard", &host, &dev, &mnt, &card) == ESP_OK;
        if (sd_ok) break;
    }
    ESP_LOGI("panel", "SD %s", sd_ok ? "OK" : "FAILED");
}

inline std::string Path(const std::string& p) { return "/sdcard" + p; }

inline std::string ReadText(const std::string& p, size_t max = 24000) {
    std::string out;
    FILE* f = sd_ok ? fopen(Path(p).c_str(), "rb") : nullptr;
    if (!f) return out;
    char buf[256];
    size_t n;
    while (out.size() < max && (n = fread(buf, 1, sizeof(buf), f)) > 0) out.append(buf, n);
    fclose(f);
    return out;
}

// كتابة آمنة: tmp ثم bak ثم الملف الأصلى
inline bool WriteText(const std::string& p, const std::string& data) {
    if (!sd_ok) return false;
    std::string dst = Path(p), stem = dst.substr(0, dst.rfind('.'));
    std::string tmp = stem + ".tmp", bak = stem + ".bak";
    FILE* f = fopen(tmp.c_str(), "wb");
    if (!f) return false;
    bool ok = fwrite(data.data(), 1, data.size(), f) == data.size();
    ok = (fclose(f) == 0) && ok;
    if (!ok) { remove(tmp.c_str()); return false; }
    struct stat st;
    if (stat(dst.c_str(), &st) == 0) { remove(bak.c_str()); rename(dst.c_str(), bak.c_str()); }
    return rename(tmp.c_str(), dst.c_str()) == 0;
}

// يقرا JSON، ولو الملف بايظ يرجع للنسخة الاحتياطية
inline cJSON* LoadJson(const std::string& p) {
    cJSON* j = cJSON_Parse(ReadText(p).c_str());
    if (!j) j = cJSON_Parse(ReadText(p.substr(0, p.rfind('.')) + ".bak").c_str());
    return j;
}

inline bool SaveJson(const std::string& p, cJSON* j) {
    char* s = cJSON_PrintUnformatted(j);
    if (!s) return false;
    bool ok = WriteText(p, s);
    cJSON_free(s);
    return ok;
}

}  // namespace panel
