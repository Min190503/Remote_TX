#include "joystick.h"
#include "esp_adc/adc_oneshot.h"
#include "driver/gpio.h"
#include "stdlib.h"

#define SW1_PIN 15
#define SW2_PIN 16

#define JOY_CENTER  1500
#define DEADBAND    30
#define EMA_ALPHA   0.3f

static adc_oneshot_unit_handle_t adc_handle;


//Loc ADC joystick
static float smooth_throttle    = 1000.0f;
static float smooth_yaw         = JOY_CENTER;
static float smooth_pitch       = JOY_CENTER;
static float smooth_roll         = JOY_CENTER;

//ep ve 1500 neu lech < 30
static uint16_t apply_deadband(uint16_t value, uint16_t center, uint16_t deadband){
    //ep kieu sang int de tru khong bi loi tran so am
    if(abs((int)value - (int)center) < deadband){
        return center;
    }
    return value;
}
static uint16_t apply_ema_filter(uint16_t raw_val, float *smooth_val, float alpha){
    *smooth_val = (*smooth_val * (1.0f - alpha)) + ((float)raw_val * alpha);
    return (uint16_t)(*smooth_val + 0.5f);
}

//map
static uint16_t map_adc(int val){
    if (val < 0)
    {
        val = 0;
    }
    if (val > 4095)
    {
        val = 4095;
    }

    return (uint16_t) (1000 + ((val * 1000) + 2047) / 4095); 
}

static uint16_t read_channel(adc_channel_t ch){
    int sum = 0;
    for (int  i = 0; i < 8; i++)
    {
        int raw;
        adc_oneshot_read(adc_handle, ch, &raw);
        sum += raw;
    }
    return map_adc(sum / 8);
}

void Joystick_Init(void){
    //ADC init
    adc_oneshot_unit_init_cfg_t unit_cfg = {
        .unit_id = ADC_UNIT_1,
    };
    adc_oneshot_new_unit(&unit_cfg, &adc_handle);


    //cau hinh tung channel
    adc_oneshot_chan_cfg_t chan_cfg = {
        .atten      = ADC_ATTEN_DB_11,
        .bitwidth   = ADC_BITWIDTH_12,
    };
    adc_oneshot_config_channel(adc_handle, ADC_CHANNEL_3, &chan_cfg);   //GPIO4
    adc_oneshot_config_channel(adc_handle, ADC_CHANNEL_4, &chan_cfg);   //GPIO5
    adc_oneshot_config_channel(adc_handle, ADC_CHANNEL_5, &chan_cfg);   //GPIO6
    adc_oneshot_config_channel(adc_handle, ADC_CHANNEL_6, &chan_cfg);   //GPIO7


    //Switch GPIO
    gpio_config_t sw_cfg = {
        .pin_bit_mask   = (1ULL << SW1_PIN) | (1ULL <<SW2_PIN),
        .mode           = GPIO_MODE_INPUT,
        .pull_up_en     = GPIO_PULLUP_ENABLE,
        .pull_down_en   = GPIO_PULLDOWN_DISABLE,
        .intr_type      = GPIO_INTR_DISABLE
    };
    gpio_config(&sw_cfg);
}

void Joystick_Read(Joystick_Data_t *data){
    //doc gia tri da map
    uint16_t raw_throttle   = read_channel(ADC_CHANNEL_3); //GPIO4
    uint16_t raw_yaw        = read_channel(ADC_CHANNEL_4); //GPIO5
    uint16_t raw_pitch      = read_channel(ADC_CHANNEL_5); //GPIO6
    uint16_t raw_roll       = read_channel(ADC_CHANNEL_6); //GPIO7

    //loc diem 1500
    raw_yaw     = apply_deadband(raw_yaw, JOY_CENTER, DEADBAND);
    raw_pitch   = apply_deadband(raw_pitch, JOY_CENTER, DEADBAND);
    raw_roll    = apply_deadband(raw_roll, JOY_CENTER, DEADBAND);

    //toan dai bang EMA
    data->throttle  = apply_ema_filter(raw_throttle, &smooth_throttle, EMA_ALPHA);
    data->yaw       = apply_ema_filter(raw_yaw, &smooth_yaw, EMA_ALPHA);
    data->pitch     = apply_ema_filter(raw_pitch, &smooth_pitch, EMA_ALPHA);
    data->roll      = apply_ema_filter(raw_roll, &smooth_roll, EMA_ALPHA);

    data->sw1       = !gpio_get_level(SW1_PIN);  //active low
    data->sw2       = !gpio_get_level(SW2_PIN); 

}