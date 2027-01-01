// IP ثابت اختيارى: /netip.json = {"ssid":"..","ip":"192.168.1.205","gateway":"192.168.1.1","mask":"255.255.255.0","dns":"192.168.1.1"}
// بيتطبق على الشبكة اللى اسمها ssid بس؛ أى شبكة تانية بتفضل DHCP
#pragma once
#include <string>
#include <esp_netif.h>
#include <esp_wifi.h>
#include "panel_reminders.h"

namespace panel {

// مرة كل ثانية من PanelTask
inline void TickStaticIp() {
    static bool loaded = false, valid = false;
    static std::string ssid;
    static esp_netif_ip_info_t want = {};
    static esp_netif_dns_info_t dns = {};
    if (!loaded) {
        loaded = true;
        cJSON* j = LoadJson("/netip.json");
        ssid = Str(j, "ssid");
        std::string d = Str(j, "dns");
        valid = !ssid.empty() &&
                esp_netif_str_to_ip4(Str(j, "ip").c_str(), &want.ip) == ESP_OK &&
                esp_netif_str_to_ip4(Str(j, "gateway").c_str(), &want.gw) == ESP_OK &&
                esp_netif_str_to_ip4(Str(j, "mask").c_str(), &want.netmask) == ESP_OK &&
                want.ip.addr != want.gw.addr &&
                (want.ip.addr & want.netmask.addr) == (want.gw.addr & want.netmask.addr);
        if (d.empty() || esp_netif_str_to_ip4(d.c_str(), &dns.ip.u_addr.ip4) != ESP_OK)
            dns.ip.u_addr.ip4 = want.gw;
        dns.ip.type = ESP_IPADDR_TYPE_V4;
        cJSON_Delete(j);
    }
    if (!valid) return;
    wifi_ap_record_t ap = {};
    if (esp_wifi_sta_get_ap_info(&ap) != ESP_OK || ssid != (const char*)ap.ssid) return;
    esp_netif_t* n = esp_netif_get_handle_from_ifkey("WIFI_STA_DEF");
    esp_netif_ip_info_t now = {};
    if (!n || esp_netif_get_ip_info(n, &now) != ESP_OK || !now.ip.addr || now.ip.addr == want.ip.addr) return;
    esp_netif_dhcpc_stop(n);
    if (esp_netif_set_ip_info(n, &want) != ESP_OK) { esp_netif_dhcpc_start(n); valid = false; return; }
    esp_netif_set_dns_info(n, ESP_NETIF_DNS_MAIN, &dns);
}

}  // namespace panel
