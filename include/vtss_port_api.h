// Copyright (c) 2004-2020 Microchip Technology Inc. and its subsidiaries.
// SPDX-License-Identifier: MIT

/**
 * \file vtss_port_api.h
 * \brief Port API
 */

#ifndef VTSS_PORT_API_H
#define VTSS_PORT_API_H

#include <vtss/api/port.h>

#ifdef __cplusplus
extern "C" {
#endif

/** \brief MII management controller */
typedef enum {
#if defined(VTSS_FEATURE_LAYER2)
    VTSS_MIIM_CONTROLLER_0 = 0, /**< MIIM controller 0 */
    VTSS_MIIM_CONTROLLER_1 = 1, /**< MIIM controller 1 */
#endif
#if defined(VTSS_ARCH_JAGUAR_2) || defined(VTSS_ARCH_SPARX5) || defined(VTSS_ARCH_LAN932X)
    VTSS_MIIM_CONTROLLER_2 = 2, /**< MIIM controller 2 */
#endif
#if defined(VTSS_ARCH_SPARX5) || defined(VTSS_ARCH_LAN932X)
    VTSS_MIIM_CONTROLLER_3 = 3, /**< MIIM controller 3 */
#endif
#if defined(VTSS_ARCH_LAN932X)
    VTSS_MIIM_CONTROLLER_4 = 4, /**< MIIM controller 4 */
    VTSS_MIIM_CONTROLLER_5 = 5, /**< MIIM controller 5 */
    VTSS_MIIM_CONTROLLER_6 = 6, /**< MIIM controller 6 */
#endif
    VTSS_MIIM_CONTROLLERS,         /**< Number of MIIM controllers */
    VTSS_MIIM_CONTROLLER_NONE = -1 /**< Unassigned MIIM controller */
} vtss_miim_controller_t;

/* The Definition of vtss_sd10g_media_type_t is used by the PHY API and SWITCH
 * API */
/* It should not be inside any VTSS_FEATURE_PORT_CONTROL definition to be
 * included */

/** \brief Different media/cable types attached to the 10G Serdes */
typedef enum {
    VTSS_SD10G_MEDIA_PR_NONE, /**< No preset > */
    VTSS_SD10G_MEDIA_SR,      /**< SR, Short Range > */
    VTSS_SD10G_MEDIA_ZR,      /**< ZR, Long Range > */
    VTSS_SD10G_MEDIA_DAC,     /**< DAC (Direct attached copper) cable, unspecified
                                 lenght > */
    VTSS_SD10G_MEDIA_DAC_1M,  /**< 1m DAC > */
    VTSS_SD10G_MEDIA_DAC_2M,  /**< 2m DAC > */
    VTSS_SD10G_MEDIA_DAC_3M,  /**< 3m DAC > */
    VTSS_SD10G_MEDIA_DAC_5M,  /**< 5m DAC > */
    VTSS_SD10G_MEDIA_BP,      /**< Backplane > */
    VTSS_SD10G_MEDIA_B2B,     /**< Bord to Board > */
    VTSS_SD10G_MEDIA_10G_KR,  /**< 10G Base KR > */
} vtss_sd10g_media_type_t;

#if defined(VTSS_FEATURE_PORT_CONTROL)

/** \brief The internal bandwidth allocated for the port */
typedef enum {
    VTSS_BW_DEFAULT,   /**< Default to max port speed */
    VTSS_BW_1G,        /**< Max 1G */
    VTSS_BW_2G5,       /**< Max 2.5G */
    VTSS_BW_5G,        /**< Max 5G */
    VTSS_BW_10G,       /**< Max 10G */
    VTSS_BW_25G,       /**< Max 25G */
    VTSS_BW_40G,       /**< Max 40G */
    VTSS_BW_NONE,      /**< No bandwith allocated */
    VTSS_BW_UNDEFINED, /**< Undefined */
} vtss_internal_bw_t;

/** \brief Enable/disable SD-to-SGPIO mapping */
typedef enum {
    VTSS_SD_SGPIO_MAP_IGNORE,  /**< No mapping as default */
    VTSS_SD_SGPIO_MAP_ENABLE,  /**< Enable and use mapping  */
    VTSS_SD_SGPIO_MAP_DISABLE, /**< Disable mapping globally */
} vtss_sd_sgpio_action_t;

/** \brief Signal detect mapping to SGPIO group/port/bit */
typedef struct {
    vtss_sd_sgpio_action_t action; /**< Enable mapping */
#if defined(VTSS_FEATURE_SERIAL_GPIO)
    vtss_sgpio_group_t group; /**< SGPIO group (0-2) */
#endif
    u32 port; /**< SGPIO port (0-31) */
    u32 bit;  /**< SGPIO bit (0-3) */
} vtss_port_sgpio_map_t;

/** \brief Signal detect mapping to GPIO */
typedef struct {
    BOOL enable; /**< Enable gpio to dev mapping */
    u8   sfp_sd; /**< SFP_SD<id> id, see GPIO ALT modes for chip */
} vtss_gpio_sd_map_t;

#if defined(VTSS_ARCH_LAIKA)
typedef enum {
    VTSS_CPU_MASQUERADE_NONE, /**< Not a CPU masquerading port */
    VTSS_CPU_MASQUERADE_CPU0, /**< Is a masquerading port for CPU0 */
    VTSS_CPU_MASQUERADE_CPU1, /**< Is a masquerading port for CPU1 */
} vtss_cpu_masquerade_t;

u32 vtss_cpu_masquerade_to_chip_port(vtss_cpu_masquerade_t val);
#endif

/** Signifies an unused chip port */
#define CHIP_PORT_UNUSED -1

/** \brief Port map structure */
typedef struct {
    i32            chip_port; /**< Set to -1 if not used */
    vtss_chip_no_t chip_no;   /**< Chip number, multi-chip targets */
#if defined(VTSS_ARCH_JAGUAR_2) || defined(VTSS_ARCH_FA)
    vtss_internal_bw_t max_bw;              /**< Max internal bandwidth reserved for the port */
#endif                                      /* VTSS_ARCH_JAGUAR_2 || VTSS_ARCH_SPARX5 */
    vtss_miim_controller_t miim_controller; /**< MII management controller */
    u8                     miim_addr;    /**< PHY address, ignored for VTSS_MIIM_CONTROLLER_NONE */
    vtss_chip_no_t         miim_chip_no; /**< MII management chip number, multi-chip targets */
#if defined(VTSS_ARCH_FA) || defined(VTSS_ARCH_LAN966X)
    vtss_port_sgpio_map_t sd_map;      /**< PCS signal detect to SGPIO bit map */
    vtss_gpio_sd_map_t    sd_gpio_map; /**< PCS signal detect to GPIO SD map */
#endif                                 /* VTSS_ARCH_FA || VTSS_ARCH_LAN966X */
#if defined(VTSS_FEATURE_PORT_CPU_MASQUERADING)
    vtss_cpu_masquerade_t cpu_masquerade;
#endif
} vtss_port_map_t;

/**
 * \brief Set port map.
 *
 * \param inst [IN]      Target instance reference.
 * \param port_map [IN]  Port map array.
 *
 * \return Return code.
 **/
vtss_rc vtss_port_map_set(const vtss_inst_t     inst,
                          const vtss_port_map_t port_map[VTSS_PORT_ARRAY_SIZE]);

/**
 * \brief Get port map.
 *
 * \param inst [IN]       Target instance reference.
 * \param port_map [OUT]  Port map.
 *
 * \return Return code.
 **/
vtss_rc vtss_port_map_get(const vtss_inst_t inst, vtss_port_map_t port_map[VTSS_PORT_ARRAY_SIZE]);

/**
 * Advertisement Word (Refer to IEEE 802.3 Clause 37):
 *  MSB LSB D15  D14  D13  D12  D11  D10   D9   D8   D7   D6   D5   D4   D3   D2
 *D1   D0
 * +----+----+----+----+----+----+----+----+----+----+----+----+----+----+----+----+
 * | NP | Ack| RF2| RF1|rsvd|rsvd|rsvd| PS2| PS1| HD | FD
 *|rsvd|rsvd|rsvd|rsvd|rsvd|
 * +----+----+----+----+----+----+----+----+----+----+----+----+----+----+----+----+
 **/

/** \brief Auto-negotiation remote fault type */
typedef enum                                                   /* RF2      RF1 */
{ VTSS_PORT_CLAUSE_37_RF_LINK_OK = ((0 << 1) | (0 << 0)),      /**< Link OK */
  VTSS_PORT_CLAUSE_37_RF_OFFLINE = ((1 << 1) | (0 << 0)),      /**< Off line */
  VTSS_PORT_CLAUSE_37_RF_LINK_FAILURE = ((0 << 1) | (1 << 0)), /**< Link failure */
  VTSS_PORT_CLAUSE_37_RF_AUTONEG_ERROR = ((1 << 1) | (1 << 0)) /**< Autoneg error */
} vtss_port_clause_37_remote_fault_t;

/** \brief Advertisement control data for Clause 37 aneg */
typedef struct {
    BOOL                               fdx;              /**< (FD) */
    BOOL                               hdx;              /**< (HD) */
    BOOL                               symmetric_pause;  /**< (PS1) */
    BOOL                               asymmetric_pause; /**< (PS2) */
    vtss_port_clause_37_remote_fault_t remote_fault;     /**< (RF1) + (RF2) */
    BOOL                               acknowledge;      /**< (Ack) */
    BOOL                               next_page;        /**< (NP) */
} vtss_port_clause_37_adv_t;

/** \brief Advertisement control data for SGMII aneg */
typedef struct {
    BOOL link;          /**< LP link status               */
    BOOL fdx;           /**< FD                           */
    BOOL hdx;           /**< HD                           */
    BOOL speed_10M;     /**< speed 10 advertised          */
    BOOL speed_100M;    /**< speed 100 advertised         */
    BOOL speed_1G;      /**< speed 1G advertised          */
    BOOL aneg_complete; /**< Aneg process completed       */
} vtss_port_sgmii_aneg_t;

/** \brief Advertisement for USXGMII aneg */
typedef struct {
    BOOL              link;          /**< LP link status               */
    BOOL              fdx;           /**< Full duplex                  */
    vtss_port_speed_t speed;         /**< Port speed                   */
    BOOL              aneg_complete; /**< Aneg process completed       */
} vtss_port_usxgmii_aneg_t;

/** \brief Auto-negotiation control parameter struct */
typedef struct {
    BOOL                      enable;        /**< Enable of Autoneg */
    vtss_port_clause_37_adv_t advertisement; /**< Clause 37 Advertisement control data */
} vtss_port_clause_37_control_t;

/**
 * \brief Get clause 37 auto-negotiation Control word.
 *
 * \param inst [IN]      Target instance reference.
 * \param port_no [IN]   Port number.
 * \param control [OUT]  Control structure.
 *
 * \return Return code.
 **/
vtss_rc vtss_port_clause_37_control_get(const vtss_inst_t                    inst,
                                        const vtss_port_no_t                 port_no,
                                        vtss_port_clause_37_control_t *const control);

/**
 * \brief Set clause 37 auto-negotiation Control word.
 *
 * \param inst [IN]     Target instance reference.
 * \param port_no [IN]  Port number.
 * \param control [IN]  Control structure.
 *
 * \return Return code.
 **/
vtss_rc vtss_port_clause_37_control_set(const vtss_inst_t                          inst,
                                        const vtss_port_no_t                       port_no,
                                        const vtss_port_clause_37_control_t *const control);

/** \brief Flow control setup */
typedef struct {
    BOOL       obey;     /**< TRUE if 802.3x PAUSE frames should be obeyed */
    BOOL       generate; /**< TRUE if 802.3x PAUSE frames should generated */
    vtss_mac_t smac;     /**< Port MAC address used as SMAC in PAUSE frames */
#if defined(VTSS_FEATURE_PFC)
    BOOL pfc[VTSS_PRIOS]; /**< TRUE if 802.1Qbb Priority Flow Control should be
                             generated and obeyed. Cannot be enabled together
                             with 802.3x Flowcontrol */
#endif
} vtss_port_flow_control_conf_t;

#define VTSS_FRAME_GAP_DEFAULT 0U /**< Default frame gap used */

/** \brief Inter frame gap structure */
typedef struct {
    u32 hdx_gap_1; /**< Half duplex: First part of Rx to Tx gap */
    u32 hdx_gap_2; /**< Half duplex: Second part of Rx to Tx gap */
    u32 fdx_gap;   /**< Full duplex: Tx to Tx gap */
} vtss_port_frame_gaps_t;

/* A selection of max frame lengths */
#define VTSS_MAX_FRAME_LENGTH_STANDARD 1518U  /**< IEEE 802.3 standard */
#define VTSS_MAX_FRAME_LENGTH_MAX      10240U /**< Maximum frame length supported */

#if defined(VTSS_ARCH_LUTON26)
#undef VTSS_MAX_FRAME_LENGTH_MAX
#define VTSS_MAX_FRAME_LENGTH_MAX 9600 /**< Maximum frame length supported */
#endif                                 /* VTSS_ARCH_LUTON26 */

#if defined(VTSS_ARCH_OCELOT)
#undef VTSS_MAX_FRAME_LENGTH_MAX
#define VTSS_MAX_FRAME_LENGTH_MAX 10240 /**< Maximum frame length supported */
#endif                                  /* VTSS_ARCH_OCELOT */

#if defined(VTSS_ARCH_JAGUAR_2)
#undef VTSS_MAX_FRAME_LENGTH_MAX
#define VTSS_MAX_FRAME_LENGTH_MAX 10240 /**< Maximum frame length supported */
#endif                                  /* VTSS_ARCH_JAGUAR_2 */

/** \brief VLAN awareness for frame length check */
typedef enum {
    VTSS_PORT_MAX_TAGS_NONE, /**< No extra tags allowed */
    VTSS_PORT_MAX_TAGS_ONE,  /**< Single tag allowed */
    VTSS_PORT_MAX_TAGS_TWO   /**< Single and double tag allowed */
} vtss_port_max_tags_t;

/** \brief Port loop back configuration */
typedef enum {
    VTSS_PORT_LOOP_DISABLE,  /**< No port loop */
    VTSS_PORT_LOOP_PCS_HOST, /**< PCS host port loop */
} vtss_port_loop_t;

/** \brief SFI Serdes configuration */
typedef struct {
    BOOL                    sfp_dac;    /**< obsolete (use media_10g)        */
    vtss_sd10g_media_type_t media_type; /**< The 10G Serdes media/cable type */
    BOOL                    rx_invert;  /**< Invert the RX Serdes signal (1) */
    BOOL                    tx_invert;  /**< Invert the TX Serdes signal (1) */
} vtss_port_serdes_conf_t;

#if defined(VTSS_FEATURE_PORT_PCS_CONF)
/** \brief 1G PCS specific configuration */
typedef enum {
    VTSS_PORT_PCS_NORMAL,  /**< Normal 1G PCS configuration    */
    VTSS_PORT_PCS_ENABLE,  /**< Only Enable 1G PCS and return  */
    VTSS_PORT_PCS_DISABLE, /**< Only Disable 1G PCS and return */
    VTSS_PORT_PCS_IGNORE   /**< Skip any PCS settings          */
} vtss_port_pcs_conf_t;
#endif /* VTSS_FEATURE_PORT_PCS_CONF */

/** \brief Hardware pad configuration (set once at board init, before vtss_port_conf_set) */
typedef struct {
    vtss_port_interface_t    if_type;      /**< Interface the pads are muxed for (LAN932X) */
    vtss_port_pin_mux_t      pin_mux;      /**< Pin-mux / alternate pad group selection */
    vtss_port_vddio_t        vddio;        /**< VDDIO supply for RGMII/RMII/MII pads (LAN932X) */
    vtss_port_rmii_ref_clk_t rmii_ref_clk; /**< Source of the RMII REF_CLK (LAN932X) */
} vtss_port_hw_conf_t;

/** \brief Port configuration structure */
typedef struct {
    vtss_port_interface_t         if_type;          /**< Interface type */
    BOOL                          sd_enable;        /**< Signal detect enable */
    BOOL                          sd_active_high;   /**< External signal detect polarity */
    BOOL                          sd_internal;      /**< Internal signal detect selection */
    vtss_port_frame_gaps_t        frame_gaps;       /**< Inter frame gaps */
    BOOL                          power_down;       /**< Disable and power down the port */
    vtss_port_speed_t             speed;            /**< Port speed */
    BOOL                          fdx;              /**< Full duplex mode */
    vtss_port_flow_control_conf_t flow_control;     /**< Flow control setup */
    u32                           max_frame_length; /**< Maximum frame length */
    BOOL frame_length_chk;                     /**< Enforce 802.3 frame length check (from ethertype
                                                  field) */
    vtss_port_max_tags_t    max_tags;          /**< VLAN awareness for length check */
    BOOL                    exc_col_cont;      /**< Excessive collision continuation */
    BOOL                    xaui_rx_lane_flip; /**< Xaui Rx lane flip */
    BOOL                    xaui_tx_lane_flip; /**< Xaui Tx lane flip */
    vtss_port_loop_t        loop;              /**< Enable/disable of port loop back */
    vtss_port_serdes_conf_t serdes;            /**< Serdes settings (for SFI interface) */
#if defined(VTSS_FEATURE_PORT_PCS_CONF)
    vtss_port_pcs_conf_t pcs; /**< Special 1G PCS settings, only supported for L26 */
#endif
} vtss_port_conf_t;

/**
 * \brief Set port configuration.
 *  Note: If if_type in the vtss_port_conf_t/vtss_port_interface_t definition is
 *set to VTSS_PORT_INTERFACE_QSGMII, the ports are mapped together in groups of
 *four. If one of the four ports is used, all four ports in the group must
 *always be configured, but the four ports doesn't need to configured with the
 *same configuration. This is needed in order to achieve correct comma alignment
 *at the QSGMII interface. Which ports that are mapped together can be found in
 *the chip data-sheet.
 *
 * \param inst [IN]     Target instance reference.
 * \param port_no [IN]  Port number.
 * \param conf [IN]     Port setup structure.
 *
 * \return Return code.
 **/
vtss_rc vtss_port_conf_set(const vtss_inst_t             inst,
                           const vtss_port_no_t          port_no,
                           const vtss_port_conf_t *const conf);

/**
 * \brief Get port setup.
 *
 * \param inst [IN]     Target instance reference.
 * \param port_no [IN]  Port number.
 * \param conf [OUT]    Port configuration.
 *
 * \return Return code.
 **/
vtss_rc vtss_port_conf_get(const vtss_inst_t       inst,
                           const vtss_port_no_t    port_no,
                           vtss_port_conf_t *const conf);

/**
 * \brief Set hardware pad configuration (pin-mux, VDDIO voltage).
 *  Must be called before vtss_port_conf_set(). The configuration is applied
 *  immediately and stored; subsequent vtss_port_conf_set() calls will apply it.
 *
 * \param inst [IN]     Target instance reference.
 * \param port_no [IN]  Port number.
 * \param conf [IN]     Hardware pad configuration.
 *
 * \return Return code.
 **/
vtss_rc vtss_port_hw_conf_set(const vtss_inst_t          inst,
                              const vtss_port_no_t       port_no,
                              const vtss_port_hw_conf_t *conf);

/**
 * \brief Get hardware pad configuration.
 *
 * \param inst [IN]     Target instance reference.
 * \param port_no [IN]  Port number.
 * \param conf [OUT]    Hardware pad configuration.
 *
 * \return Return code.
 **/
vtss_rc vtss_port_hw_conf_get(const vtss_inst_t    inst,
                              const vtss_port_no_t port_no,
                              vtss_port_hw_conf_t *conf);

/**
 * \brief Get port status.
 *
 * \param inst [IN]     Target instance reference.
 * \param port_no [IN]  Port number.
 * \param status [OUT]  Status structure.
 *
 * \return Return code.
 **/
vtss_rc vtss_port_status_get(const vtss_inst_t         inst,
                             const vtss_port_no_t      port_no,
                             vtss_port_status_t *const status);

/**
 * \brief Get PCS status.
 *
 * \param inst [IN]     Target instance reference.
 * \param port_no [IN]  Port number (mapped to PCS).
 * \param status [OUT]  PCS structure with interface type as an input
 *
 * \return Return code.
 **/
vtss_rc vtss_port_pcs_status_get(const vtss_inst_t        inst,
                                 const vtss_port_no_t     port_no,
                                 vtss_pcs_status_t *const status);

/**
 * \brief Update counters for port.
 *
 * \param inst [IN]     Target instance reference.
 * \param port_no [IN]  Port number.
 *
 * \return Return code.
 **/
vtss_rc vtss_port_counters_update(const vtss_inst_t inst, const vtss_port_no_t port_no);

/**
 * \brief Clear counters for port.
 *
 * \param inst [IN]     Target instance reference.
 * \param port_no [IN]  Port/aggregation number.
 *
 * \return Return code.
 **/
vtss_rc vtss_port_counters_clear(const vtss_inst_t inst, const vtss_port_no_t port_no);

/**
 * \brief Get counters for port.
 *
 * \param inst [IN]       Target instance reference.
 * \param port_no [IN]    Port/aggregation number.
 * \param counters [OUT]  Counter structure.
 *
 * \return Return code.
 **/
vtss_rc vtss_port_counters_get(const vtss_inst_t           inst,
                               const vtss_port_no_t        port_no,
                               vtss_port_counters_t *const counters);

/** \brief Basic counters structure */
typedef struct {
    u32 rx_frames; /**< Rx frames */
    u32 tx_frames; /**< Tx frames */
} vtss_basic_counters_t;

/**
 * \brief Get basic counters for port.
 *
 * \param inst [IN]       Target instance reference.
 * \param port_no [IN]    Port/aggregation number.
 * \param counters [OUT]  Counter structure.
 *
 * \return Return code.
 **/
vtss_rc vtss_port_basic_counters_get(const vtss_inst_t            inst,
                                     const vtss_port_no_t         port_no,
                                     vtss_basic_counters_t *const counters);

/** \brief Port forwarding state */
typedef enum {
    VTSS_PORT_FORWARD_ENABLED,  /**< Forward in both directions */
    VTSS_PORT_FORWARD_DISABLED, /**< Forwarding and learning disabled */
    VTSS_PORT_FORWARD_INGRESS,  /**< Forward frames from port only */
    VTSS_PORT_FORWARD_EGRESS    /**< Forward frames to port only (learning
                                   disabled) */
} vtss_port_forward_t;

/**
 * \brief Get port forwarding state.
 *
 * \param inst [IN]      Target instance reference.
 * \param port_no [IN]   Port number.
 * \param forward [OUT]  Forwarding state.
 *
 * \return Return code.
 **/
vtss_rc vtss_port_forward_state_get(const vtss_inst_t          inst,
                                    const vtss_port_no_t       port_no,
                                    vtss_port_forward_t *const forward);

/**
 * \brief Set port forwarding state.
 *
 * \param inst [IN]     Target instance reference.
 * \param port_no [IN]  Port number.
 * \param forward [IN]  Forwarding state.
 *
 * \return Return code.
 **/
vtss_rc vtss_port_forward_state_set(const vtss_inst_t         inst,
                                    const vtss_port_no_t      port_no,
                                    const vtss_port_forward_t forward);

/** \brief Port bulk config state */
typedef enum {
    VTSS_PORT_BULK_DISABLED, /**< Port bulk set disabled */
    VTSS_PORT_BULK_ENABLED,  /**< Port conf written to internal state only */
    VTSS_PORT_BULK_APPLY,    /**< Port internal state applied to hardware */
} vtss_port_bulk_t;

#if defined(VTSS_FEATURE_PORT_CONF_BULK)
/**
 * \brief Set port bulk state
 *  Used when configuring multiple ports to the same config, speeds up the
 *config.
 *  1. Enable bulk state
 *  2. Configure ports in normal manner (configuration is not applied to HW)
 *  3. Apply bulk state (configuration is applied to HW)
 *
 * \param inst [IN]  Target instance reference.
 * \param bulk [IN]  bulk state (disable/enabled/apply)
 *
 * \return Return code.
 **/
vtss_rc vtss_port_conf_bulk_set(const vtss_inst_t inst, const vtss_port_bulk_t bulk);
#endif /* VTSS_FEATURE_PORT_CONF_BULK */

#if defined(VTSS_FEATURE_PORT_IFH)
// IFH prefix selection
typedef enum {
    VTSS_IFH_PFX_ETH, // Ethernet header (DMAC, SMAC, Etype = 0x8880 and 2 bytes ID)
    VTSS_IFH_PFX_NONE // No prefix
} vtss_ifh_pfx_t;

/** \brief Port Internal Frame Header structure */
typedef struct {
    BOOL ena_inj_header; // Enable injection header
    BOOL ena_xtr_header; // Enable extraction header
#if defined(VTSS_ARCH_JAGUAR_2)
    BOOL ena_ifh_header;    // Same as ena_xtr_header (for JR1 compatibility)
#endif                      /* VTSS_ARCH_JAGUAR_2 */
    vtss_ifh_pfx_t inj_pfx; // Injection prefix
    vtss_ifh_pfx_t xtr_pfx; // Extraction prefix
} vtss_port_ifh_t;

/**
 * \brief Set port Internal Frame Header settings.
 *
 * \param inst [IN]     Target instance reference.
 * \param port_no [IN]  Port number.
 * \param conf [IN]     Port IFH structure.
 *
 * \return Return code.
 **/
vtss_rc vtss_port_ifh_conf_set(const vtss_inst_t            inst,
                               const vtss_port_no_t         port_no,
                               const vtss_port_ifh_t *const conf);

/**
 * \brief Get port Internal Frame Header settings.
 *
 * \param inst [IN]     Target instance reference.
 * \param port_no [IN]  Port number.
 * \param conf [OUT]    Port IFH configuration.
 *
 * \return Return code.
 **/
vtss_rc vtss_port_ifh_conf_get(const vtss_inst_t      inst,
                               const vtss_port_no_t   port_no,
                               vtss_port_ifh_t *const conf);
#endif /* VTSS_FEATURE_PORT_IFH) */

/**
 * \brief Read value from MIIM register.
 *
 * \param inst    [IN]  Target instance reference.
 * \param port_no [IN]  Port number.
 * \param addr    [IN]  PHY register address.
 * \param value   [OUT] PHY register value.
 *
 * \return Return code.
 **/
vtss_rc vtss_port_miim_read(const vtss_inst_t    inst,
                            const vtss_port_no_t port_no,
                            const u8             addr,
                            u16 *const           value);

/**
 * \brief Write value to MIIM register.
 *
 * \param inst    [IN]  Target instance reference.
 * \param port_no [IN]  Port number.
 * \param addr    [IN]  PHY register address.
 * \param value   [IN]  PHY register value.
 *
 * \return Return code.
 **/
vtss_rc vtss_port_miim_write(const vtss_inst_t    inst,
                             const vtss_port_no_t port_no,
                             const u8             addr,
                             const u16            value);

/**
 * \brief Direct MIIM read (bypassing port map)
 *
 * \param inst            [IN]  Target instance reference.
 * \param chip_no         [IN]  Chip number (if multi-chip instance).
 * \param miim_controller [IN]  MIIM Controller Instance
 * \param miim_addr       [IN]  MIIM Device Address
 * \param addr            [IN]  MIIM Register Address
 * \param value           [OUT] Register value read
 *
 * \return Return code.
 **/
vtss_rc vtss_miim_read(const vtss_inst_t            inst,
                       const vtss_chip_no_t         chip_no,
                       const vtss_miim_controller_t miim_controller,
                       const u8                     miim_addr,
                       const u8                     addr,
                       u16 *const                   value);

/**
 * \brief Direct MIIM write (bypassing port map)
 *
 * \param inst            [IN]  Target instance reference.
 * \param chip_no         [IN]  Chip number (if multi-chip instance).
 * \param miim_controller [IN]  MIIM Controller Instance
 * \param miim_addr       [IN]  MIIM Device Address
 * \param addr            [IN]  MIIM Register Address
 * \param value           [IN]  Register value to write
 *
 * \return Return code.
 **/
vtss_rc vtss_miim_write(const vtss_inst_t            inst,
                        const vtss_chip_no_t         chip_no,
                        const vtss_miim_controller_t miim_controller,
                        const u8                     miim_addr,
                        const u8                     addr,
                        const u16                    value);
#endif /* VTSS_FEATURE_PORT_CONTROL */

/**
 * \brief Read value from MMD register.
 *
 * \param inst    [IN]  Target instance reference.
 * \param port_no [IN]  Port number connected to MMD.
 * \param mmd     [IN]  MMD number.
 * \param addr    [IN]  PHY register address.
 * \param value   [OUT] PHY register value.
 *
 * \return Return code.
 **/
vtss_rc vtss_port_mmd_read(const vtss_inst_t    inst,
                           const vtss_port_no_t port_no,
                           const u8             mmd,
                           const u16            addr,
                           u16 *const           value);
/**
 * \brief Read values (a number of 16 bit values) from MMD register.
 *
 * \param inst    [IN]  Target instance reference.
 * \param port_no [IN]  Port number connected to MMD.
 * \param mmd     [IN]  MMD number.
 * \param addr    [IN]  PHY register address.
 * \param buf     [OUT] PHY register values.
 * \param count   [IN]  number of values to read.
 *
 * \return Return code.
 **/
vtss_rc vtss_port_mmd_read_inc(const vtss_inst_t    inst,
                               const vtss_port_no_t port_no,
                               const u8             mmd,
                               const u16            addr,
                               u16 *const           buf,
                               u8                   count);

/**
 * \brief Write value to MMD register.
 *
 * \param inst    [IN]  Target instance reference.
 * \param port_no [IN]  Port number connected to MMD.
 * \param mmd     [IN]  MMD number.
 * \param addr    [IN]  PHY register address.
 * \param value   [IN]  PHY register value.
 *
 * \return Return code.
 **/
vtss_rc vtss_port_mmd_write(const vtss_inst_t    inst,
                            const vtss_port_no_t port_no,
                            const u8             mmd,
                            const u16            addr,
                            const u16            value);

/**
 * \brief Read, modify and write value to MMD register.
 *
 * \param inst     [IN]  Target instance reference.
 * \param port_no  [IN]  Port number connected to MMD.
 * \param mmd      [IN]  MMD number.
 * \param addr     [IN]  PHY register address.
 * \param value    [IN]  PHY register value.
 * \param mask     [IN]  PHY register mask, only enabled bits are changed.
 *
 * \return Return code.
 **/
vtss_rc vtss_port_mmd_masked_write(const vtss_inst_t    inst,
                                   const vtss_port_no_t port_no,
                                   const u8             mmd,
                                   const u16            addr,
                                   const u16            value,
                                   const u16            mask);

/**
 * \brief Direct MMD read (Clause 45, bypassing port map)
 *
 * \param inst            [IN]  Target instance reference.
 * \param chip_no         [IN]  Chip number (if multi-chip instance).
 * \param miim_controller [IN]  MIIM Controller Instance
 * \param miim_addr       [IN]  MIIM Device Address
 * \param mmd             [IN]  MMD number.
 * \param addr            [IN]  MIIM Register Address
 * \param value           [OUT] Register value read
 *
 * \return Return code.
 **/
vtss_rc vtss_mmd_read(const vtss_inst_t            inst,
                      const vtss_chip_no_t         chip_no,
                      const vtss_miim_controller_t miim_controller,
                      const u8                     miim_addr,
                      const u8                     mmd,
                      const u16                    addr,
                      u16 *const                   value);

/**
 * \brief Direct MMD write (Clause 45, bypassing port map)
 *
 * \param inst            [IN]  Target instance reference.
 * \param chip_no         [IN]  Chip number (if multi-chip instance).
 * \param miim_controller [IN]  MIIM Controller Instance
 * \param miim_addr       [IN]  MIIM Device Address
 * \param mmd             [IN]  MMD number.
 * \param addr            [IN]  MIIM Register Address
 * \param value           [IN]  Register value to write
 *
 * \return Return code.
 **/
vtss_rc vtss_mmd_write(const vtss_inst_t            inst,
                       const vtss_chip_no_t         chip_no,
                       const vtss_miim_controller_t miim_controller,
                       const u8                     miim_addr,
                       const u8                     mmd,
                       const u16                    addr,
                       const u16                    value);

#if defined(VTSS_FEATURE_PORT_KR) || defined(VTSS_FEATURE_PORT_KR_IRQ)
/**
 * ============================================================================
 * 802.3ap 25G/10G Base KR Backplane Ethernet
 * VTSS_FEATURE_PORT_KR     : JR2 Rev-C (10G polled)
 * VTSS_FEATURE_PORT_KR_IRQ : Sparx-5 (10G/25G IRQ)
 * ============================================================================
 **/

/** \brief KR Aneg status */
typedef struct {
    BOOL              complete;           /**< Aneg completed successfully         */
    BOOL              active;             /**< Aneg is running between LD and LP   */
    vtss_port_speed_t speed_req;          /**< Requested speed                */
    BOOL              request_fec_change; /**< FEC change is negotiated            */
    BOOL              r_fec_enable;       /**< R-FEC enable/disable                */
    BOOL              rs_fec_enable;      /**< RS-FEC enable/disable               */
    u32               sm;                 /**< (debug) Aneg state machine          */
    u32               hist;               /**< (debug) Aneg history                */
    BOOL              lp_aneg_able;       /**< (debug) Link partner aneg ability   */
    BOOL              block_lock;         /**< (debug) PCS block lock              */
    u16               lp_bp0;             /**< (debug) LP Base page 0-15           */
    u16               lp_bp1;             /**< (debug) LP Base page 16-31          */
    u16               lp_bp2;             /**< (debug) LP Base page 32-47          */
    u16               lp_np0;             /**< (debug) LP Base page 0-15           */
    u16               lp_np1;             /**< (debug) LP Base page 16-31          */
    u16               lp_np2;             /**< (debug) LP Base page 32-47          */
} vtss_port_kr_status_aneg_t;

/** \brief  KR Training status */
typedef struct {
    BOOL complete;         /**< Training completed successfully */
    u8   cm_ob_tap_result; /**< The minus 1 coefficient c(-1).  */
    u8   cp_ob_tap_result; /**< The 0 coefficient c(0).         */
    u8   c0_ob_tap_result; /**< The plus 1 coefficient c(1).    */
    u32  frame_sent;
    u16  frame_errors;
} vtss_port_kr_status_train_t;

/** \brief  KR FEC status */
typedef struct {
    BOOL r_fec_enable;          /**< FEC Enabled (Clause 74)      */
    BOOL rs_fec_enable;         /**< RS-FEC Enabled (Clause 108)  */
    u32  corrected_block_cnt;   /**< Corrected block count        */
    u32  uncorrected_block_cnt; /**< Un-corrected block count     */
} vtss_port_kr_status_fec_t;

/** \brief  KR Aneg and Training structures */
typedef struct {
    vtss_port_kr_status_aneg_t  aneg;  /**< Aneg structure      */
    vtss_port_kr_status_train_t train; /**< Training structure  */
    vtss_port_kr_status_fec_t   fec;   /**< FEC structure       */
} vtss_port_kr_status_t;

/** \brief  KR Link Advertisement capability config */
typedef struct {
    BOOL enable;     /**< KR Autoneg enable  */
    BOOL adv_25g;    /**< Advertise 25G          */
    BOOL adv_10g;    /**< Advertise 10G          */
    BOOL adv_5g;     /**< Advertise 5G           */
    BOOL adv_2g5;    /**< Advertise 2G5          */
    BOOL adv_1g;     /**< Advertise 1G           */
    BOOL r_fec_req;  /**< Request R-FEC          */
    BOOL rs_fec_req; /**< Request RS-FEC         */
    BOOL next_page;  /**< Use next page when adv.*/
    BOOL no_pd;      /**< Do not enable parallel detect */
} vtss_port_kr_aneg_t;

/** \brief  KR Training config */
typedef struct {
    BOOL enable;      /**< Enable KR training, BER method used */
    BOOL no_remote;   /**< Do not train remote, only local */
    BOOL no_eq_apply; /**< Do not apply TxEq settings to HW (debug only) */
    BOOL use_ber_cnt; /**< Use BER count instead of eye height */
    BOOL test_mode;   /**< Debug only */
    u32  test_repeat; /**< Debug only */
    BOOL pcs_flap;    /**< mesa-837 */
} vtss_port_kr_train_t;

/** \brief  KR configuration structures */
typedef struct {
    vtss_port_kr_aneg_t  aneg;  /**< KR Aneg apability, 802.3ap Clause 73      */
    vtss_port_kr_train_t train; /**< KR Training parameters, 802.3ap Clause 72 */
} vtss_port_kr_conf_t;

/** \brief  KR FEC structure */
typedef struct {
    BOOL r_fec;  /**< Enable/Disable Clause 74 R-FEC  */
    BOOL rs_fec; /**< Enable/Disable Clause 108 RS-FEC (25G)  */
} vtss_port_kr_fec_t;

/**
 * \brief Set  KR configuration incl. aneg (802.3ap Clause 73) and training
 *(802.3ap Clause 72).
 *
 *
 * \param inst    [IN]  Target instance reference.
 * \param port_no [IN]  Port number.
 * \param conf    [IN]  Configuration structure.
 *
 * \return Return code.
 **/
vtss_rc vtss_port_kr_conf_set(const vtss_inst_t                inst,
                              const vtss_port_no_t             port_no,
                              const vtss_port_kr_conf_t *const conf);

/**
 * \brief Get  KR configuration
 *
 * \param inst    [IN]   Target instance reference.
 * \param port_no [IN]   Port number.
 * \param conf    [OUT]  Configuration structure.
 *
 * \return Return code.
 **/
vtss_rc vtss_port_kr_conf_get(const vtss_inst_t          inst,
                              const vtss_port_no_t       port_no,
                              vtss_port_kr_conf_t *const conf);

/**
 * \brief Get KR FEC
 *
 *
 * \param inst    [IN]  Target instance reference.
 * \param port_no [IN]  Port number.
 * \param conf    [IN]  FEC Enable/disable
 *
 * \return Return code.
 **/
vtss_rc vtss_port_kr_fec_get(const vtss_inst_t         inst,
                             const vtss_port_no_t      port_no,
                             vtss_port_kr_fec_t *const conf);

/**
 * \brief Set KR FEC
 *
 *
 * \param inst    [IN]  Target instance reference.
 * \param port_no [IN]  Port number.
 * \param conf    [IN]  FEC Enable/disable
 *
 * \return Return code.
 **/
vtss_rc vtss_port_kr_fec_set(const vtss_inst_t               inst,
                             const vtss_port_no_t            port_no,
                             const vtss_port_kr_fec_t *const conf);

/**
 * \brief Get  KR aneg and training status
 *
 * \param inst    [IN]  Target instance reference.
 * \param port_no [IN]  Port number.
 * \param status  [OUT] KR Aneg and Training status
 *
 * \return Return code.
 **/
vtss_rc vtss_port_kr_status_get(const vtss_inst_t            inst,
                                const vtss_port_no_t         port_no,
                                vtss_port_kr_status_t *const status);

#endif // #if defined(VTSS_FEATURE_PORT_KR) || defined(VTSS_FEATURE_PORT_KR_IRQ)

typedef struct {
    u32 vga;
    u32 edc;
    u32 eqr;
} vtss_port_ctle_t;

#if defined(VTSS_FEATURE_PORT_KR_IRQ)

/** \brief States of the training state machine */
typedef enum {
    VTSS_TR_INITILIZE,
    VTSS_TR_SEND_TRAINING,
    VTSS_TR_TRAIN_LOCAL,
    VTSS_TR_TRAIN_REMOTE,
    VTSS_TR_SEND_DATA,
    VTSS_TR_TRAINING_FAILURE,
    VTSS_TR_LINK_READY
} vtss_train_state_t;

/** \brief States of BER algorithm */
typedef enum {
    VTSS_BER_GO_TO_MIN,
    VTSS_BER_CALCULATE_BER,
    VTSS_BER_MOVE_TO_MID_MARK,
    VTSS_BER_LOCAL_RX_TRAINED
} vtss_ber_stage_t;

/** \brief KR TAPs involved */
typedef enum {
    VTSS_TAP_CM1,
    VTSS_TAP_C0,
    VTSS_TAP_CP1,
} vtss_kr_tap_t;

typedef struct {
    u16 cm1;
    u16 c0;
    u16 cp1;
    u16 coef;
    u16 status;
} vtss_kr_status_results_t;

/** \brief  KR state machine structures (for status/debug) */
typedef struct {
    vtss_train_state_t       current_state;
    vtss_ber_stage_t         ber_training_stage;
    vtss_kr_tap_t            current_tap;
    BOOL                     signal_detect;
    BOOL                     training_started;
    BOOL                     remote_rx_ready;
    BOOL                     local_rx_ready;
    BOOL                     dme_viol_handled;
    BOOL                     dme_viol;
    BOOL                     ber_busy;
    BOOL                     tap_max_reached;
    BOOL                     receiver_ready_sent;
    BOOL                     kr_mw_done;
    BOOL                     ignore_fail;
    vtss_port_speed_t        next_parallel_spd;
    u16                      lp_tap_max_cnt[3];
    u16                      lp_tap_end_cnt[3];
    u32                      tap_idx;
    u16                      ber_cnt[3][64];
    u16                      eye_height[3][64];
    u16                      decr_cnt;
    u16                      ber_coef_frm;
    u16                      ber_status_frm;
    BOOL                     test_mode;
    BOOL                     test_repeat;
    vtss_kr_status_results_t tr_res;
} vtss_port_kr_state_t;

/** \brief  KR eye info */
typedef struct {
    u32 height;
} vtss_port_kr_eye_dim_t;

/**
 * \brief Get KR state machine status
 *
 * \param inst    [IN]  Target instance reference.
 * \param port_no [IN]  Port number.
 * \param state   [OUT] Status of the state machine and results of training
 *
 * \return Return code.
 **/
vtss_rc vtss_port_kr_state_get(const vtss_inst_t           inst,
                               const vtss_port_no_t        port_no,
                               vtss_port_kr_state_t *const state);

/**
 * \brief Apply KR interrupt
 *
 *
 * \param inst    [IN]  Target instance reference.
 * \param port_no [IN]  Port number.
 * \param irq_vec [IN]  32 bit interrupt vector.
 *
 * \return Return code.
 **/
vtss_rc vtss_port_kr_irq_apply(const vtss_inst_t    inst,
                               const vtss_port_no_t port_no,
                               const u32 *const     irq_vec);

/**
 * \brief Get and clear KR interrupts
 *
 *
 * \param inst    [IN]  Target instance reference.
 * \param port_no [IN]  Port number.
 * \param irq_vec [OUT] 32 bit interrupt vector.
 *
 * \return Return code.
 **/
vtss_rc vtss_port_kr_irq_get(vtss_inst_t inst, const vtss_port_no_t port_no, u32 *const irq_vec);

/**
 * \brief Get KR IRQ activity
 *
 *
 * \param inst    [IN]  Target instance reference.
 * \param irq_mask [OUT] 20 bit interrupt vector, one bit for each port.
 *
 * \return Return code.
 **/

vtss_rc vtss_port_kr_irq_activity(vtss_inst_t inst, u32 *const mask);

/**
 * \brief Enable / Disable KR IRQs
 *
 *
 * \param inst    [IN]  Target instance reference.
 * \param port_no [IN]  Port number.
 * \param enable  [OUT] enable/disable
 *
 * \return Return code.
 **/
vtss_rc vtss_port_kr_event_enable(const vtss_inst_t    inst,
                                  const vtss_port_no_t port_no,
                                  BOOL                 enable);

/**
 * \brief Get and clear KR interrupts
 *
 *
 * \param inst    [IN]  Target instance reference.
 * \param port_no [IN]  Port number.
 * \param eye     [OUT] The height of the eye.
 *
 * \return Return code.
 **/
vtss_rc vtss_port_kr_eye_get(vtss_inst_t                   inst,
                             const vtss_port_no_t          port_no,
                             vtss_port_kr_eye_dim_t *const eye);
/**
 * \brief Start CTLE eq
 *
 *
 * \param inst    [IN]  Target instance reference.
 * \param port_no [IN]  Port number.
 *
 * \return Return code.
 **/
vtss_rc vtss_port_kr_ctle_adjust(vtss_inst_t inst, const vtss_port_no_t port_no);
/**
 * \brief Get CTLE config
 *
 *
 * \param inst    [IN]  Target instance reference.
 * \param port_no [IN]  Port number.
 *
 * \return Return code.
 **/
vtss_rc vtss_port_kr_ctle_get(vtss_inst_t             inst,
                              const vtss_port_no_t    port_no,
                              vtss_port_ctle_t *const ctle);

/**
 * ============================================================================
 * 802.3ap 25G/10G Base KR Backplane Ethernet - End
 * ============================================================================
 **/

#endif // defined(VTSS_FEATURE_PORT_KR_IRQ)

/** \brief Port loopback */
typedef enum {
    VTSS_PORT_LB_DISABLED, /**< Loopback disabled */
    VTSS_PORT_LB_NEAR_END, /**< Near-end loopback */
    VTSS_PORT_LB_FAR_END,  /**< Far-end loopback */
    VTSS_PORT_LB_FACILITY, /**< Facility loopback */
    VTSS_PORT_LB_EQUIPMENT /**< Equipment loopback */
} vtss_port_lb_t;

/** \brief Port test configuration structure */
typedef struct {
    vtss_port_lb_t loopback; /**< Loopback type */
} vtss_port_test_conf_t;

/**
 * \brief Get port test configuration.
 *
 * \param inst [IN]     Target instance reference.
 * \param port_no [IN]  Port number.
 * \param conf [OUT]    Port test configuration.
 *
 * \return Return code.
 **/
vtss_rc vtss_port_test_conf_get(const vtss_inst_t            inst,
                                const vtss_port_no_t         port_no,
                                vtss_port_test_conf_t *const conf);

/**
 * \brief Set port test configuration.
 *
 * \param inst [IN]     Target instance reference.
 * \param port_no [IN]  Port number.
 * \param conf [IN]     Port test configuration.
 *
 * \return Return code.
 **/
vtss_rc vtss_port_test_conf_set(const vtss_inst_t                  inst,
                                const vtss_port_no_t               port_no,
                                const vtss_port_test_conf_t *const conf);

/** \brief Serdes Tx taps */
typedef enum {
    VTSS_SERDES_PRE_CURSOR,
    VTSS_SERDES_MAIN_CURSOR,
    VTSS_SERDES_POST_CURSOR,
} vtss_port_serdes_tap_enum_t;

/**
 * \brief Function pointer for API callout.
          This function will typically be implemented in MEBA were the board
 specifics are known. The purpose is to get the tap value for a specific
 port/speed/tap.
 * \param port_no [IN]  Port number.
 * \param speed [IN]    Port speed.
 * \param tap [IN]      Pre/main/post tap.
 * \param value [OUT]   The register value to be written.

 * \return Return code.
 *
 **/
typedef vtss_rc (*vtss_port_serdes_tap_get_t)(const vtss_inst_t                 inst,
                                              const vtss_port_no_t              port_no,
                                              const vtss_port_speed_t           speed,
                                              const vtss_port_serdes_tap_enum_t tap,
                                              u32 *const                        value);

/** \brief Serdes debug parameters */
typedef enum {
    VTSS_SERDES_DFE_PRM,    /**< DFE prms. in this order : h1,h2,h3,h4,h5,dlev.
                               Get: serdes_prm[9]=number of values returned (5 or
                               6), h1..h5 are 5 bit sign-magnitude (bit 4 = sign).
                               Set: h1..h5 (0..31) as returned, kept until the
                               port is configured again. serdes_prm[0]=255: hand
                               the DFE back to the calibration and run it again */
    VTSS_SERDES_CTLE_PRM,   /**< CTLE prms. in this order: r,c,vga. Get:
                               serdes_prm[9]=number of values returned (3 or 4),
                               4 values are in this order: cst1,cst2,rst1,rst2.
                               Set: cst1,cst2,rst1,rst2 (0..3), kept until the port
                               is configured again. serdes_prm[0]=255: hand the
                               CTLE back to the calibration and run it again */
    VTSS_SERDES_TXEQ_PRM,   /**< TxEQ prms. in this order: tap_dly, tap_adv,
                               amplitude, c0. Get: serdes_prm[9]=number of values
                               returned (3 or 4). Set: [0]=c+1, [1]=c-1, [3]=c0
                               (0..63), [2]=amplitude (0..7) when serdes_prm[9]>=4,
                               else unchanged. Until the port is configured again */
    VTSS_SERDES_EYE_HEIGHT, /**< Height of the Eye, get function only.
                               serdes_prm[9]=number of values returned (1 or 2),
                               in this order: height, width */
    VTSS_SERDES_POL_INV,    /**< Tx/Rx polarity inversion. serdes_prm[0]=tx_inv,
                               serdes_prm[1]=rx_inv (0/1). Get: serdes_prm[9]=number
                               of values returned (2) */
    VTSS_SERDES_EYE_ROW,    /**< One row of the eye, get function only.
                               In: serdes_prm[0]=row (0-127, voltage level),
                               serdes_prm[4]=1 to use serdes_prm[5] as eye centre.
                               Out: serdes_prm[1..2]=64 points (bit 63 first,
                               1=closed, 0=open), serdes_prm[3]=number of rows
                               (128), serdes_prm[4]=1 and serdes_prm[5]=centre
                               used, serdes_prm[6..9]=error level per point (2 bits
                               each, first point in the low bits of serdes_prm[6],
                               0=none, 3=highest) */
} vtss_serdes_debug_type_t;

/** \brief Serdes debug configuration structure */
typedef struct {
    vtss_serdes_debug_type_t debug_type;
    u32                      serdes_prm[10]; /**< Depends on debug_type */
} vtss_port_serdes_debug_t;

/**
 * \brief Used for Serdes debugging.
 *
 * \param inst [IN]     Target instance reference.
 * \param port_no [IN]  Port number.
 * \param conf [IN]     Serdes test configuration.
 *
 * \return Return code.
 **/
vtss_rc vtss_port_serdes_debug_set(const vtss_inst_t                     inst,
                                   const vtss_port_no_t                  port_no,
                                   const vtss_port_serdes_debug_t *const conf);

/**
 * \brief Get Serdes debug parameters.
 *
 * \param inst [IN]     Target instance reference.
 * \param port_no [IN]  Port number.
 * \param conf [OUT]    Serdes debug configuration.
 *
 * \return Return code.
 **/
vtss_rc vtss_port_serdes_debug_get(const vtss_inst_t               inst,
                                   const vtss_port_no_t            port_no,
                                   vtss_port_serdes_debug_t *const conf);

#if defined(VTSS_FEATURE_SERDES_PRBS_TEST)

/** \brief SerDes PRBS test pattern enum */
typedef enum {
    VTSS_PORT_SERDES_PATTERN_PRBS7,  /**< x^7  + x^6  + 1 */
    VTSS_PORT_SERDES_PATTERN_PRBS15, /**< x^15 + x^14 + 1 */
    VTSS_PORT_SERDES_PATTERN_PRBS23, /**< x^23 + x^18 + 1 */
    VTSS_PORT_SERDES_PATTERN_PRBS31  /**< x^31 + x^28 + 1 */
} vtss_port_serdes_prbs_pattern_t;

/** \brief SerDes PRBS configuration structore */
typedef struct {
    vtss_port_serdes_prbs_pattern_t prbs_test_pattern; /**< PRBS test pattern selection */
    BOOL                            enable;
} vtss_port_serdes_prbs_conf_t;

/** \brief SerDes PRBS status structure */
typedef struct {
    u32                             prbs_err_cnt;      /**< PRBS error counter  */
    BOOL                            is_active;         /**< Is the test active? */
    BOOL                            is_sync;           /**< Is in sync?         */
    BOOL                            is_error;          /**< Is in error state?  */
    vtss_port_serdes_prbs_pattern_t prbs_test_pattern; /**< Active PRBS pattern */
} vtss_port_serdes_prbs_status_t;

/**
 * \brief Set SerDes PRBS configuration
 *
 * \param inst    [IN]  Target instance reference.
 * \param port_no [IN]  Port number.
 * \param conf    [IN]  SerDes PRBS configuration.
 *
 * \return Return code.
 */
vtss_rc vtss_port_serdes_prbs_conf_set(const vtss_inst_t                         inst,
                                       const vtss_port_no_t                      port_no,
                                       const vtss_port_serdes_prbs_conf_t *const conf);

/**
 * \brief Get SerDes PRBS status
 *
 * \param inst    [IN]  Target instance reference.
 * \param port_no [IN]  Port number.
 * \param status  [OUT]  Serdes PRBS status.
 *
 * \return Return code.
 */
vtss_rc vtss_port_serdes_prbs_status_get(const vtss_inst_t                     inst,
                                         const vtss_port_no_t                  port_no,
                                         vtss_port_serdes_prbs_status_t *const status);

/**
 * \brief Inject errors into the transmitted PRBS sequence.
 *
 * Pulses the SerDes BIST error-injection bit so errors are inserted into the
 * outgoing PRBS stream. A PRBS test must already be enabled via
 * vtss_port_serdes_prbs_conf_set().
 *
 * \param inst    [IN]  Target instance reference.
 * \param port_no [IN]  Port number.
 *
 * \return Return code.
 **/
vtss_rc vtss_port_serdes_prbs_error_inject(const vtss_inst_t inst, const vtss_port_no_t port_no);

#endif // defined (VTSS_FEATURE_SERDES_PRBS_TEST)

#ifdef __cplusplus
}
#endif
#endif /* VTSS_PORT_API_H */
