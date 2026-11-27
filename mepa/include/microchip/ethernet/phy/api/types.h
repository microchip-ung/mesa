// Copyright (c) 2004-2020 Microchip Technology Inc. and its subsidiaries.
// SPDX-License-Identifier: MIT

#ifndef MICROCHIP_ETHERNET_PHY_API_TYPES_H
#define MICROCHIP_ETHERNET_PHY_API_TYPES_H

#include <microchip/ethernet/common.h>
#include <microchip/ethernet/hdr_start.h>  /**< ALL INCLUDE ABOVE THIS LINE */

struct mepa_callout_ctx;

struct mepa_ts_driver;
struct mepa_tc10_driver;
struct mepa_t1s_driver;

/** \brief Contains methods that are specific to each phy. */
struct mepa_driver;

/** \brief Represents an instance of the mepa_driver. */
struct mepa_device;
typedef struct mepa_device mepa_device_t;

/**  This is pure annotation to warn the user that a given pointer will be used
     stored internally and used at a later point in time. Application is
     responsible for ensuring that such pointers remains valid through out the
     lifetime of the givne MEPA instance. */
#define MEPA_SHARED_PTR

typedef mesa_aneg_t mepa_aneg_t;
typedef mesa_bool_t mepa_bool_t;
typedef mesa_chip_no_t mepa_chip_no_t;
typedef mesa_fiber_port_speed_t mepa_fiber_port_speed_t;
typedef mesa_phy_mdi_t mepa_mdi_t;
typedef mesa_phy_media_interface_t mepa_media_interface_t;
typedef mesa_port_interface_t mepa_port_interface_t;
typedef mesa_port_no_t mepa_port_no_t;
typedef mesa_port_speed_t mepa_port_speed_t;
typedef mesa_rc mepa_rc;
typedef mesa_sd10g_media_type_t mepa_sd10g_media_type_t;
typedef mesa_phy_power_mode_t mepa_power_mode_t;
typedef mesa_phy_status_1g_t mepa_aneg_status_t;
typedef mesa_phy_rgmii_conf_t mepa_rgmii_conf_t;
typedef mesa_phy_tbi_conf_t mepa_tbi_conf_t;
typedef mesa_phy_forced_reset_t mepa_forced_reset_t;
typedef mesa_phy_pkt_mode_t mepa_pkt_mode_t;
typedef mesa_phy_reset_conf_t mepa_reset_conf_t;
typedef mesa_phy_event_t mepa_event_t;
typedef mesa_phy_veriphy_status_t mepa_cable_diag_status_t;
typedef mesa_port_admin_state_t mepa_port_admin_state_t;
typedef mesa_debug_printf_t mepa_debug_print_t;
typedef mesa_tunable_type_t mepa_tunable_type_t;
typedef mesa_link_id_t mepa_link_id_t;
typedef mesa_tunable_t mepa_tunable_t;
typedef uint16_t mepa_vid_t;
typedef uint16_t mepa_etype_t;

/** \brief ABP Register Access index */
typedef enum {
    MEPA_REGACC_APB_PORT_BASE_ADDR_IDX = 0,     /**< PHY APB offset */
    MEPA_REGACC_APB_PORT_BASE_ADDR_TC10_PORT,   /**< TC10 port offset */
    MEPA_REGACC_APB_BASE_ADDR_IDX_MAX
} mepa_regacc_apb_idx_t;

/** \brief Advertise disable flags. */
typedef enum {
    MEPA_ADV_DIS_HDX = 0x00000001,     /**< Disable Half duplex */
    MEPA_ADV_DIS_FDX = 0x00000002,     /**< Disable Full duplex */
    MEPA_ADV_UP_MEP_LOOP = 0x00000004, /**< Use port for UP MEP loop port */
    MEPA_ADV_DIS_2500M = 0x00000008,   /**< Disable 2.5G mode */
    MEPA_ADV_DIS_1G = 0x00000010,      /**< Disable 1G mode */
    MEPA_ADV_DIS_100M = 0x00000040,    /**< Disable 100Mbit mode */
    MEPA_ADV_DIS_10M = 0x00000080,     /**< Disable 10Mbit mode */
    MEPA_ADV_DIS_5G = 0x00000100,      /**< Disable 5G mode */
    MEPA_ADV_DIS_10G = 0x00000200,     /**< Disable 10G mode */
    MEPA_ADV_DIS_RESTART_ANEG = 0x00000400, /**< Do not restart aneg */
    MEPA_ADV_DIS_25G = 0x00000800,     /**< Disable 25G mode (not part of MEPA_ADV_DIS_SPEED) */
    MEPA_ADV_DIS_SPEED =
        (MEPA_ADV_DIS_10M | MEPA_ADV_DIS_100M | MEPA_ADV_DIS_1G |
         MEPA_ADV_DIS_2500M | MEPA_ADV_DIS_5G |
         MEPA_ADV_DIS_10G), /**< All speed bits */
    MEPA_ADV_DIS_DUPLEX =
        (MEPA_ADV_DIS_HDX | MEPA_ADV_DIS_FDX), /**< All duplex bits */
    MEPA_ADV_DIS_ALL = (MEPA_ADV_DIS_SPEED | MEPA_ADV_DIS_DUPLEX |
                        MEPA_ADV_UP_MEP_LOOP) /**< All valid bits */
} mepa_adv_dis_t;


/** \brief Port speeds */
#define MEPA_SPEED_UNDEFINED MESA_SPEED_UNDEFINED
#define MEPA_SPEED_10M       MESA_SPEED_10M
#define MEPA_SPEED_100M      MESA_SPEED_100M
#define MEPA_SPEED_1G        MESA_SPEED_1G
#define MEPA_SPEED_AUTO      MESA_SPEED_AUTO

typedef mesa_port_admin_state_t mepa_port_admin_state_t;

/** \brief Port speeds */
#define MEPA_SPEED_UNDEFINED MESA_SPEED_UNDEFINED
#define MEPA_SPEED_10M       MESA_SPEED_10M
#define MEPA_SPEED_100M      MESA_SPEED_100M
#define MEPA_SPEED_1G        MESA_SPEED_1G
#define MEPA_SPEED_AUTO      MESA_SPEED_AUTO


/** \brief Cable diagnostics status */
#define MEPA_CABLE_DIAG_STATUS_OK        MESA_VERIPHY_STATUS_OK
#define MEPA_CABLE_DIAG_STATUS_OPEN      MESA_VERIPHY_STATUS_OPEN
#define MEPA_CABLE_DIAG_STATUS_SHORT     MESA_VERIPHY_STATUS_SHORT
#define MEPA_CABLE_DIAG_STATUS_ABNORM    MESA_VERIPHY_STATUS_ABNORM
#define MEPA_CABLE_DIAG_STATUS_SHORT_A   MESA_VERIPHY_STATUS_SHORT_A
#define MEPA_CABLE_DIAG_STATUS_SHORT_B   MESA_VERIPHY_STATUS_SHORT_B
#define MEPA_CABLE_DIAG_STATUS_SHORT_C   MESA_VERIPHY_STATUS_SHORT_C
#define MEPA_CABLE_DIAG_STATUS_SHORT_D   MESA_VERIPHY_STATUS_SHORT_D
#define MEPA_CABLE_DIAG_STATUS_COUPL_A   MESA_VERIPHY_STATUS_COUPL_A
#define MEPA_CABLE_DIAG_STATUS_COUPL_B   MESA_VERIPHY_STATUS_COUPL_B
#define MEPA_CABLE_DIAG_STATUS_COUPL_C   MESA_VERIPHY_STATUS_COUPL_C
#define MEPA_CABLE_DIAG_STATUS_COUPL_D   MESA_VERIPHY_STATUS_COUPL_D
#define MEPA_CABLE_DIAG_STATUS_UNKNOWN   MESA_VERIPHY_STATUS_UNKNOWN
#define MEPA_CABLE_DIAG_STATUS_RUNNING   MESA_VERIPHY_STATUS_RUNNING
#define MEPA_CABLE_DIAG_STATUS_ABSENT    MESA_VERIPHY_STATUS_ABSENT
#define MEPA_CABLE_DIAG_STATUS_NOISE     MESA_VERIPHY_STATUS_NOISE

/** \brief PHY events */
#define MEPA_LINK_LOS MESA_PHY_LINK_LOS_EV
#define MEPA_FAST_LINK_FAIL MESA_PHY_LINK_FFAIL_EV

typedef enum {
    MEPA_ADV_SIDE_NONE,
    MEPA_ADV_SIDE_HOST,
    MEPA_ADV_SIDE_LINE,
    MEPA_ADV_SIDE_HOST_LINE,
} mepa_adv_side_t;

/** \brief PHY auto negotiation advertisement */
typedef struct {
    mepa_bool_t      speed_10m_hdx;    /**< 10Mbps, half duplex */
    mepa_bool_t      speed_10m_fdx;    /**< 10Mbps, full duplex */
    mepa_bool_t      speed_100m_hdx;   /**< 100Mbps, half duplex */
    mepa_bool_t      speed_100m_fdx;   /**< 100Mbps, full duplex */
    mepa_bool_t      speed_1g_fdx;     /**< 1000Mpbs, full duplex */
    mepa_bool_t      speed_1g_hdx;     /**< 1000Mpbs, full duplex */
    mepa_bool_t      tx_remote_fault;  /**< Local Application fault indication for Link Partner */
    mepa_bool_t      speed_2g5_fdx;    /**< 2500Mpbs, full duplex */
    mepa_bool_t      speed_5g_fdx;     /**< 5GE, full duplex */
    mepa_bool_t      speed_10g_fdx;    /**< 10GE, full duplex */
    mepa_bool_t      speed_25g_fdx;     /**< 25G-R Full Duplex */
    mepa_bool_t      speed_25g_kr_s_fdx; /**< 25G-KR-S Full Duplex */
    mepa_bool_t      next_page_enable;   /**< Next page Ability*/
    mepa_bool_t      no_restart_aneg;  /**< Do not restart aneg */
    mepa_adv_side_t  advertise_dir;    /**< Abilities Advertise Direction */
} mepa_aneg_adv_t;

/** \brief MAC Address */
typedef struct {
    uint8_t addr[6];   /**< Network byte order */
} mepa_mac_t;

/** \brief Cable diagnostics result */
typedef struct {
    mesa_bool_t               link;      /**< Link status */
    mepa_cable_diag_status_t  status[4]; /**< Status, pair A-D (0-3) */
    uint8_t                   length[4]; /**< Length (meters), pair A-D (0-3) */
} mepa_cable_diag_result_t;

/** \brief phy reset points */
typedef enum {
    MEPA_RESET_POINT_DEFAULT = 0,
    MEPA_RESET_POINT_PRE,
    MEPA_RESET_POINT_POST,
    MEPA_RESET_POINT_POST_MAC
} mepa_reset_point_t;

typedef struct {
    mepa_media_interface_t media_intf;
    mepa_reset_point_t     reset_point;
    mepa_bool_t            framepreempt_en;      // default is disable(0)
} mepa_reset_param_t;

/** \brief Represents the status of the PHY. */
typedef struct {
    mepa_bool_t link;        /**< Link is up */
    mepa_port_speed_t speed; /**< Speed */
    mepa_bool_t master;      /**< Master/Slave Mode */
    mepa_bool_t fdx;         /**< Full duplex */
    mepa_aneg_t aneg;        /**< Auto-negotiation */
    mepa_bool_t copper;      /**< For dual-media ports */
    mepa_bool_t fiber;       /**< For dual-media ports */
} mepa_status_t;


typedef enum {
    MEPA_CLAUSE_37_RF_LINK_OK,        /**< Link OK */
    MEPA_CLAUSE_37_RF_OFFLINE,        /**< Off line */
    MEPA_CLAUSE_37_RF_LINK_FAILURE,   /**< Link failure */
    MEPA_CLAUSE_37_RF_AUTONEG_ERROR   /**< Autoneg error */
} mepa_cl37_remote_fault_t;


/**
 * Advertisement Word (Refer to IEEE 802.3 Clause 37):
 *  MSB                                                                         LSB
   D15  D14  D13  D12  D11  D10   D9   D8   D7   D6   D5   D4   D3   D2   D1   D0
 * +----+----+----+----+----+----+----+----+----+----+----+----+----+----+----+----+
 * | NP | Ack| RF2| RF1|rsvd|rsvd|rsvd| PS2| PS1| HD | FD |rsvd|rsvd|rsvd|rsvd|rsvd|
 * +----+----+----+----+----+----+----+----+----+----+----+----+----+----+----+----+
 **/
typedef struct {
    mepa_bool_t                enable;              /**< Enable or disable Clause 37 Auto-Negotiation */
    mepa_adv_side_t            advertise_dir;       /**< Direction of advertisement */
    mepa_bool_t                symmetric_pause;     /**< PS1: Symmetric pause capability (flow control in both directions) */
    mepa_bool_t                asymmetric_pause;    /**< PS2: Asymmetric pause capability (flow control in one direction) */
    mepa_cl37_remote_fault_t   remote_fault;        /**< RF2, RF1: Remote fault indication type (e.g., link failure) */
    mepa_bool_t                acknowledge;         /**< Ack: Acknowledge reception of a received Clause 37 config */
    mepa_bool_t                next_page;           /**< NP: Next page capability supported (used for extended negotiation) */
    uint16_t                   next_page_abilities; /**< Next Page Abilities: Optional 16-bit representing additional capabilities when Next Page (NP) is set. Format follows Clause 37 next page encoding */
} mepa_cl37_conf_t;


/** \brief manual negotiation preferred state
 *
 * For 1000BASE-T PHYs this selects the master/slave state in IEEE registers 9,10.
 * For BASE-T1 PHYs this selects the master/slave role, at any speed. When the
 * speed is forced one side of the link must be master and the other slave,
 * otherwise the link does not come up. When auto-negotiation is used it is the
 * preferred role.
 */
typedef enum {
    MEPA_MANUAL_NEG_DISABLED = 0, /**< No manual preference, the role is decided by auto-negotiation */
    MEPA_MANUAL_NEG_REF,          /**< master state */
    MEPA_MANUAL_NEG_CLIENT        /**< slave state */
} mepa_manual_neg_t;

/** \brief preferred Media Mode MDI/MDIX/AUTO */
typedef enum {
    MEPA_MEDIA_MODE_AUTO = 0, /**< AMDIX */
    MEPA_MEDIA_MODE_MDI,      /**< MDI */
    MEPA_MEDIA_MODE_MDIX,     /**< MDIX */
} mepa_media_mode_t;

/** \breif preferred I2C clock ftrequency select */
typedef enum {
    MEPA_I2C_CLK_SEL_0 = 0, /** 100 Khz */
    MEPA_I2C_CLK_SEL_1, /** 200 Khz */
    MEPA_I2C_CLK_SEL_2, /** 800 Khz */
    MEPA_I2C_CLK_SEL_3 /** 4Mhz */
} mepa_i2c_clk_select_t;

/** \brief preferref Force Media AMS Select */
typedef enum {
    MEPA_PHY_MEDIA_FORCE_AMS_SEL_NORMAL = 0, /**< Force AMS Override to Force Selection - Normal */
    MEPA_PHY_MEDIA_FORCE_AMS_SEL_SERDES,     /**< Force AMS Override to Force Selection - SerDes Media */
    MEPA_PHY_MEDIA_FORCE_AMS_SEL_COPPER,     /**< Force AMS Override to Force Selection - Copper Media */
} mepa_phy_media_force_ams_sel_t;

/** \brief 10G Phy operating mode enum type */
typedef enum {
    MEPA_PHY_LAN_MODE,          /**< LAN mode: Single clock (XREFCK=156,25 MHz), no recovered clock output  */
    MEPA_PHY_WAN_MODE,          /**< WAN mode:\n */
    /**< 848X:   Dual clock (XREFCK=156,25 MHz, WREFCK=155,52 MHz), no recovered clock output\n */
    /**< Venice: Single clock (XREFCK), no recovered clock output\n */
    MEPA_PHY_1G_MODE,           /**< 8488:   1G pass-through mode\n */
    /**< Venice: 1G mode, Single clock (XREFCK=156,25 MHz), no recovered clock output */
    MEPA_PHY_LAN_SYNCE_MODE,    /**< LAN SyncE:\n */
    /**< if hl_clk_synth == 1:\n */
    /**< 8488:   Single clock (XREFCK=156,25 MHz), recovered clock output enabled\n */
    /**< Venice: Single clock (XREFCK=156,25 MHz), recovered clock output enabled\n */
    /**< if hl_clk_synth == 0:\n */
    /**< 8488:   Dual clock (XREFCK=156,25 MHz, SREFCK=156,25 MHz), recovered clock output enabled\n */
    /**< Venice: Dual clock (XREFCK=156,25 MHz, SREFCK=156,25 MHz), recovered clock output enabled\n */
    MEPA_PHY_WAN_SYNCE_MODE,    /**< WAN SyncE:\n */
    /**< if hl_clk_synth == 1:\n */
    /**< 8488:   Single clock (WREFCK=155,52 MHz or 622,08 MHz), recovered clock output enabled\n */
    /**< Venice: Single clock (XREFCK=156,25 MHz), recovered clock output enabled\n */
    /**< if hl_clk_synth == 0:\n */
    /**< 8488:   Dual clock (WREFCK=155,52 MHz or 622,08 MHz, SREFCK=155,52 MHz), recovered clock output enabled\n */
    /**< Venice: Dual clock (XREFCK=156,25 MHz, SREFCK=155,52 MHz), recovered clock output enabled\n */
    MEPA_PHY_LAN_MIXED_SYNCE_MODE, /**< 8488:   Channels are in different modes, channel being configured is in LAN\n */
    /**< Venice: Same as VTSS_PHY_LAN_SYNCE_MODE */
    MEPA_PHY_WAN_MIXED_SYNCE_MODE, /**< 8488:   Channels are in different modes, channel being configured is in WAN\n */
    /**< Venice: Same as VTSS_PHY_WAN_SYNCE_MODE */
    MEPA_PHY_REPEATER_MODE,    /**< Malibu: Repeater mode,better jitter performance  */
} phy10g_oper_mode_t;

/** \brief Phy Interface modes */
typedef enum {
    MEPA_PHY_XAUI_XFI,          /**< XAUI  <-> XFI - Interface mode. */
    MEPA_PHY_XGMII_XFI,         /**< XGMII <-> XFI - Interface mode. Only for VSC8486 */
    MEPA_PHY_RXAUI_XFI,         /**< RXAUI <-> XFI - Interface mode. Only for Venice */
    MEPA_PHY_SGMII_LANE_0_XFI,  /**< SGMII <-> XFI - LANE 0. Only for Venice */
    MEPA_PHY_SGMII_LANE_3_XFI,  /**< SGMII <-> XFI - LANE 3. Only for Venice */
    MEPA_PHY_SFI_XFI,           /**< SFI   <-> XFI - Interface mode. Only for Malibu*/
} phy10g_interface_mode_t;

/** \brief 10G and 25G Phy Media type */
typedef enum {
    MEPA_MEDIA_TYPE_SR,               /**< SR,10GBASE-SR or 1000BASE-SX Optical*/
    MEPA_MEDIA_TYPE_SR2,              /**< SR,10GBASE-SR */
    MEPA_MEDIA_TYPE_DAC,              /**< DAC,Direct attach cable 1M */
    MEPA_MEDIA_TYPE_DAC2M,            /**< DAC,Direct attach cable 2M */
    MEPA_MEDIA_TYPE_DAC3M,            /**< DAC,Direct attach cable 3M */
    MEPA_MEDIA_TYPE_ZR,               /**< ZR,10GBASE-ZR */
    MEPA_MEDIA_TYPE_KR,               /**< KR,10GBASE-KR */
    MEPA_MEDIA_TYPE_SR_SC,            /**< SR,10GBASE-SR with software control*/
    MEPA_MEDIA_TYPE_SR2_SC,           /**< SR,10GBASE-SR with software control*/
    MEPA_MEDIA_TYPE_DAC_SC,           /**< DAC,Direct attach cable with software control*/
    MEPA_MEDIA_TYPE_ZR_SC,            /**< ZR,10GBASE-ZR with software control*/
    MEPA_MEDIA_TYPE_ZR2_SC,           /**< ZR,10GBASE-ZR with software control with ld_lev_ini:40*/
    MEPA_MEDIA_TYPE_KR_SC,            /**< KR,10GBASE-KR with software control*/
    MEPA_MEDIA_TYPE_LR,               /**< LR,10GBASE-LR or 1000BASE-LX */
    MEPA_MEDIA_TYPE_ER,               /**< LR,10GBASE-ER or 1000BASE-EX */
    MEPA_MEDIA_TYPE_SFP28_25G_SR,     /**< SR 25GBASE-SR, SFP28 Optical */
    MEPA_MEDIA_TYPE_SFP28_25G_LR,     /**< SR 25GBASE-LR, SFP28 Optical */
    MEPA_MEDIA_TYPE_SFP28_25G_ER,     /**< SR 25GBASE-ER, SFP28 Optical */
    MEPA_MEDIA_TYPE_SFP28_25G_DAC1M,  /**< SFP28 DAC 1M */
    MEPA_MEDIA_TYPE_SFP28_25G_DAC2M,  /**< SFP28 DAC 2M */
    MEPA_MEDIA_TYPE_1000BASE_T,       /**< 1000BASE-T SGMIII */
    MEPA_MEDIA_TYPE_NONE,             /**< None          */
} phy_media_t;

/** \brief PHY Channel ID */
typedef enum {
    MEPA_CHANNELID_NONE,    /**< None */
    MEPA_CHANNELID_0,       /**<Channel 0 */
    MEPA_CHANNELID_1,       /**<Channel 1 */
    MEPA_CHANNELID_2,       /**<Channel 2 */
    MEPA_CHANNELID_3,       /**<Channel 3 */
} mepa_phy_channel_id_t;

/** \brief 10G Phy Polarity inversion */
typedef struct {
    mepa_bool_t line_rx; /**< Line side Receive path*/
    mepa_bool_t line_tx; /**< Line side Transmit path*/
    mepa_bool_t host_rx; /**< Host side Receive path*/
    mepa_bool_t host_tx; /**< Host side Transmit path*/
} phy_polarity_inv_t;

typedef struct {
    phy10g_oper_mode_t oper_mode;
    phy10g_interface_mode_t interface_mode;
    mepa_phy_channel_id_t channel_id;
    phy_media_t    h_media;
    phy_media_t    l_media;
    mepa_bool_t    channel_high_to_low; /* If Channel id decreasing order w.r.t port number increasing set this to one */
    mepa_bool_t    xfi_pol_invert;      /* Selects polarity to the TX XFI data. 1:Invert 0:Normal */
    mepa_bool_t    xaui_lane_flip;      /* Swaps XAUI Lane 0 <--> 3 and 1 <--> 2 for both RX/TX for Venice PHY family */
    phy_polarity_inv_t polarity;    /* polarity inversion configuration */
    mepa_bool_t    hl_clk_synth;        /* 0: Free running clock  1: Hitless clock   */
    mepa_bool_t    is_host_wan;         /* HOST WAN/LAN Selection for SerDes config */
    mepa_bool_t    lref_for_host;          /* Clock source selection HREF or LREF on HOST side*/
    mepa_bool_t    h_clk_src_is_high_amp;  /* Host H_PLL5G Amplitude selection HIGH or LOW     */
    mepa_bool_t    l_clk_src_is_high_amp;  /* Line L_PLL5G Amplitude selection HIGH or LOW     */
} phy10g_conf_t;

/** \brief Represent the configs for 25g PHY */

typedef struct {
    mepa_phy_channel_id_t           channel_id;            /* PHY Channel Number */
    phy_media_t                     line_media;            /* Media Type connected to LINE side */
    phy_media_t                     host_media;            /* Media Type connected to HOST side */
    phy_polarity_inv_t              polarity;              /* Serdes Polarity Inversion configuration */
    mepa_bool_t                     kr_train_enable;       /* Enable Clause 73 KR Training */
    mepa_bool_t                     base_r_10gfec;         /* Enable Base-R FEC at 10G Speed */
    mepa_bool_t                     base_r_25gfec;         /* Enabled Base-R FEC at 25G Speed */
    mepa_bool_t                     rs_fec_25g;            /* Enable RSFEC */
    mepa_bool_t                     np_base_r_fec;         /* Advertise Next-Page R FEC in Clause 73*/
    mepa_bool_t                     np_rs_fec;             /* Advertise Next-Page RS FEC in Clause73*/
    mepa_bool_t                     fw_resolve;            /* Enable firmware resolve in Clause73*/
} phy25g_conf_t;


/** \brief Represents the configuration that is applied to PHY. */
typedef struct {
    mepa_port_speed_t               speed;               /**< Forced port speed */
    mepa_bool_t                     fdx;                 /**< Forced duplex mode */
    mepa_bool_t                     flow_control;        /**< Flow control (Standard 802.3x) */
    uint32_t                        adv_dis;             /**< Auto neg advertisement disable */
    mepa_port_admin_state_t         admin;               /**< Admin state */
    mepa_aneg_adv_t                 aneg;                /**< Auto-negitiation advertisement */
    mepa_bool_t                     mac_if_aneg_ena;     /**< Enable auto-negotiation on host mac interface */
    mepa_manual_neg_t               man_neg;             /**< manual master/slave control, see mepa_manual_neg_t */
    mepa_media_mode_t               mdi_mode;            /**< Preferred media mode */
    mepa_phy_media_force_ams_sel_t  force_ams_mode_sel;  /**< Force AMS Media Select */
    mepa_cl37_conf_t                cl37_conf;           /**< Clause 37 Configuration for 1000BASE-X for supported PHYs */
    phy10g_conf_t                   conf_10g;
    phy25g_conf_t                   conf_25g;            /**< 25G PHY config structure */
} mepa_conf_t;

/** \brief  MEPA event mask */
typedef uint32_t mepa_event_t;


/* mepa_rc error codes */
#define MEPA_RC_OK                                 MESA_RC_OK
#define MEPA_RC_ERROR                              MESA_RC_ERROR
#define MEPA_RC_INV_STATE                          MESA_RC_INV_STATE
#define MEPA_RC_INCOMPLETE                         MESA_RC_INCOMPLETE
#define MEPA_RC_NOT_IMPLEMENTED                    MESA_RC_NOT_IMPLEMENTED
#define MEPA_RC_ERR_PARM                           MESA_RC_ERR_PARM
#define MEPA_RC_ERR_NO_RES                         MESA_RC_ERR_NO_RES
#define MEPA_RC_ERR_KR_CONF_NOT_SUPPORTED          MESA_RC_ERR_KR_CONF_NOT_SUPPORTED
#define MEPA_RC_ERR_KR_CONF_INVALID_PARAMETER      MESA_RC_ERR_KR_CONF_INVALID_PARAMETER

#define MEPA_RC_ERR_MACSEC_INVALID_SCI_MACADDR     MESA_RC_ERR_MACSEC_INVALID_SCI_MACADDR
#define MEPA_RC_ERR_MACSEC_NOT_ENABLED             MESA_RC_ERR_MACSEC_NOT_ENABLED
#define MEPA_RC_ERR_MACSEC_SECY_ALREADY_IN_USE     MESA_RC_ERR_MACSEC_SECY_ALREADY_IN_USE
#define MEPA_RC_ERR_MACSEC_NO_SECY_FOUND           MESA_RC_ERR_MACSEC_NO_SECY_FOUND
#define MEPA_RC_ERR_MACSEC_NO_SECY_VACANCY         MESA_RC_ERR_MACSEC_NO_SECY_VACANCY
#define MEPA_RC_ERR_MACSEC_INVALID_VALIDATE_FRM    MESA_RC_ERR_MACSEC_INVALID_VALIDATE_FRM
#define MEPA_RC_ERR_MACSEC_COULD_NOT_PRG_SA_MATCH  MESA_RC_ERR_MACSEC_COULD_NOT_PRG_SA_MATCH
#define MEPA_RC_ERR_MACSEC_COULD_NOT_PRG_SA_FLOW   MESA_RC_ERR_MACSEC_COULD_NOT_PRG_SA_FLOW
#define MEPA_RC_ERR_MACSEC_COULD_NOT_ENA_SA        MESA_RC_ERR_MACSEC_COULD_NOT_ENA_SA
#define MEPA_RC_ERR_MACSEC_COULD_NOT_SET_SA        MESA_RC_ERR_MACSEC_COULD_NOT_SET_SA
#define MEPA_RC_ERR_MACSEC_INVALID_BYPASS_HDR_LEN  MESA_RC_ERR_MACSEC_INVALID_BYPASS_HDR_LEN
#define MEPA_RC_ERR_MACSEC_SC_NOT_FOUND            MESA_RC_ERR_MACSEC_SC_NOT_FOUND
#define MEPA_RC_ERR_MACSEC_NO_CTRL_FRM_MATCH       MESA_RC_ERR_MACSEC_NO_CTRL_FRM_MATCH
#define MEPA_RC_ERR_MACSEC_COULD_NOT_SET_PATTERN   MESA_RC_ERR_MACSEC_COULD_NOT_SET_PATTERN
#define MEPA_RC_ERR_MACSEC_TIMEOUT_ISSUE           MESA_RC_ERR_MACSEC_TIMEOUT_ISSUE
#define MEPA_RC_ERR_MACSEC_COULD_NOT_EMPTY_EGRESS  MESA_RC_ERR_MACSEC_COULD_NOT_EMPTY_EGRESS
#define MEPA_RC_ERR_MACSEC_AN_NOT_CREATED          MESA_RC_ERR_MACSEC_AN_NOT_CREATED
#define MEPA_RC_ERR_MACSEC_COULD_NOT_EMPTY_INGRESS MESA_RC_ERR_MACSEC_COULD_NOT_EMPTY_INGRESS
#define MEPA_RC_ERR_MACSEC_TX_SC_NOT_EXIST         MESA_RC_ERR_MACSEC_TX_SC_NOT_EXIST
#define MEPA_RC_ERR_MACSEC_COULD_NOT_DISABLE_SA    MESA_RC_ERR_MACSEC_COULD_NOT_DISABLE_SA
#define MEPA_RC_ERR_MACSEC_COULD_NOT_DEL_RX_SA     MESA_RC_ERR_MACSEC_COULD_NOT_DEL_RX_SA
#define MEPA_RC_ERR_MACSEC_COULD_NOT_DEL_TX_SA     MESA_RC_ERR_MACSEC_COULD_NOT_DEL_TX_SA
#define MEPA_RC_ERR_MACSEC_PATTERN_NOT_SET         MESA_RC_ERR_MACSEC_PATTERN_NOT_SET
#define MEPA_RC_ERR_MACSEC_HW_RESOURCE_EXHUSTED    MESA_RC_ERR_MACSEC_HW_RESOURCE_EXHUSTED
#define MEPA_RC_ERR_MACSEC_SCI_ALREADY_EXISTS      MESA_RC_ERR_MACSEC_SCI_ALREADY_EXISTS
#define MEPA_RC_ERR_MACSEC_SC_RESOURCE_NOT_FOUND   MESA_RC_ERR_MACSEC_SC_RESOURCE_NOT_FOUND
#define MEPA_RC_ERR_MACSEC_RX_AN_ALREADY_IN_USE    MESA_RC_ERR_MACSEC_RX_AN_ALREADY_IN_USE
#define MEPA_RC_ERR_MACSEC_EMPTY_RECORD            MESA_RC_ERR_MACSEC_EMPTY_RECORD
#define MEPA_RC_ERR_MACSEC_COULD_NOT_PRG_XFORM     MESA_RC_ERR_MACSEC_COULD_NOT_PRG_XFORM
#define MEPA_RC_ERR_MACSEC_COULD_NOT_TOGGLE_SA     MESA_RC_ERR_MACSEC_COULD_NOT_TOGGLE_SA
#define MEPA_RC_ERR_MACSEC_TX_AN_ALREADY_IN_USE    MESA_RC_ERR_MACSEC_TX_AN_ALREADY_IN_USE
#define MEPA_RC_ERR_MACSEC_ALL_AVAILABLE_SA_IN_USE MESA_RC_ERR_MACSEC_ALL_AVAILABLE_SA_IN_USE
#define MEPA_RC_ERR_MACSEC_MATCH_DISABLE           MESA_RC_ERR_MACSEC_MATCH_DISABLE
#define MEPA_RC_ERR_MACSEC_ALL_CP_RULES_IN_USE     MESA_RC_ERR_MACSEC_ALL_CP_RULES_IN_USE
#define MEPA_RC_ERR_MACSEC_PATTERN_PRIO_NOT_VALID  MESA_RC_ERR_MACSEC_PATTERN_PRIO_NOT_VALID
#define MEPA_RC_ERR_MACSEC_BUFFER_TOO_SMALL        MESA_RC_ERR_MACSEC_BUFFER_TOO_SMALL
#define MEPA_RC_ERR_MACSEC_FRAME_TOO_LONG          MESA_RC_ERR_MACSEC_FRAME_TOO_LONG
#define MEPA_RC_ERR_MACSEC_FRAME_TRUNCATED         MESA_RC_ERR_MACSEC_FRAME_TRUNCATED
#define MEPA_RC_ERR_MACSEC_PHY_POWERED_DOWN        MESA_RC_ERR_MACSEC_PHY_POWERED_DOWN
#define MEPA_RC_ERR_MACSEC_PHY_NOT_MACSEC_CAPABLE  MESA_RC_ERR_MACSEC_PHY_NOT_MACSEC_CAPABLE
#define MEPA_RC_ERR_MACSEC_AN_NOT_EXIST            MESA_RC_ERR_MACSEC_AN_NOT_EXIST
#define MEPA_RC_ERR_MACSEC_NO_PATTERN_CFG          MESA_RC_ERR_MACSEC_NO_PATTERN_CFG
#define MEPA_RC_ERR_MACSEC_MAX_MTU                 MESA_RC_ERR_MACSEC_MAX_MTU
#define MEPA_RC_ERR_MACSEC_UNEXPECT_CP_MODE        MESA_RC_ERR_MACSEC_UNEXPECT_CP_MODE
#define MEPA_RC_ERR_MACSEC_COULD_NOT_DISABLE_AN    MESA_RC_ERR_MACSEC_COULD_NOT_DISABLE_AN
#define MEPA_RC_ERR_MACSEC_RULE_OUT_OF_RANGE       MESA_RC_ERR_MACSEC_RULE_OUT_OF_RANGE
#define MEPA_RC_ERR_MACSEC_RULE_NOT_EXIST          MESA_RC_ERR_MACSEC_RULE_NOT_EXIST
#define MEPA_RC_ERR_MACSEC_CSR_READ                MESA_RC_ERR_MACSEC_CSR_READ
#define MEPA_RC_ERR_MACSEC_CSR_WRITE               MESA_RC_ERR_MACSEC_CSR_WRITE

#define MEPA_RC_ERR_TS_ENG_MAP                 (-201) /**< Input flow index could not be converted to appropriate Engine id */
#define MEPA_RC_ERR_TS_ENG_INIT                (-202) /**< Engine init configuration error */
#define MEPA_RC_ERR_TS_ENG_ENCAP_OVERWRITE     (-203) /**< Engine already has encapsulation configured on it. */
#define MEPA_RC_ERR_TS_ENG_INVALID_CLOCK       (-204) /**< Invalid clock id for engine which contains the flow. */
#define MEPA_RC_ERR_TS_INVALID_ENCAP           (-205) /**< Invalid encapsulation id */
#define MEPA_RC_ERR_TS_ENG_COMM_OVERWRITE      (-206) /**< Engine common configuration options cannot be overwritten. */
#define MEPA_RC_ERR_TS_FLOW_CONF               (-207) /**< Error in setting underlying engine's flow configuration */
#define MEPA_RC_ERR_TS_ACTION_IN_USE           (-208) /**< Action in use by other port sharing the engine */
#define MEPA_RC_ERR_TS_ACTION_GET_FAIL         (-209) /**< Failed to get the action information */
#define MEPA_RC_ERR_TS_FLOW_GET_FAIL           (-210) /**< Error in obtaining underlying engine's flow configuration */
#define MEPA_RC_ERR_TS_ENG_CLR                 (-211) /**< Error in clearing the engine configuration */

typedef enum {
    MEPA_TRACE_LVL_RACKET  = 1,
    MEPA_TRACE_LVL_NOISE   = 2,
    MEPA_TRACE_LVL_DEBUG   = 4,
    MEPA_TRACE_LVL_INFO    = 6,
    MEPA_TRACE_LVL_WARNING = 8,
    MEPA_TRACE_LVL_ERROR   = 9,
    MEPA_TRACE_LVL_NONE    = 10,
} mepa_trace_level_t;

/** \brief GPIO modes */
typedef enum {
    MEPA_GPIO_MODE_NONE = 0,
    MEPA_GPIO_MODE_IN,
    MEPA_GPIO_MODE_OUT,
    MEPA_GPIO_MODE_ALT,
    MEPA_GPIO_MODE_LED_LINK_ACTIVITY,
    MEPA_GPIO_MODE_LED_LINK1000_ACTIVITY,
    MEPA_GPIO_MODE_LED_LINK100_ACTIVITY,
    MEPA_GPIO_MODE_LED_LINK10_ACTIVITY,
    MEPA_GPIO_MODE_LED_LINK100_1000_ACTIVITY,
    MEPA_GPIO_MODE_LED_LINK10_1000_ACTIVITY,
    MEPA_GPIO_MODE_LED_LINK10_100_ACTIVITY,
    MEPA_GPIO_MODE_LED_LINK100BASE_FX_1000BASE_X_ACTIVITY,
    MEPA_GPIO_MODE_LED_DUPLEX_COLLISION,
    MEPA_GPIO_MODE_LED_COLLISION,
    MEPA_GPIO_MODE_LED_ACTIVITY,
    MEPA_GPIO_MODE_LED_BASE100_FX_1000BASE_X_FIBER_ACTIVITY,
    MEPA_GPIO_MODE_LED_AUTONEGOTIATION_FAULT,
    MEPA_GPIO_MODE_LED_LINK1000BASE_X_ACTIVITY,
    MEPA_GPIO_MODE_LED_LINK100BASE_FX_ACTIVITY,
    MEPA_GPIO_MODE_LED_BASE1000_ACTIVITY,
    MEPA_GPIO_MODE_LED_BASE100_FX_ACTIVITY,
    MEPA_GPIO_MODE_LED_FORCE_LED_OFF,
    MEPA_GPIO_MODE_LED_FORCE_LED_ON,
    MEPA_GPIO_MODE_LED_FAST_LINK_FAIL,
    MEPA_GPIO_MODE_LED_LINK_TX,
    MEPA_GPIO_MODE_LED_LINK_RX,
    MEPA_GPIO_MODE_LED_LINK_FAULT,
    MEPA_GPIO_MODE_LED_LINK_NO_ACT_ANY_SPEED,
    MEPA_GPIO_MODE_LED_LOCAL_RXER_STATUS,
    MEPA_GPIO_MODE_LED_REMOTE_RXER_STATUS,
    MEPA_GPIO_MODE_LED_NEGOTIATED_SPEED,
    MEPA_GPIO_MODE_LED_MASTER_SLAVE_MODE,
    MEPA_GPIO_MODE_LED_PCS_TX_ERR_STATUS,
    MEPA_GPIO_MODE_LED_PCS_RX_ERR_STATUS,
    MEPA_GPIO_MODE_LED_PCS_TX_ACTIVITY,
    MEPA_GPIO_MODE_LED_PCS_RX_ACTIVITY,
    MEPA_GPIO_MODE_LED_WAKE_ON_LAN,
    MEPA_GPIO_MODE_LED_DISABLE_EXTENDED,
    MEPA_GPIO_MODE_RCVRD_CLK_OUT1,
    MEPA_GPIO_MODE_RCVRD_CLK_OUT2,
    MEPA_GPIO_MODE_PTP_REF_CLK,
    MEPA_GPIO_MODE_PTP_REF_ADJ,
    MEPA_GPIO_MODE_PUSH_PULL,
    MEPA_GPIO_MODE_OPEN_SOURCE,
    MEPA_GPIO_MODE_OPEN_DRAIN,
    MEPA_GPIO_MODE_ACTIVE_LOW,
    MEPA_GPIO_MODE_ACTIVE_HIGH,
} mepa_gpio_mode_t;

/** \brief Led id */
typedef enum {
    MEPA_LED0 = 0,
    MEPA_LED1,
    MEPA_LED2,
    MEPA_LED3
} mepa_led_num_t;

/** \breif FEFI mode Select */
typedef enum {
    MEPA_100FX_FEFI_NORMAL = 0,
    MEPA_100FX_FEFI_FORCE_SUPPRESS = 2,
    MEPA_100FX_FEFI_FORCE_ENABLE = 3,
} mepa_fefi_mode_t;

/** \breif EEE modes */
typedef enum {
    MEPA_EEE_DISABLE,
    MEPA_EEE_ENABLE,
    MEPA_EEE_REG_UPDATE,
} mepa_eee_mode_t;

/** \breif EEE configurations */
typedef struct {
    mepa_eee_mode_t eee_mode;
    mepa_bool_t     eee_ena_phy;
} mepa_phy_eee_conf_t;

/** Brief GPIO interrupt source */

typedef enum {
    MEPA_GPIO_INTR_NONE = 0,
    MEPA_GPIO_INTR_0,
    MEPA_GPIO_INTR_1,
} mepa_gpio_intrpt_t;

/** \brief Additional GPIO data used while setting gpio mode */
typedef struct {
    uint8_t gpio_no;
    mepa_led_num_t led_num;
    mepa_gpio_mode_t mode;
    mepa_bool_t pp_enable;   /* Push Pull enable */
    mepa_gpio_intrpt_t gpio_intrpt; /* GPIO AGGR interrupt source */
    mepa_bool_t alt_inv;     /* Invert the alternate function output (MEPA_GPIO_MODE_ALT) */
} mepa_gpio_conf_t;

/** \brief SOF Preemption mode */
typedef enum {
    MEPA_PREEMPTION_NORMAL_SFD = 0,
    MEPA_PREEMPTION_SMD_E,
    MEPA_PREEMPTION_SMD_EXCEPT_CONTINUOUS,
    MEPA_PREEMPTION_SMD_ALL,
} mepa_preemption_mode_t;

/** \brief SOF data */
typedef struct {
    uint8_t sof_no;
    mepa_bool_t ingress;
    mepa_preemption_mode_t sof_preemption_mode;
} mepa_start_of_frame_conf_t;

/* =========================================================================
 *  If any new enum value needs to be added, always add it at the bottom.
 *  Do NOT insert new values in between existing enums to preserve binary compatibility.
 * ========================================================================= */

#define MEPA_LOOPBACK_FAR_END                   0x00000001
#define MEPA_LOOPBACK_NEAR_END                  0x00000002
#define MEPA_LOOPBACK_CONNECTOR_END             0x00000004
#define MEPA_LOOPBACK_MAC_SERDES_INPUT_ENA      0x00000008
#define MEPA_LOOPBACK_MAC_SERDES_FACILITY_ENA   0x00000010
#define MEPA_LOOPBACK_MAC_SERDES_EQUIP_ENA      0x00000020
#define MEPA_LOOPBACK_MEDIA_SERDES_INPUT_ENA    0x00000040
#define MEPA_LOOPBACK_MEDIA_SERDES_FACILITY_ENA 0x00000080
#define MEPA_LOOPBACK_MEDIA_SERDES_EQUIP_ENA    0x00000100
#define MEPA_LOOPBACK_QSGMII_PCS_TBI_ENA        0x00000200
#define MEPA_LOOPBACK_QSGMII_PCS_GMII_ENA       0x00000400
#define MEPA_LOOPBACK_QSGMII_SERDES_ENA         0x00000800

/**< Loopback types */
typedef struct {
    mepa_bool_t far_end_ena;    /**< far end loopback where traffic is looped back towards link partner from pcs. */
    mepa_bool_t near_end_ena;   /**< Near end loopback where traffic is looped back towards Mac from pcs. */
    mepa_bool_t connector_ena;  /**< connector loopback where traffic is looped back towards Mac uing external connector. */
    mepa_bool_t mac_serdes_input_ena;   /**< Mac side serdes input loopback where traffic is looped towards link partner. */
    mepa_bool_t mac_serdes_facility_ena;/**< Mac side serdes facility loopback where traffic is looped towards link partner. */
    mepa_bool_t mac_serdes_equip_ena;   /**< Mac side serdes equipment loopback where traffic is looped towards Mac. */
    mepa_bool_t media_serdes_input_ena; /**< Media side serdes input loopback where traffic is looped towards Mac. */
    mepa_bool_t media_serdes_facility_ena; /**< Media side serdes facility loopback where traffic is looped towards link partner. */
    mepa_bool_t media_serdes_equip_ena; /**< Media side serdes equipment loopback where traffic is looped back towards link partner. */
    mepa_bool_t qsgmii_pcs_tbi_ena;  /**< QSGMII/SGMII tbi loopback where traffic is looped towards link partner from QSGMII/SGMII pcs. */
    mepa_bool_t qsgmii_pcs_gmii_ena; /**< QSGMII/SGMII gmi loopback where traffic is looped towards Mac from QSGMII/SGMII pcs. */
    mepa_bool_t qsgmii_serdes_ena;   /**< QSGMII/SGMII serdes loopback where traffic is looped towards link partner from QSGMII/SGMII serdes. This would affect all the 4 ports of PHY. */
} mepa_loopback_t;

/* =========================================================================
 *  If any new enum value needs to be added, always add it at the bottom.
 *  Do NOT insert new values in between existing enums to preserve binary compatibility.
 * ========================================================================= */

/** \brief phy clock source */
typedef enum {
    MEPA_SYNCE_CLOCK_SRC_DISABLED,
    MEPA_SYNCE_CLOCK_SRC_SERDES_MEDIA,
    MEPA_SYNCE_CLOCK_SRC_COPPER_MEDIA,
    MEPA_SYNCE_CLOCK_SRC_CLOCK_IN_1,
    MEPA_SYNCE_CLOCK_SRC_CLOCK_IN_2,
    MEPA_SYNCE_CLOCK_SRC_LINE0,
    MEPA_SYNCE_CLOCK_SRC_LINE1,
    MEPA_SYNCE_CLOCK_SRC_LINE2,
    MEPA_SYNCE_CLOCK_SRC_LINE3,
    MEPA_SYNCE_CLOCK_SRC_HOST0,
    MEPA_SYNCE_CLOCK_SRC_HOST1,
    MEPA_SYNCE_CLOCK_SRC_HOST2,
    MEPA_SYNCE_CLOCK_SRC_HOST3,
    MEPA_SYNCE_CLOCK_SRC_SREFCLK,
    MEPA_SYNCE_CLOCK_SRC_PTP_LTC,
} mepa_synce_clock_src_t;

/** \brief synce recovered clock */
typedef enum {
    MEPA_SYNCE_CLOCK_DST_1 = 0,
    MEPA_SYNCE_CLOCK_DST_2,
    MEPA_SYNCE_CLOCK_DST_3,
    MEPA_SYNCE_CLOCK_DST_4,
    MEPA_SYNCE_CLOCK_DST_SCKOUT,
    MEPA_SYNCE_CLOCK_DST_NONE,
    MEPA_SYNCE_CLOCK_DST_MAX,
} mepa_synce_clock_dst_t;

/** \brief recovered clock frequencies */
/* =========================================================================
 *  If any new enum value needs to be added, always add it at the bottom.
 *  Do NOT insert new values in between existing enums to preserve binary compatibility.
 * ========================================================================= */

/** \brief recovered clock frequencies */
typedef enum {
    MEPA_FREQ_25M,            /**< 25 MHz     recovered clock */
    MEPA_FREQ_31_25M,         /**< 31.25 MHz  recovered clock */
    MEPA_FREQ_62_5M,          /**< 62.5 MHz   recovered clock */
    MEPA_FREQ_125M,           /**< 125 MHz    recovered clock */
    MEPA_FREQ_155_52M,        /**< 155.52 MHz recovered clock */
    MEPA_FREQ_156_25M,        /**< 156.25 MHz recovered clock */
    MEPA_FREQ_161_13M,        /**< 161.13 MHz recovered clock */
    MEPA_FREQ_311_04M,        /**< 311.04 MHz recovered clock */
    MEPA_FREQ_322_27M,        /**< 322.27 MHz recovered clock */
    MEPA_FREQ_75M,            /**< 75 MHz     recovered clock */
    MEPA_FREQ_37_50M,         /**< 37.50 MHz  recovered clock */
    MEPA_FREQ_79_58M,         /**< 79.58 MHz  recovered clock */
    MEPA_FREQ_39_79M,         /**< 39.79 MHz  recovered clock */
    MEPA_FREQ_15_62M,         /**< 15.62 MHz  recovered clock */
    MEPA_FREQ_128_90M,        /**< 128.90 MHz recovered clock */
    MEPA_FREQ_64_45M,         /**< 64.45 MHz  recovered clock */
    MEPA_FREQ_32_22M,         /**< 32.22 MHz  recovered clock */
    MEPA_FREQ_80_56M,         /**< 80.56 MHz  recovered clock */
    // Add new frequencies here, at the bottom only!
} mepa_freq_t;

/* =========================================================================
 *  If any new enum value needs to be added, always add it at the bottom.
 *  Do NOT insert new values in between existing enums to preserve binary compatibility.
 * ========================================================================= */
/** \brief recovered clock squelch sources */
typedef enum {
    MEPA_SYNCE_NO_SQUELCH = 0,         /**< No squelch */
    MEPA_SYNCE_SQUELCH_LINK_LINE0,     /**< Link status squelch for LINE0 */
    MEPA_SYNCE_SQUELCH_LINK_LINE1,     /**< Link status squelch for LINE1 */
    MEPA_SYNCE_SQUELCH_LINK_LINE2,     /**< Link status squelch for LINE2 */
    MEPA_SYNCE_SQUELCH_LINK_LINE3,     /**< Link status squelch for LINE3 */
    MEPA_SYNCE_SQUELCH_LINK_HOST0,     /**< Link status squelch for HOST0 */
    MEPA_SYNCE_SQUELCH_LINK_HOST1,     /**< Link status squelch for HOST1 */
    MEPA_SYNCE_SQUELCH_LINK_HOST2,     /**< Link status squelch for HOST2 */
    MEPA_SYNCE_SQUELCH_LINK_HOST3,     /**< Link status squelch for HOST3 */
    MEPA_SYNCE_SQUELCH_LOS_LINE0,      /**< LOS squelch for LINE0 */
    MEPA_SYNCE_SQUELCH_LOS_LINE1,      /**< LOS squelch for LINE1 */
    MEPA_SYNCE_SQUELCH_LOS_LINE2,      /**< LOS squelch for LINE2 */
    MEPA_SYNCE_SQUELCH_LOS_LINE3,      /**< LOS squelch for LINE3 */
    MEPA_SYNCE_SQUELCH_LOS_HOST0,      /**< LOS squelch for HOST0 */
    MEPA_SYNCE_SQUELCH_LOS_HOST1,      /**< LOS squelch for HOST1 */
    MEPA_SYNCE_SQUELCH_LOS_HOST2,      /**< LOS squelch for HOST2 */
    MEPA_SYNCE_SQUELCH_LOS_HOST3,      /**< LOS squelch for HOST3 */
    // Add new squelch sources here, at the bottom only!
} mepa_squelch_src_t;


typedef struct {
    mepa_squelch_src_t          squelch_src;
    mepa_bool_t                 squelch_inv;
} mepa_rcvrd_clock_squelch_t;	

/** \brief Synce recovered clock configuration */
typedef struct {
    mepa_synce_clock_src_t      src; /**< source type */
    mepa_synce_clock_dst_t      dst; /**< recovered clock number */
    mepa_freq_t                 freq;/**< recovered clock frequency */
    mepa_rcvrd_clock_squelch_t  squelch;
} mepa_synce_clock_conf_t;

/** \brief mepa trace groups */
typedef enum {
    MEPA_TRACE_GRP_GEN,    /**< PHY general features */
    MEPA_TRACE_GRP_TS,     /**< Timestamp Api */
    MEPA_TRACE_GRP_MACSEC, /**< MACsec API */
} mepa_trace_group_t;

typedef struct {
    mepa_trace_group_t  group;
    mepa_trace_level_t  level;
    const char         *location;
    uint32_t            line;
    const char         *file;
    const char         *format;
} mepa_trace_data_t;

/** \brief lock structure */
typedef struct {
    const char *function;  /**< function name */
    const char *file;      /**< file name */
    int        line;       /**< line number */
} mepa_lock_t;

/** \brief PHY type. Do NOT extend this anymore, this is kept for backwards
 *         compatibility. If more capabilities are needed, extend the mepa_cap_t
 *         with the new capabilites which is used with the function
 *         mepa_capability */
typedef enum {
    MEPA_CAP_SPEED_MASK_1G = 0x1,  /**< PHY supports maximum speed of 1G. */
    MEPA_CAP_SPEED_MASK_2G5 = 0x2,/**< PHY supports maximum speed of 2G5. */
    MEPA_CAP_SPEED_MASK_10G = 0x4, /**< PHY supports maximum speed of 10G. */
    MEPA_CAP_SPEED_MASK_25G = 0x8, /**< PHY supports maximum speed of 25G. */
    MEPA_CAP_TS_MASK_GEN_1 = 0x10,  /**< PHY supports timestamping capability of GEN-1 devices such as vsc8574. */
    MEPA_CAP_TS_MASK_GEN_2 = 0x20,  /**< PHY supports timestamping capability of GEN-2 devices such as vsc8584, vsc8490. */
    MEPA_CAP_TS_MASK_GEN_3 = 0x40, /**< PHY supports timestamping capability of GEN-3 devices such as Lan8814. */
    MEPA_CAP_TS_MASK_NONE  = 0x80, /**< PHY does not support timestamping capability. */
} mepa_phy_cap_t;

/** \brief phy info
 *  vsc-phy note: In VSC-phys such as vsc8574, base port and alternate port pairs like {0,2} and {1,3} share the same 1588 engine. Suppose {0,2} is the timestamping po     rt pair.
 *  Port '0' is the base port and Port '2' is the alternate port. */
typedef struct {
    uint16_t             part_number;     /**< Part number */
    uint16_t             revision;        /**< Chip revision. */
    mepa_phy_cap_t       cap;             /**< PHY capability 1G or 10G phy. */
    mepa_port_no_t       ts_base_port;    /**< Timestamping base port number. VSC-phys like vsc8574 have 2 different timestamping base ports 0 and 1 in a phy. See note above. */
    void                *ts_base;         /**< Timestamping base port */

    const char          *manufactor_name; /**< Manufactor name */
    const char          *model_name;      /**< Model name */
    const char          *firmware_rev;    /**< Firmware revision */
    char                 serial_number[16];  /**< Serial number */
} mepa_phy_info_t;

/** \brief Debug layer */
typedef enum {
    MEPA_DEBUG_LAYER_ALL, /**< All layers */
    MEPA_DEBUG_LAYER_AIL, /**< Application Interface Layer */
    MEPA_DEBUG_LAYER_CIL  /**< Chip Interface Layer */
} mepa_debug_layer_t;

/** \brief Debug function group */
typedef enum {
    MEPA_DEBUG_GROUP_ALL,        /**< All groups */
    MEPA_DEBUG_GROUP_PHY,        /**< PHY */
    MEPA_DEBUG_GROUP_PHY_TS,     /**< PHY_TS: PHY TimeStamping */
    MEPA_DEBUG_GROUP_MACSEC,     /**< 802.1AE MacSec */

    /* New groups are added above this line */
    MEPA_DEBUG_GROUP_COUNT      /**< Number of groups */
} mepa_debug_group_t;

/** \brief Debug information structure */
typedef struct {
    mepa_debug_layer_t layer;       /**< Layer */
    mepa_debug_group_t group;       /**< Function group */
    mepa_bool_t        full;        /**< Full information dump */
    mepa_bool_t        clear;       /**< Clear counters */
    mepa_bool_t        vml_format;  /**< VML format register dump */
} mepa_debug_info_t;

/** \brief self-test information structure */
typedef struct {
    mepa_port_speed_t   speed;
    mepa_media_mode_t   mdi;
    uint32_t        frames;
    uint32_t        good_cnt;
    uint32_t        err_cnt;
} mepa_selftest_info_t;

/** \brief PRBS information */
typedef enum {
    MEPA_PHY_DIRECTION_HOST, /**< To configure HOST PRBS */
    MEPA_PHY_DIRECTION_LINE, /**< To configure LINE PRBS */
    MEPA_PHY_DIRECTION_CNT,  /**< ENUM Count             */
} mepa_phy_prbs_direction_t;

/** \brief PRBS information */
typedef enum {
    MEPA_PHY_PRBS_TYPE_SERDES, /**< Configure SERDES prbs */
    MEPA_PHY_PRBS_TYPE_PCS,    /**< Configure PCS prbs    */
    MEPA_PHY_PRBS_TYPE_CNT,    /**< ENUM Count            */
} mepa_phy_prbs_type_t;

/** \brief PRBS mode */
typedef enum {
    MEPA_PRBS7,                       /**< PRBS mode 7 */
    MEPA_PRBS9,                       /**< PRBS mode 9 */
    MEPA_PRBS11,                      /**< PRBS mode 9 */
    MEPA_PRBS15,                      /**< PRBS mode 15 */
    MEPA_PRBS23,                      /**< PRBS mode 15 */
    MEPA_PRBS31,                      /**< PRBS mode 31 */
    MEPA_CLOCK_PATTERN,               /**< PRBS Clock pattern */
    MEPA_USER_DEFINED_PATTERN,        /**< PRBS User Defined pattern */
    MEPA_PCS_SQAURE_PATTERN,          /**< PCS PRBS Square pattern */
    MEPA_PCS_LOCAL_FAULT_SEQ,         /**< PCS Local Fault Sequence */
    MEPA_PCS_ZERO_SEQ,                /**< PCS ZERO Sequence */
    MEPA_PCS_SCRAMBLED_TEST_PATTERN,  /**< PCS Scarmbled Test Pattaern */
} mepa_prbs_pattern_t;


/** \brief PRBS clock */
typedef enum {
    MEPA_PRBS_CLK25_MHZ, /**< Clock 25MHz */
    MEPA_PRBS_CLK125_MHZ,/**< Clock 125MHz */
} mepa_prbs_clock_t;

/** \brief PRBS Loopback */
typedef enum {
    MEPA_PRBS_INTERNAL_LOOPBACK, /**< Internal loopback for PRBS */
    MEPA_PRBS_EXTERNAL_LOOPBACK, /**< External loopback for PRBS */
} mepa_prbs_loopback_t;

/** \brief PRBS Information */
typedef struct {
    mepa_bool_t            enable;            /**< Enabling PRBS */
    mepa_prbs_pattern_t    prbsn_sel;         /**< PRBS mode selection */
    mepa_prbs_clock_t      clk;               /**< Clock selection */
    mepa_prbs_loopback_t   loopback;          /**< Loopback selection */
    uint8_t                user_pattern[8];
} mepa_phy_prbs_generator_conf_t;

/** \brief PRBS analyzer/monitor configuration and status */
typedef struct {
    mepa_prbs_pattern_t         prbsn_sel; /**< PRBS mode selection */
    mepa_phy_prbs_type_t        prbs_type;      /**< PRBS Type Serdes or PCS */
    mepa_phy_prbs_direction_t   prbs_direction; /**< PRBS Direction HOST or LINE */

    uint32_t no_of_errors;          /**< Error Generation */

    /**
     * Enable or disable the prbs monitor
     */
    mepa_bool_t enable;
    /**
     *  1: bist_err will assert if rx all zero data in PRBS mode.0: Treat all zero data input as correct data Note: r_bist_chk_zero must be set after r_bist_ok is *  asserted.
     */
    mepa_bool_t bist_check_zero;

    /**
     * 1: bist_err counter will stop when reaching 0xffff_ffff 0: bist_err counter will run continuously, will not saturate.
     */
    mepa_bool_t bist_error_stop;

    /**
    * TRUE if BIST is active
    */
    mepa_bool_t active;

    /**
     *  TRUE if BIST is ok
     */
    mepa_bool_t bist_status;

    /**
     * Error stautus of BIST
     */
    mepa_bool_t error_status;

    /**
     * TRUE if BIST not complete yet, bist time is time out
     */
    mepa_bool_t incomplete;

    /**
     *  BIST Error counter
     */
    uint32_t bist_error_count;

} mepa_phy_prbs_monitor_conf_t;

/** \brief API version */
typedef uint16_t mepa_restart_version_t;

/** \brief Restart type */
typedef enum {
    MEPA_RESTART_COLD, /**< Cold: Chip and CPU restart, e.g. power cycling */
    MEPA_RESTART_COOL, /**< Cool: Chip and CPU restart done by CPU */
    MEPA_RESTART_WARM  /**< Warm: CPU restart only */
} mepa_restart_t;

/** \brief Restart status */
typedef struct {
    mepa_restart_t restart;      /**< Previous restart mode */
    mepa_restart_t prev_version; /**< Previous API version */
    mepa_restart_t cur_version;  /**< Current API version */
} mepa_restart_status_t;

/** \brief Restart info */
typedef struct {
    mepa_restart_t         restart_cur;      /* Current restart configuration */
    mepa_restart_t         restart_prev;    /* Previous restart configuration */
    mepa_restart_version_t version_cur;     /* Current version */
    mepa_restart_version_t  version_prev;    /* Previous version */
} mepa_restart_info_t;

/** \brief Represents the serdes Tx configuration that is applied to PHY. */
typedef struct {
    uint8_t level; /**< Adjust the amplitude of the Signal(eye hieght). Maximum value is 127 */
    uint8_t boost; /**< Boost the signal strength upon frequency loss.  Maximum value is 127 */
    uint8_t pre;   /**< Pre-cursor FIR tap, for a PHY whose transmitter is described by taps
                        rather than by a single boost. Maximum value is 127 */
    uint8_t post;  /**< Post-cursor FIR tap. Maximum value is 127 */
} mepa_serdes_tx_conf_t;

/** \brief Line side auto-negotiation types, see MEPA_CAP_LINE_ANEG. */
typedef enum {
    MEPA_LINE_ANEG_CLAUSE_28 = 0x1, /**< Clause 28 (twisted pair) */
    MEPA_LINE_ANEG_CLAUSE_37 = 0x2, /**< Clause 37 (1000BASE-X) */
    MEPA_LINE_ANEG_CLAUSE_73 = 0x4, /**< Clause 73 (backplane and DAC) */
} mepa_line_aneg_t;

/** \brief Line side FEC types, see MEPA_CAP_LINE_FEC. */
typedef enum {
    MEPA_LINE_FEC_R_FEC  = 0x1, /**< BASE-R FEC (Clause 74) */
    MEPA_LINE_FEC_RS_FEC = 0x2, /**< RS-FEC (Clause 108) */
} mepa_line_fec_t;

/** \brief PHY line side status, see mepa_line_status_get(). */
typedef struct {
    mepa_bool_t       aneg_enabled;  /**< Auto-negotiation is enabled on the line side */
    mepa_bool_t       aneg_complete; /**< Auto-negotiation is complete */
    mepa_port_speed_t aneg_speed;    /**< Negotiated speed, MESA_SPEED_UNDEFINED if not complete */
    mepa_bool_t       r_fec;         /**< BASE-R FEC (Clause 74) is running on the line side */
    mepa_bool_t       rs_fec;        /**< RS-FEC (Clause 108) is running on the line side */
} mepa_line_status_t;

/** \brief Capability info */
typedef enum {
    /* Start MACSEC */
    MEPA_CAP_MACSEC_SECY_CNT = 100000000, /* MACSec Secy count */
    MEPA_CAP_MACSEC_MAX_SA,               /* MACSec Max SA */
    MEPA_CAP_MACSEC_MAX_SC,               /* MACSec Max SC */
    /* Start Speed */
    MEPA_CAP_SPEED_1G,                    /* PHY supports maximum speed of 1G. */
    MEPA_CAP_SPEED_2G5,                   /* PHY supports maximum speed of 2G5. */
    MEPA_CAP_SPEED_10G,                   /* PHY supports maximum speed of 10G. */
    MEPA_CAP_SPEED_25G,                   /* PHY supports maximum speed of 25G. */
    /* Start timestamping */
    MEPA_CAP_TS_GEN_1,                    /* PHY supports timestamping capability of GEN-1 devices such as vsc8574. */
    MEPA_CAP_TS_GEN_2,                    /* PHY supports timestamping capability of GEN-2 devices such as vsc8584, vsc8490. */
    MEPA_CAP_TS_GEN_3,                    /* PHY supports timestamping capability of GEN-3 devices such as Lan8814. */
    MEPA_CAP_TS_NONE,                     /* PHY does not support timestamping capability. */

    MEPA_CAP_LOOPBACK,                    /* PHY supports loopback. The return value
                                             is a bitmask where each bit represents an
                                             entry in the struct mepa_loopback_t */

    MEPA_CAP_HOST_RATE_FOLLOWS_LINE,      /* The PHY does not rate-adapt between its line and
                                             host sides, so the host interface must be run at
                                             the negotiated line rate. Returns 1 when the
                                             application is required to reconfigure its MAC to
                                             the line speed on every link-up and then call
                                             mepa_if_set(), which makes the PHY align its host
                                             side to match. Returns 0 for a PHY that adapts
                                             internally, whose host rate must be left alone. */

    MEPA_CAP_LINE_ANEG,                   /* The auto-negotiation types (mepa_line_aneg_t
                                             bitmask) that the PHY runs on its line side when
                                             mepa_conf_t::speed is MESA_SPEED_AUTO. Returns 0
                                             if not known. */

    MEPA_CAP_LINE_FEC,                    /* The FEC types (mepa_line_fec_t bitmask) that the
                                             PHY can run on its line side, configured with
                                             mepa_conf_t::conf_25g. Non-zero means that the PHY
                                             terminates the line side FEC, so the FEC towards
                                             the link partner is independent of the FEC between
                                             the MAC and the PHY host side. */

    MEPA_CAP_LINE_PARALLEL_DETECT,        /* Returns 1 if the PHY falls back to parallel
                                             detection on its line side when the link partner
                                             does not run Clause 73 auto-negotiation. */
} mepa_cap_t;

#include <microchip/ethernet/hdr_end.h>  /**< ALL INCLUDE ABOVE THIS LINE */
#endif /**< MICROCHIP_ETHERNET_PHY_API_TYPES_H */
