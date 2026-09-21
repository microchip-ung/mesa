// Copyright (c) 2004-2020 Microchip Technology Inc. and its subsidiaries.
// SPDX-License-Identifier: MIT

#include <stdio.h>
#include <errno.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/ioctl.h>
#include <linux/types.h>
#include <linux/spi/spidev.h>

#include "microchip/ethernet/switch/api.h"
#include "microchip/ethernet/board/api.h"
#include "main.h"
#include "trace.h"

typedef struct {
    int fd;
    int freq;
    int padding;
} spi_conf_t;

static spi_conf_t spi_conf[SPI_USER_CNT];

static mscc_appl_trace_module_t trace_module = {.name = "spi"};

enum { TRACE_GROUP_DEFAULT, TRACE_GROUP_CNT };

static mscc_appl_trace_group_t trace_groups[TRACE_GROUP_CNT] = {
    // TRACE_GROUP_DEFAULT
    {.name = "default", .level = MESA_TRACE_LEVEL_ERROR},
};

/* MEBA callouts */
#define TO_SPI(_a_)     (_a_ & 0x007FFFFF) /* 23 bit SPI address */
#define SPI_NR_BYTES    7                  /* Number of bytes to transmit or receive */
#define SPI_PADDING_MAX 15                 /* Maximum number of optional padding bytes */

mesa_rc spi_read(spi_user_t user, const uint32_t addr, uint32_t *const value)
{
    uint8_t     tx[SPI_NR_BYTES + SPI_PADDING_MAX] = {0};
    uint8_t     rx[sizeof(tx)] = {0};
    uint32_t    siaddr = TO_SPI(addr);
    spi_conf_t *conf = &spi_conf[user];
    int         spi_padding = conf->padding;
    int         ret;

    memset(tx, 0xff, sizeof(tx));
    tx[0] = (uint8_t)(siaddr >> 16);
    tx[1] = (uint8_t)(siaddr >> 8);
    tx[2] = (uint8_t)(siaddr >> 0);

    struct spi_ioc_transfer tr = {
        .tx_buf = (unsigned long)tx,
        .rx_buf = (unsigned long)rx,
        .len = SPI_NR_BYTES + spi_padding,
        .delay_usecs = 0,
        .speed_hz = conf->freq,
        .bits_per_word = 8,
    };

    ret = ioctl(conf->fd, SPI_IOC_MESSAGE(1), &tr);
    if (ret < 1) {
        T_E("spi_read: %s", strerror(errno));
        return MESA_RC_ERROR;
    }

    uint32_t rxword = (rx[3 + spi_padding] << 24) | (rx[4 + spi_padding] << 16) |
                      (rx[5 + spi_padding] << 8) | (rx[6 + spi_padding] << 0);

    *value = rxword;

    T_D("RX: %02x %02x %02x-%02x %02x %02x %02x", tx[0], tx[1], tx[2], rx[3 + spi_padding],
        rx[4 + spi_padding], rx[5 + spi_padding], rx[6 + spi_padding]);

    return MESA_RC_OK;
}

mesa_rc spi_write(spi_user_t user, const uint32_t addr, const uint32_t value)
{
    uint8_t     tx[SPI_NR_BYTES] = {0};
    uint8_t     rx[sizeof(tx)] = {0};
    uint32_t    siaddr = TO_SPI(addr);
    spi_conf_t *conf = &spi_conf[user];
    int         ret;

    tx[0] = (uint8_t)(0x80 | (siaddr >> 16));
    tx[1] = (uint8_t)(siaddr >> 8);
    tx[2] = (uint8_t)(siaddr >> 0);
    tx[3] = (uint8_t)(value >> 24);
    tx[4] = (uint8_t)(value >> 16);
    tx[5] = (uint8_t)(value >> 8);
    tx[6] = (uint8_t)(value >> 0);

    T_D("TX: %02x %02x %02x-%02x %02x %02x %02x", tx[0], tx[1], tx[2], tx[3], tx[4], tx[5], tx[6]);

    struct spi_ioc_transfer tr = {
        .tx_buf = (unsigned long)tx,
        .rx_buf = (unsigned long)rx,
        .len = sizeof(tx),
        .delay_usecs = 0,
        .speed_hz = conf->freq,
        .bits_per_word = 8,
    };

    ret = ioctl(conf->fd, SPI_IOC_MESSAGE(1), &tr);
    if (ret < 1) {
        T_E("spi_write: %s", strerror(errno));
        return MESA_RC_ERROR;
    }

    return MESA_RC_OK;
}

mesa_rc spi_reg_read(const mesa_chip_no_t chip_no, const uint32_t addr, uint32_t *const value)
{
    return spi_read(SPI_USER_REG, addr, value);
}

mesa_rc spi_reg_write(const mesa_chip_no_t chip_no, const uint32_t addr, const uint32_t value)
{
    return spi_write(SPI_USER_REG, addr, value);
}

mesa_rc spi_ctrl_to_user(uint8_t ctrl_idx, uint8_t chip_select, spi_user_t *user)
{
    mesa_rc rc = MESA_RC_OK;

    switch (ctrl_idx) {
    case 0:
        if (chip_select == 1) {
            *user = SPI_USER_CTRL_0_CS_0;
            break;
        }

        if (chip_select == 2) {
            *user = SPI_USER_CTRL_0_CS_1;
            break;
        }

        rc = MESA_RC_ERROR;
        break;
    case 1:
        if (chip_select == 0) {
            *user = SPI_USER_CTRL_1_CS_0;
            break;
        }

        rc = MESA_RC_ERROR;
        break;
    default: rc = MESA_RC_ERROR; break;
    }

    return rc;
}

void spi_ctrl_cs_to_file(uint8_t ctrl_idx, uint8_t cs, char *device)
{
    sprintf(device, "/dev/spidev%d.%d", ctrl_idx, cs);
}

mesa_bool_t spi_is_init(spi_user_t user)
{
    spi_conf_t *conf = &spi_conf[user];

    return conf->fd != 0;
}

mesa_rc spi_io_init(spi_user_t user, const char *device, int freq, int padding)
{
    spi_conf_t *conf;
    uint32_t    speed = freq;
    int         fd, ret, mode = 0;

    if (user >= SPI_USER_CNT) {
        T_E("Invalid spi user %d", user);
        exit(1);
    }

    if (padding > SPI_PADDING_MAX) {
        T_E("Invalid spi_padding %d, Range is 0..%d", padding, SPI_PADDING_MAX);
        exit(1);
    }
    fd = open(device, O_RDWR);
    if (fd < 0) {
        T_E("%s: %s", device, strerror(errno));
        exit(1);
    }

    // TODO, delte this once it has been fixed in the DTS
    ret = ioctl(fd, SPI_IOC_WR_MODE, &mode);
    if (ret < 0) {
        T_E("Error setting spi wr-mode");
        close(fd);
        return MESA_RC_ERROR;
    }

    // TODO, delte this once it has been fixed in the DTS
    ret = ioctl(fd, SPI_IOC_RD_MODE, &mode);
    if (ret < 0) {
        T_E("Error setting spi wr-mode");
        close(fd);
        return MESA_RC_ERROR;
    }

    // Set the speed for the device and not only per transfer: a controller whose
    // clock serves the whole bus, such as the Atmel QSPI, only programs it in
    // its ->setup() callback, and this ioctl is what reaches it.
    ret = ioctl(fd, SPI_IOC_WR_MAX_SPEED_HZ, &speed);
    if (ret < 0) {
        T_E("Error setting spi max speed to %u Hz: %s", speed, strerror(errno));
        close(fd);
        return MESA_RC_ERROR;
    }

    T_D("spi: %s opened", device);
    conf = &spi_conf[user];
    conf->fd = fd;
    conf->freq = freq;
    conf->padding = padding;

    return MESA_RC_OK;
}

void mscc_appl_spi_init(mscc_appl_init_t *init)
{
    if (init->cmd == MSCC_INIT_CMD_REG) {
        mscc_appl_trace_register(&trace_module, trace_groups, TRACE_GROUP_CNT);
    }
}
