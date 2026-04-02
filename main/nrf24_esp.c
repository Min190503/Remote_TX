#include "nrf24_esp.h"
#include "driver/spi_master.h"
#include "driver/gpio.h" 
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "rom/ets_sys.h"

//PIN def
#define CE_PIN      21
#define CSN_PIN     47
#define SCK_PIN     1
#define MOSI_PIN    2
#define MISO_PIN    8


//MRF24 registers
#define REG_CONFIG      0x00
#define REG_EN_AA       0x01
#define REG_EN_RXADDR   0x02
#define REG_RF_CH       0x05
#define REG_RF_SETUP    0x06
#define REG_STATUS      0x07
#define REG_TX_ADDR     0x10
#define REG_RX_ADDR_P0  0x0A
#define REG_RX_PW_P0    0x11


//Command
#define CMD_W_REGISTER      0x20
#define CMD_W_TX_PAYLOAD    0xA0
#define CMD_FLUSH_TX        0xE1
#define CMD_NOP             0xFF


static spi_device_handle_t spi_handle;

//CE/CSN
static void CE_High(void) { gpio_set_level(CE_PIN, 1); }
static void CE_Low(void) { gpio_set_level(CE_PIN, 0); }
static void CSN_High(void) { gpio_set_level(CSN_PIN, 1); }
static void CSN_Low(void) { gpio_set_level(CSN_PIN, 0); }


//SPI transfer
static void SPI_Transfer(uint8_t *tx, uint8_t *rx, int len){
    spi_transaction_t t = {
        .length     = len * 8,
        .tx_buffer  = tx,
        .rx_buffer  = rx,
    };
    CSN_Low();
    spi_device_transmit(spi_handle, &t);
    CSN_High();
}

//Ghi Register
static void WriteReg(uint8_t reg, uint8_t val){
    uint8_t tx[2] = {CMD_W_REGISTER | reg, val};
    uint8_t rx[2];
    SPI_Transfer(tx, rx, 2);
}

static void WriteRegMulti(uint8_t reg, uint8_t *data, int len){
    uint8_t tx[6] =  {CMD_W_REGISTER | reg};
    for (int i = 0; i < len; i++)
    {
        tx[i+1] = data[i];
    }
    uint8_t rx[6];
    SPI_Transfer(tx, rx, len+1);
}

//Init
void NRF24_ESP_Init(void){
    //Gpio CE, CSN
    gpio_config_t io_cfg = {
        .pin_bit_mask   = (1ULL << CE_PIN) | (1ULL << CSN_PIN),
        .mode           = GPIO_MODE_OUTPUT,
        .pull_up_en     = GPIO_PULLUP_DISABLE,
    };
    gpio_config(&io_cfg);
    CE_Low();
    CSN_High();
    
    //SPI bus
    spi_bus_config_t bus_cfg = {
        .mosi_io_num    = MOSI_PIN,
        .miso_io_num    = MISO_PIN,
        .sclk_io_num    = SCK_PIN,
        .quadwp_io_num  = -1,
        .quadhd_io_num  = -1,
    };
    spi_bus_initialize(SPI2_HOST, &bus_cfg, 0);

    //SPI device
    spi_device_interface_config_t dev_cfg = {
        .clock_speed_hz = 1000000,      //1MHz
        .mode           = 0,            //SPI Mode 0
        .spics_io_num   = -1,           //CS 
        .queue_size     = 7,
    };
    spi_bus_add_device(SPI2_HOST, &dev_cfg, &spi_handle);

    vTaskDelay(pdMS_TO_TICKS(100));


    //Cau hinh NRF24 TX Mode
    WriteReg(REG_CONFIG,    0x0E);  // PTX, CRC 1 byte, Power up
    WriteReg(REG_EN_AA,     0x00);  // Tắt Auto-ACK
    WriteReg(REG_EN_RXADDR, 0x01);  // Enable pipe 0
    WriteReg(REG_RF_CH,     76);    // Channel 76
    WriteReg(REG_RF_SETUP,  0x06);  // 1Mbps, 0dBm
    WriteReg(REG_RX_PW_P0,  NRF24_PAYLOAD_SIZE);

    //dia chi TX va RX 
    uint8_t addr[5] = {0xE7, 0xE7, 0xE7, 0xE7, 0xE7};
    WriteRegMulti(REG_TX_ADDR,      addr, 5);
    WriteRegMulti(REG_RX_ADDR_P0,   addr, 5);


    //Flush TX FIFO
    uint8_t tx = CMD_FLUSH_TX;
    uint8_t rx;



    CSN_Low();
    spi_transaction_t t = {.length=8, .tx_buffer=&tx, .rx_buffer=&rx};
    spi_device_transmit(spi_handle, &t);
    CSN_High();

      // Verify CONFIG
    uint8_t vtx[2] = {0x00, 0xAA};
    uint8_t vrx[2] = {0};
    SPI_Transfer(vtx, vrx, 2);
    printf("NRF24 CONFIG = 0x%02X (expect 0x0E)\n", vrx[1]);

    // Verify RF_CH
    vtx[0] = 0x05; vtx[1] = 0xFF;
    SPI_Transfer(vtx, vrx, 2);
    printf("NRF24 RF_CH = %d (expect 76)\n", vrx[1]);

    //Reset STATUS
    WriteReg(REG_STATUS, 0x70);
}

//gui PAYLOAD
void NRF24_ESP_Send(uint8_t *data, uint8_t len){
    uint8_t tx_buf[33] = {0};
    uint8_t rx_buf[33] = {0};

    tx_buf[0] = CMD_W_TX_PAYLOAD;
    for(int i = 0; i < len; i++){
        tx_buf[i+1] = data[i];
    }
    SPI_Transfer(tx_buf, rx_buf, len + 1);

    CE_High();
    ets_delay_us(130);  
    CE_Low();

    // Chờ TX xong và đọc STATUS
    vTaskDelay(pdMS_TO_TICKS(1));
    
    uint8_t tx_s[2] = {0xFF, 0xFF};  // NOP
    uint8_t rx_s[2] = {0};
    SPI_Transfer(tx_s, rx_s, 2);
    uint8_t status = rx_s[0];
    
    if(status & 0x20){
        printf("TX OK\n");
    } else if(status & 0x10){
        printf("TX FAIL (MAX_RT)\n");
    }

    WriteReg(REG_STATUS, 0x70);  // Clear flags
}