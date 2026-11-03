// Copyright (c) 2004-2020 Microchip Technology Inc. and its subsidiaries.
// SPDX-License-Identifier: MIT

/* Malibu25G Part bumbers */
#define PHY_TYPE_8263 0x8263
#define PHY_TYPE_8262 0x8262
#define PHY_TYPE_8264 0x8264
#define PHY_TYPE_8267 0x8267
#define PHY_TYPE_8268 0x8268
#define PHY_TYPE_8022 0x8022
#define PHY_TYPE_8023 0x8023
#define PHY_TYPE_8024 0x8024
#define PHY_TYPE_8042 0x8042
#define PHY_TYPE_8043 0x8043
#define PHY_TYPE_8044 0x8044

/* Malibu10G Part Numbers */
#define PHY_TYPE_8256 0x8256
#define PHY_TYPE_8257 0x8257
#define PHY_TYPE_8258 0x8258

/* Viper PHY Part Numbers */
#define PHY_TYPE_8582 8582
#define PHY_TYPE_8584 8584
#define PHY_TYPE_8575 8575
#define PHY_TYPE_8564 8564
#define PHY_TYPE_8562 8562
#define PHY_TYPE_8586 8586

/* Tesla PHY Part Numbers */
#define PHY_TYPE_8574 8574
#define PHY_TYPE_8504 8504
#define PHY_TYPE_8572 8572
#define PHY_TYPE_8552 8552

/* LAN8814 PHY Part Number */
#define PHY_TYPE_8814 8814

/* LAN8842 PHY Part Number */
#define PHY_TYPE_8842 8841

/* KSZ PHY Part number */
#define PHY_TYPE_9031 9031
#define PHY_TYPE_9131 9131

/* Molineux PHY Part number */
#define PHY_TYPE_8870 8870
#define PHY_TYPE_8871 8871
#define PHY_TYPE_8872 8872

/* Ewood/Goodison PHY Part number */
#define PHY_TYPE_8881 8881
#define PHY_TYPE_8882 8882
#define PHY_TYPE_8883 8883
#define PHY_TYPE_8884 8884
#define PHY_TYPE_8781 8781
#define PHY_TYPE_8782 8782

/* Etna/Gramos PHY Model Number */
#define PHY_TYPE_888X_I 47
#define PHY_TYPE_878X_I 46

#define MASK_8BIT  0xFF
#define MASK_16BIT 0xFFFF             /* 16 Bit Mask value */
#define MASK_32BIT 0xFFFFFFFF         /* 32 Bit Mask value */
#define MASK_64BIT 0xFFFFFFFFFFFFFFFF /* 64 Bit mask value */

typedef enum {
    PHY_FAMILY_MALIBU_10G,
    PHY_FAMILY_VIPER,
    PHY_FAMILY_TESLA,
    PHY_FAMILY_LAN8814,
    PHY_FAMILY_MALIBU_25G,
    PHY_FAMILY_KSZ,
    PHY_FAMILY_LAN8842,
    PHY_FAMILY_LAN887X,
    PHY_FAMILY_LAN8X8X,
} phy_family_t;

typedef struct {
    phy_family_t family;
    const char  *family_name;
} demo_phy_info_t;

mepa_rc phy_family_detect(meba_inst_t      meba_instance,
                          mepa_port_no_t   port_no,
                          demo_phy_info_t *phy_info);

mepa_rc mepa_dev_create_check(meba_inst_t meba_instance, mepa_port_no_t port_no);

int atoi_Conversion(const char *strg);
