#ifndef STATUS_H
#define STATUS_H
/* Every function that waits for the hardware returns one of these. No driver waits forever. */
typedef enum { DRV_OK = 0, DRV_TIMEOUT, DRV_NACK, DRV_BUS_ERROR, DRV_BAD_ARG, DRV_BAD_CRC } drv_status_t;
#endif
