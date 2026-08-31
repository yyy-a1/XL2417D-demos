#include "main.h"
#include "TypeDefine.h"
#include "USERAPP.h"
#include "XL24xx_rf_2_4g.h"

BYTE RFbuf;
BYTE RFbuf1;

uint8_t gRfBuffer[32];

void rf_switch_mode(uint8_t mode, uint16_t channel)
{
    CE_CTL_LOW;
    uint8_t rf_mode = 0;
    switch (mode) {
    case TRX_MODE:
    case TX_MODE:
        break;
    case RX_MODE:
        rf_mode = 1;
        break;
    default:
        LOGI("The mode is set incorrectly\n");
        return;
    }
    set_rf_mode(mode);
    rf_set_channel(channel);

    xl_RF_2_4G->STATUS = MASK_ALL_INTER;
    rf_wr_cmd(FLUSH_RX);
    rf_wr_cmd(FLUSH_TX);

    if (rf_mode) {
        CE_CTL_HIGH;
    }
}

uint8_t RxHandler(void)
{
    if (rf_rx_event(gRfBuffer))
    {
        if (gRfBuffer[0] == 0xAA && gRfBuffer[1] == 0x55)
        {
            uint8_t checksum = 0;
            for (uint8_t i = 0; i < 31; i++)
                checksum ^= gRfBuffer[i];

            if (checksum == gRfBuffer[31])
                return gRfBuffer[2];
        }
    }
    return 0;
}
