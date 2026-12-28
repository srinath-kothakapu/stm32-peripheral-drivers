#include "si7021.h"

uint8_t si7021_crc(const uint8_t *data, size_t len)
{
    uint8_t crc = 0;
    while (len--) {
        crc ^= *data++;
        for (int b = 0; b < 8; b++)
            crc = (uint8_t)((crc & 0x80) ? (crc << 1) ^ 0x31 : crc << 1);
    }
    return crc;
}

/* Data sheet: T = 175.72 * raw / 65536 - 46.85. In integers, so no FPU is needed. */
int32_t si7021_to_centi(uint16_t raw)
{
    return (int32_t)((17572u * (uint32_t)raw + 32768u) >> 16) - 4685;
}

drv_status_t si7021_start(i2c_regs_t *i)
{
    static const uint8_t cmd = 0xF3; /* measure temperature, no clock stretching */
    return i2c_write(i, SI7021_ADDR, &cmd, 1);
}

drv_status_t si7021_fetch(i2c_regs_t *i, int32_t *centi)
{
    uint8_t d[3];
    drv_status_t r = i2c_read(i, SI7021_ADDR, d, sizeof d);
    if (r != DRV_OK)
        return r;
    if (si7021_crc(d, 2) != d[2])
        return DRV_BAD_CRC;
    *centi = si7021_to_centi((uint16_t)((d[0] << 8 | d[1]) & 0xFFFC)); /* the two low bits are status bits */
    return DRV_OK;
}
