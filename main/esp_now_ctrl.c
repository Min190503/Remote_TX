#include "esp_now_ctrl.h"
#include "esp_wifi.h"
#include "esp_netif.h"
#include "nvs_flash.h"
#include "esp_log.h"
#include <string.h>
#include "esp_now.h"

static const char *TAG = "ESP_NOW_CTRL";

static telemetry_cb_t app_telemetery_cb = NULL;

static void internal_on_recv(const esp_now_recv_info_t *info, const uint8_t *data, int len){
    if(len == sizeof(Telemetry_Packed_t) && app_telemetery_cb != NULL){
        app_telemetery_cb((Telemetry_Packed_t *)data);
    }
}


esp_err_t esp_now_ctrl_init(telemetry_cb_t callback) {

    app_telemetery_cb = callback;
   
    esp_err_t ret = nvs_flash_init();
    if (ret == ESP_ERR_NVS_NO_FREE_PAGES || ret == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        ESP_ERROR_CHECK(nvs_flash_erase());
        ret = nvs_flash_init();
    }
    ESP_ERROR_CHECK(ret);

    //Khoi tạo Network Interface va Event Loop
    ESP_ERROR_CHECK(esp_netif_init());
    ESP_ERROR_CHECK(esp_event_loop_create_default());

    //Khoi tạo WiFi mode Station
    wifi_init_config_t cfg = WIFI_INIT_CONFIG_DEFAULT();
    ESP_ERROR_CHECK(esp_wifi_init(&cfg));
    ESP_ERROR_CHECK(esp_wifi_set_storage(WIFI_STORAGE_RAM));
    ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_STA));
    ESP_ERROR_CHECK(esp_wifi_start());

    ESP_ERROR_CHECK(esp_wifi_set_channel(1, WIFI_SECOND_CHAN_NONE));
    ESP_ERROR_CHECK(esp_wifi_set_max_tx_power(78));

    //Khoi tao ESP-NOW
    if (esp_now_init() != ESP_OK) {
        ESP_LOGE(TAG, "Error initializing ESP-NOW");
        return ESP_FAIL;
    }

    ESP_ERROR_CHECK(esp_now_register_recv_cb(internal_on_recv));

    ESP_LOGI(TAG, "ESP-NOW Initialized");
    return ESP_OK;
}


//Gui du lieu
esp_err_t esp_now_ctrl_send(const uint8_t *peer_mac, ESP_NOW_Data_t *data) {
    if (!esp_now_is_peer_exist(peer_mac)) {
        esp_now_peer_info_t peerInfo = {};
        memcpy(peerInfo.peer_addr, peer_mac, 6);
        peerInfo.channel = 1; 
        peerInfo.encrypt = false;
        esp_now_add_peer(&peerInfo);
    }

    return esp_now_send(peer_mac, (uint8_t *)data, sizeof(ESP_NOW_Data_t));
}