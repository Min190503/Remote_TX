#ifndef ESP_NOW_CTRL_H
#define ESP_NOW_CTRL_H

#include <stdint.h>
#include "esp_err.h"


//struct ctr
typedef struct {
    uint16_t throttle;
    uint16_t roll;
    uint16_t pitch;
    uint16_t yaw;
    uint8_t  sw1;
    uint8_t  sw2;
} __attribute__((packed)) ESP_NOW_Data_t;


//struct telemetry
typedef struct 
{
    int rssi;
    uint32_t pps;
    float volt;
} __attribute__((packed)) Telemetry_Packed_t;

typedef void (*telemetry_cb_t)(Telemetry_Packed_t *tele);

esp_err_t esp_now_ctrl_init(telemetry_cb_t callback);

esp_err_t esp_now_ctrl_send(const uint8_t *peer_mac, ESP_NOW_Data_t *data);

#endif