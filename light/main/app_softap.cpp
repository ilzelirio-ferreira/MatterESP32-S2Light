#include "app_softap.h"
#include "sdkconfig.h"

#if CONFIG_IDF_TARGET_ESP32S2
#include <cstdio>
#include <esp_check.h>
#include <esp_event.h>
#include <esp_netif.h>
#include <esp_random.h>
#include <esp_wifi.h>

#include <app/server/CommissioningWindowManager.h>
#include <app/server/Dnssd.h>
#include <app/server/Server.h>
#include <platform/CHIPDeviceLayer.h>
#include <setup_payload/OnboardingCodesUtil.h>

namespace {
constexpr char TAG[] = "matter_softap";
esp_netif_t *ap_netif = nullptr;

void wifi_event(void *, esp_event_base_t, int32_t event, void *)
{
    if (event == WIFI_EVENT_AP_START) {
        const auto dhcp = esp_netif_dhcps_start(ap_netif);
        if (dhcp != ESP_OK && dhcp != ESP_ERR_ESP_NETIF_DHCP_ALREADY_STARTED)
            ESP_LOGW(TAG, "SoftAP DHCP: %s", esp_err_to_name(dhcp));
        const auto err = esp_netif_create_ip6_linklocal(ap_netif);
        if (err != ESP_OK) ESP_LOGW(TAG, "SoftAP IPv6: %s", esp_err_to_name(err));
    } else if (event == WIFI_EVENT_AP_STACONNECTED) {
        ESP_LOGI(TAG, "Client joined Matter SoftAP");
    } else if (event == WIFI_EVENT_STA_CONNECTED) {
        ESP_LOGI(TAG, "Station associated with operational Wi-Fi");
    }
}

void ip_event(void *, esp_event_base_t, int32_t, void *data)
{
    if (static_cast<const ip_event_got_ip6_t *>(data)->esp_netif != ap_netif) return;
    const auto err = chip::DeviceLayer::PlatformMgr().ScheduleWork([](intptr_t) {
        chip::app::DnssdServer::Instance().StartServer();
    });
    if (err != CHIP_NO_ERROR) ESP_LOGW(TAG, "Could not schedule Matter DNS-SD refresh");
}

esp_err_t configure_ap(const chip::PayloadContents &payload)
{
    ap_netif = esp_netif_get_handle_from_ifkey("WIFI_AP_DEF");
    if (!ap_netif) ap_netif = esp_netif_create_default_wifi_ap();
    ESP_RETURN_ON_FALSE(ap_netif, ESP_ERR_NO_MEM, TAG, "AP interface");

    esp_netif_ip_info_t ip{};
    ip.ip.addr = ESP_IP4TOADDR(192, 168, 226, 1);
    ip.gw = ip.ip;
    ip.netmask.addr = ESP_IP4TOADDR(255, 255, 255, 0);
    const auto dhcp = esp_netif_dhcps_stop(ap_netif);
    ESP_RETURN_ON_FALSE(dhcp == ESP_OK || dhcp == ESP_ERR_ESP_NETIF_DHCP_ALREADY_STOPPED,
                        dhcp, TAG, "stop DHCP");
    ESP_RETURN_ON_ERROR(esp_netif_set_ip_info(ap_netif, &ip), TAG, "AP address");
    uint32_t lease_minutes = 15;
    ESP_RETURN_ON_ERROR(esp_netif_dhcps_option(ap_netif, ESP_NETIF_OP_SET, ESP_NETIF_IP_ADDRESS_LEASE_TIME,
                                               &lease_minutes, sizeof(lease_minutes)), TAG, "DHCP lease");
    ESP_RETURN_ON_ERROR(esp_event_handler_register(WIFI_EVENT, ESP_EVENT_ANY_ID, wifi_event, nullptr),
                        TAG, "Wi-Fi events");
    ESP_RETURN_ON_ERROR(esp_event_handler_register(IP_EVENT, IP_EVENT_GOT_IP6, ip_event, nullptr),
                        TAG, "IPv6 events");

    const uint16_t discriminator = payload.discriminator.GetLongValue();
    wifi_config_t ap{};
    snprintf(reinterpret_cast<char *>(ap.ap.ssid), sizeof(ap.ap.ssid), "MATTER-%03X-%04X-%04X",
             unsigned(discriminator), unsigned(payload.vendorID), unsigned(payload.productID));
    constexpr uint8_t channels[] = {1, 6, 11};
    ap.ap.channel = channels[esp_random() % 3];
    ap.ap.authmode = WIFI_AUTH_OPEN;
    ap.ap.max_connection = 2;
    ap.ap.beacon_interval = 100;
    uint8_t bssid[6];
    esp_fill_random(bssid, sizeof(bssid));
    bssid[0] = (bssid[0] & 0xFC) | 0x02;

    // Matter 1.1 §5.4.2.6.3, with commissionable opcode and device information.
    const uint8_t discovery[] = {
        0xDD, 15, 0x4A, 0x19, 0x1B, 0x00,
        0x01, 1, 0x00,
        0x02, 6, uint8_t(discriminator), uint8_t(discriminator >> 8),
        uint8_t(payload.vendorID), uint8_t(payload.vendorID >> 8),
        uint8_t(payload.productID), uint8_t(payload.productID >> 8),
    };
    ESP_RETURN_ON_ERROR(esp_wifi_stop(), TAG, "prepare AP");
    ESP_RETURN_ON_ERROR(esp_wifi_set_mode(WIFI_MODE_APSTA), TAG, "AP+STA");
    ESP_RETURN_ON_ERROR(esp_wifi_set_mac(WIFI_IF_AP, bssid), TAG, "random AP BSSID");
    ESP_RETURN_ON_ERROR(esp_wifi_set_config(WIFI_IF_AP, &ap), TAG, "AP settings");
    ESP_RETURN_ON_ERROR(esp_wifi_set_vendor_ie(true, WIFI_VND_IE_TYPE_BEACON, WIFI_VND_IE_ID_0, discovery),
                        TAG, "Matter beacon");
    ESP_RETURN_ON_ERROR(esp_wifi_set_vendor_ie(true, WIFI_VND_IE_TYPE_PROBE_RESP, WIFI_VND_IE_ID_0, discovery),
                        TAG, "Matter probe response");
    ESP_RETURN_ON_ERROR(esp_wifi_start(), TAG, "start Wi-Fi");
    ESP_LOGI(TAG, "Matter SoftAP %s, test address 192.168.226.1:5540", reinterpret_cast<char *>(ap.ap.ssid));
    return ESP_OK;
}
} // namespace

esp_err_t app_softap_start()
{
    chip::DeviceLayer::StackLock lock;
    auto &server = chip::Server::GetInstance();
    if (server.GetFabricTable().FabricCount() != 0) return ESP_OK;

    wifi_config_t saved{};
    ESP_RETURN_ON_ERROR(esp_wifi_get_config(WIFI_IF_STA, &saved), TAG, "read Wi-Fi configuration");
    if (saved.sta.ssid[0] != 0) {
        ESP_LOGW(TAG, "Saved Wi-Fi present. Use a fresh test device for the SoftAP experiment.");
        return ESP_OK;
    }

    chip::PayloadContents payload;
    const chip::RendezvousInformationFlags flags(chip::RendezvousInformationFlag::kSoftAP);
    ESP_RETURN_ON_FALSE(GetPayloadContents(payload, flags) == CHIP_NO_ERROR, ESP_FAIL, TAG, "Matter setup payload");
    ESP_RETURN_ON_ERROR(configure_ap(payload), TAG, "configure Matter SoftAP");

    auto &window = server.GetCommissioningWindowManager();
    if (!window.IsCommissioningWindowOpen()) {
        ESP_RETURN_ON_FALSE(window.OpenBasicCommissioningWindow(chip::System::Clock::Seconds16(900),
                            chip::CommissioningWindowAdvertisement::kDnssdOnly) == CHIP_NO_ERROR,
                            ESP_FAIL, TAG, "open Matter commissioning window");
    }
    PrintOnboardingCodes(payload);
    ESP_LOGI(TAG, "chip-tool setup PIN %08lu, discriminator %u",
             static_cast<unsigned long>(payload.setUpPINCode), unsigned(payload.discriminator.GetLongValue()));
    return ESP_OK;
}

void app_softap_stop()
{
    if (!ap_netif) return;
    const auto err = esp_wifi_set_mode(WIFI_MODE_STA);
    if (err != ESP_OK) ESP_LOGW(TAG, "Could not stop Matter SoftAP: %s", esp_err_to_name(err));
}
#endif
