#include "xpt2046_spi_espidf.h"
#include "esp_err.h"
#include "driver/gpio.h"
#include <string.h>

static int read_channel(void *context, uint8_t command, uint16_t *sample)
{
    rh_xpt2046_espidf_t *adapter = (rh_xpt2046_espidf_t *)context;
    if (!adapter || !adapter->device || !sample) return -1;
    spi_transaction_t transaction;
    memset(&transaction, 0, sizeof(transaction));
    transaction.length = 24;
    transaction.rxlength = 24;
    transaction.flags = SPI_TRANS_USE_TXDATA | SPI_TRANS_USE_RXDATA;
    transaction.tx_data[0] = command;
    if (spi_device_transmit(adapter->device, &transaction) != ESP_OK) return -1;
    uint16_t raw = (uint16_t)(((uint16_t)transaction.rx_data[1] << 8) |
                               transaction.rx_data[2]);
    *sample = (uint16_t)((raw >> 3) & 0x0FFFu);
    return 0;
}

int rh_xpt2046_espidf_attach(rh_xpt2046_espidf_t *adapter, spi_host_device_t host,
                             int cs_gpio, int clock_hz)
{
    if (!adapter || (host != SPI2_HOST && host != SPI3_HOST) ||
        cs_gpio < 0 || cs_gpio >= GPIO_NUM_MAX || clock_hz <= 0)
        return ESP_ERR_INVALID_ARG;
    memset(adapter, 0, sizeof(*adapter));
    spi_device_interface_config_t config;
    memset(&config, 0, sizeof(config));
    config.clock_speed_hz = clock_hz;
    config.mode = 0;
    config.spics_io_num = cs_gpio;
    config.queue_size = 1;
    esp_err_t result = spi_bus_add_device(host, &config, &adapter->device);
    if (result != ESP_OK) adapter->device = NULL;
    return result;
}

esp_err_t rh_xpt2046_espidf_detach(rh_xpt2046_espidf_t *adapter)
{
    if (!adapter) return ESP_ERR_INVALID_ARG;
    if (!adapter->device) return ESP_ERR_INVALID_STATE;
    esp_err_t result = spi_bus_remove_device(adapter->device);
    if (result == ESP_OK) adapter->device = NULL;
    return result;
}

rh_xpt2046_transport_t rh_xpt2046_espidf_transport(rh_xpt2046_espidf_t *adapter)
{
    rh_xpt2046_transport_t transport = { adapter, read_channel };
    return transport;
}
