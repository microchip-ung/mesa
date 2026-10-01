// Copyright (c) 2004-2020 Microchip Technology Inc. and its subsidiaries.
// SPDX-License-Identifier: MIT

#ifndef MEPA_LAN8814_PRIVATE_H
#define MEPA_LAN8814_PRIVATE_H

#include <stdint.h>
#include <microchip/ethernet/phy/api/types.h>
#include <microchip/ethernet/phy/api/phy_ts.h>
#include <microchip/lan8814_cs.h>

#define TRUE  1
#define FALSE 0
#define EXT_PAGE 1 // extended page access
#define MMD_DEV  2 // MMD device access

// cable diagnostics constants
#define LAN8814_CABLE_MODE_POWER_DOWN 2U

#define LAN8814_CABLE_NORMAL 0U
#define LAN8814_CABLE_OPEN   1U
#define LAN8814_CABLE_SHORT  2U
#define LAN8814_CABLE_FAIL   3U

// number of pairs that the cable has, as this is a 1000BaseT then it should
// have 4 pairs
#define LAN8814_PAIRS        4U

#define LAN8814_CABLE_DIAG_STATE_INIT 0U
#define LAN8814_CABLE_DIAG_STATE_POLL 1U
#define LAN8814_CABLE_DIAG_STATE_DONE 2U

#define LAN8814_REV_D        4U
#define LAN8814_REV_C1       3U
#define LAN8814_REV_C0       2U
#define LAN8814_REV_B        1U
#define LAN8814_REV_A        0U

// register access functions
mepa_rc lan8814_direct_reg_rd(mepa_device_t *dev, uint16_t addr, uint16_t *value);
mepa_rc lan8814_direct_reg_wr(mepa_device_t *dev, uint16_t addr, uint16_t value, uint16_t mask);
mepa_rc lan8814_ext_reg_rd(mepa_device_t *dev, uint16_t page, uint16_t addr, uint16_t *value);
mepa_rc lan8814_ext_reg_wr(mepa_device_t *dev, uint16_t page, uint16_t addr, uint16_t value, uint16_t mask);
mepa_rc lan8814_ext_incr_reg_rd(mepa_device_t *dev, uint16_t page, uint16_t addr, uint16_t *value, mepa_bool_t start_addr);

mepa_rc lan8814_mmd_reg_rd(mepa_device_t *dev, uint16_t mmd, uint16_t addr, uint16_t *value);
mepa_rc lan8814_mmd_reg_wr(mepa_device_t *dev, uint16_t mmd, uint16_t addr, uint16_t value, uint16_t mask);
#if !defined(MEPA_LAN8814_LIGHT)
mepa_rc lan8814_ts_debug_info_dump(struct mepa_device *dev,
                                   lmu_ss_t *const ss,
                                   const mepa_debug_info_t   *const info);
#endif

//Direct register access macros
#define RD(dev, addr, value) lan8814_direct_reg_rd(dev, addr, value)
#define WR(dev, addr, value) lan8814_direct_reg_wr(dev, addr, value, 0xffff)
#define WRM(dev, addr, val, mask) lan8814_direct_reg_wr(dev, addr, val, mask)

//Extended page register access macros
#define EP_RD(dev, page_addr, value) lan8814_ext_reg_rd(dev, page_addr, value)
#define EP_WR(dev, page_addr, value) lan8814_ext_reg_wr(dev, page_addr, value, 0xffff)
#define EP_WRM(dev, page_addr, value, mask) lan8814_ext_reg_wr(dev, page_addr, value, mask)
#define EP_RD_INCR(dev, page_addr, value, start) lan8814_ext_incr_reg_rd(dev, page_addr, value, start);

//MMD device register access macros
#define MMD_RD(dev, mmd_addr, value) lan8814_mmd_reg_rd(dev, mmd_addr, value)
#define MMD_WR(dev, mmd_addr, value) lan8814_mmd_reg_wr(dev, mmd_addr, value, 0xffff)
#define MMD_WRM(dev, mmd_addr, val, mask) lan8814_mmd_reg_wr(dev, mmd_addr, val, mask)

typedef struct {
    uint8_t  model;
    uint8_t  rev;
    uint16_t sku;
    mepa_bool_t lp;
} lan8814_dev_info_t;

typedef enum {
    LAN8814_TS_MODE_DISABLED = 0,      // PTP functions are disabled
    LAN8814_TS_MODE_STANDALONE = 1,    // PTP Standalone Mode
    LAN8814_TS_MODE_PCH = 2,           // PTP PCH Mode (MCH support disabled)
    LAN8814_TS_MODE_PCHMCH = 3,        // PTP PCH Mode (MCH support enabled)
} lan8814_ts_tsu_op_mode_t;

// Port latencies in ns
typedef struct {
    mepa_timeinterval_t  rx10mbps;
    mepa_timeinterval_t  rx100mbps;
    mepa_timeinterval_t  rx1000mbps;
    mepa_timeinterval_t  tx10mbps;
    mepa_timeinterval_t  tx100mbps;
    mepa_timeinterval_t  tx1000mbps;
} lan8814_ts_port_latencies_t;

typedef struct {
    mepa_bool_t                     tsu_en;            // Port TSU enabled/disabled
    mepa_timeinterval_t             ingress_latency;   //
    mepa_timeinterval_t             egress_latency;    //
    mepa_timeinterval_t             path_delay;        //
    mepa_timeinterval_t             delay_asym;        //
    mepa_ts_scaled_ppb_t            rate_adj;          // clock rate adjustment
    mepa_ts_event_t                 event_mask;        // interrupt mask config
    mepa_ts_pps_conf_t              pps_conf;
    mepa_ts_classifier_t            rx_pkt_conf;
    mepa_ts_classifier_t            tx_pkt_conf;
    mepa_ts_ptp_clock_conf_t        rx_clock_conf;
    mepa_ts_ptp_clock_conf_t        tx_clock_conf;
    lan8814_ts_port_latencies_t        port_latencies;
} lan8814_ts_port_conf_t;

typedef struct {
    mepa_bool_t                   ptp_en;               // Chip PTP enabled/disabled
    lan8814_ts_tsu_op_mode_t         tsu_op_mode;          // TSU operating Mode: Standalone/PCH/PCH-MCH
    mepa_ts_clock_freq_t          clk_freq;             // reference clock frequency */
    mepa_ts_clock_src_t           clk_src;              // clock source
    mepa_ts_rx_timestamp_pos_t    rx_ts_pos;            // Rx timestamp position
    mepa_ts_rx_timestamp_len_t    rx_ts_len;            // Rx timestamp length
    mepa_ts_fifo_timestamp_len_t  tx_fifo_ts_len;       // Tx TS length in FIFO
    mepa_ts_fifo_mode_t           tx_fifo_mode;         // Tx TSFIFO access mode
    lan8814_ts_port_conf_t           ts_port_conf;         // Port specific TSU data
    mepa_bool_t                   tx_spi_en;            // TS access through SPI enaled
    mepa_ts_fifo_read_t           fifo_cb;              // Fifo TS callback
    lan8814_ts_port_latencies_t      default_latencies;    // Default port latencies
    mepa_ts_pps_conf_t            pps;
    mepa_bool_t                   tx_auto_followup_ts;
    mepa_bool_t                   ts_init_done;
    mepa_ts_tc_op_mode_t          tc_op_mode;           // tc mode for correction field update
    mepa_mch_pch_t                mch_pch;
} lan8814_ts_data_t;

typedef struct {
    uint16_t code;
    i16      temp;
} lan8814_pvt_lut_t;

typedef struct {
    mepa_bool_t              init_done;
    uint8_t                  packet_idx;
    mepa_port_no_t           port_no;
    mepa_conf_t              conf;
    mepa_event_t             events;
    mepa_loopback_t          loopback;
    mepa_bool_t              qsgmii_phy_aneg_dis;
    lan8814_dev_info_t       dev;
    mepa_synce_clock_conf_t  synce_conf;
    mepa_device_t            *base_dev; // Pointer to the device of base port on the phy chip
    mepa_bool_t              link_status;
    mepa_port_speed_t        speed_status;
    mepa_bool_t              fdx_status;
    mepa_cable_diag_result_t cable_diag;
    mepa_start_of_frame_conf_t sof_conf;
    mepa_bool_t              framepreempt_en; // Frame Preemption
    mepa_media_mode_t        mdi_mode;
    mepa_bool_t              post_mac_rst;
    uint8_t                  qsgmii_port_mask;   // Ports in the package linked to this base port. Tracked on the base port.
    uint8_t                  qsgmii_rst_pending; // Ports reset since the last QSGMII soft reset. Tracked on the base port.
    mepa_device_t           *qsgmii_ports[4];    // Ports in the package linked to this base port. Tracked on the base port.
    mepa_bool_t              aneg_after_link_up;
    mepa_bool_t              crc_workaround;
    lan8814_ts_data_t           ts_state;
    mepa_phy_prbs_generator_conf_t prbs_conf;
    mepa_bool_t              prbs_init;
    mepa_phy_eee_conf_t      eee_conf;
    lan8814_phy_downshift_t  dsh_conf; //Auto downshift configuration(chip specific)
    uint8_t                  loop_cnt; //variable to denote no of times status poll getting called by application when MEPA 555 or MEPA 546 occurs.
    uint8_t                  rep_cnt; //Rate at which application polls a port per sec, for ex: rep_cnt = 10 means 10 times polling will be called per port per sec.
    mepa_bool_t              dsh_complete; //flag to denote downshift operation completed.
    mepa_bool_t              aneg_flag; //flag to denote ANEG restart is completed.
    uint8_t                  cable_diag_state[LAN8814_PAIRS]; // Contains the state of cable diagnostic when using with async. One state for each pair.
    mepa_bool_t              pvt_init_done; // AB PVT (die temperature) sensor initialised. Tracked on the base port.
    mepa_bool_t              vddah_2v5;     // VDDAH analog supply is 2.5V (else 3.3V). Board attribute for AB PVT PSEL25.
} lan8814_data_t;

mepa_rc lan8814_poll_priv(mepa_device_t *dev, mepa_status_t *status);

#endif
