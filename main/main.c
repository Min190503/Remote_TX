#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "joystick.h"
// #include "nrf24_esp.h"
#include "esp_now_ctrl.h"
#include "esp_mac.h"
#include "esp_now.h"

uint8_t receiver_mac[] = {0xDC, 0xB4, 0xD9, 0x13, 0x63, 0x18};

void on_telemetry_received(Telemetry_Packed_t *tele)
{
    printf("[DRONE TRA VE] Song: %4d dBm | Ping: %3lu Hz | Pin: %.1fV\n",
           tele->rssi, tele->pps, tele->volt);
}

void app_main(void)
{
    Joystick_Init();
    // NRF24_ESP_Init();
    ESP_ERROR_CHECK(esp_now_ctrl_init(on_telemetry_received));

    printf("Remote Controller Started\n");

    Joystick_Data_t js;
    ESP_NOW_Data_t joy_data;

    while (1)
    {
        Joystick_Read(&js);
        joy_data.throttle = js.throttle;
        joy_data.roll = js.roll;
        joy_data.pitch = js.pitch;
        joy_data.yaw = js.yaw;
        joy_data.sw1 = js.sw1;
        joy_data.sw2 = js.sw2;

        esp_err_t result = esp_now_ctrl_send(receiver_mac, &joy_data);

        if (result == ESP_OK)
        {
            // printf(".");
            // fflush(stdout);

            printf("(T): %4d | (R): %4d | (P): %4d | (Y): %4d | SW: %d-%d\n", 
                   js.throttle, js.roll, js.pitch, js.yaw, js.sw1, js.sw2);
        }
        else
        {
            // printf("\nLOI BAN SONG, Ma loi: %d\n", result);
        }

        vTaskDelay(pdMS_TO_TICKS(20)); // 50Hz
    }
}
