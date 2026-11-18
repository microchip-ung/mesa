// Copyright (c) 2004-2020 Microchip Technology Inc. and its subsidiaries.
// SPDX-License-Identifier: MIT

#include <stdio.h>
#include <unistd.h>
#include <fcntl.h>
#include <errno.h>
#include <inttypes.h>
#include <sys/ioctl.h>
#include <linux/if.h>
#include <linux/if_tun.h>

#include "microchip/ethernet/switch/api.h"
#include "microchip/ethernet/board/api.h"
#include "main.h"
#include "trace.h"
#include "cli.h"

static mscc_appl_trace_module_t trace_module = {.name = "packet"};

enum { TRACE_GROUP_DEFAULT, TRACE_GROUP_CNT };

static mscc_appl_trace_group_t trace_groups[TRACE_GROUP_CNT] = {
    // TRACE_GROUP_DEFAULT
    {.name = "default", .level = MESA_TRACE_LEVEL_ERROR},
};

typedef struct {
    uint8_t     queue_valid;
    mesa_bool_t queue_list[MESA_PACKET_RX_QUEUE_CNT];
    uint32_t    len;
    uint32_t    cnt;
    mesa_bool_t forced;
    uint32_t    mbps;
    uint32_t    seqs;
    mesa_bool_t rate_flag;
    mesa_bool_t seqs_flag;
    mesa_bool_t stop;
} packet_cli_req_t;

typedef struct {
    mesa_bool_t    poll;
    mesa_port_no_t iport[MESA_PACKET_RX_QUEUE_CNT];
} packet_conf_t;

static packet_conf_t packet_conf;

static void cli_cmd_packet_forward(cli_req_t *req)
{
    packet_cli_req_t *mreq = req->module_req;
    uint8_t           queue;
    mesa_port_no_t   *iport, uport;

    if (!req->set) {
        cli_printf("Queue  Port\n");
    }
    packet_conf.poll = 0;
    for (queue = 0; queue < MESA_PACKET_RX_QUEUE_CNT; queue++) {
        iport = &packet_conf.iport[queue];
        if (mreq->queue_valid && mreq->queue_list[queue] == 0) {
        } else if (req->set) {
            *iport = req->port_no;
        } else {
            uport = (*iport == MESA_PORT_NO_NONE ? 0 : iport2uport(*iport));
            cli_printf("%-7u%u%s\n", queue, uport, uport ? "" : " (Disabled)");
        }
        if (*iport != MESA_PORT_NO_NONE) {
            packet_conf.poll = 1;
        }
    }
}

static void cli_cmd_packet_tx(cli_req_t *req)
{
    mesa_port_no_t        uport, iport;
    mesa_bool_t           state;
    packet_cli_req_t     *mreq = req->module_req;
    uint32_t              len = (mreq->len ? mreq->len : 64);
    uint32_t              cnt = (mreq->cnt ? mreq->cnt : 1), i;
    uint8_t               frame[1600];
    mesa_packet_tx_info_t tx_info;

    memset(frame, 0xaa, sizeof(frame));
    memset(frame, 0xff, 6);
    memset(&frame[6], 0x00, 6);

    for (iport = 0; iport < mesa_port_cnt(NULL); iport++) {
        uport = iport2uport(iport);
        if (req->port_list[uport] == 0 || mesa_packet_tx_info_init(NULL, &tx_info) != MESA_RC_OK) {
            continue;
        }
        if (!mreq->forced && (mesa_port_state_get(NULL, iport, &state) != MESA_RC_OK || !state)) {
            continue;
        }

        cli_printf("Sending %u frames of %u bytes on port %u\n", cnt, len, uport);
        tx_info.dst_port_mask = 1;
        tx_info.dst_port_mask <<= iport;
        tx_info.dst_port = iport;
        frame[11] = uport;
        for (i = 0; i < cnt; i++) {
            if (mesa_packet_tx_frame(NULL, &tx_info, frame, len - 4) != MESA_RC_OK) {
                cli_printf("tx_frame[%u] failed\n", i);
                break;
            }
        }
    }
}

#define AFI_OVERHEAD 20 /* Preamble + IFG, FCS is part of the length */

#define AFI_V1_IDS_MAX 8 /* Maximum allocs per port to reach the requested fps (AFI V1) */

static mesa_afi_fastid_t afi_id[129]; /* AFI V2 */
static mesa_bool_t       afi_active[129];
static mesa_afi_id_t     afi1_id[129][AFI_V1_IDS_MAX]; /* AFI V1 */
static uint32_t          afi1_cnt[129];

static uint64_t afi_speed_bps(mesa_port_speed_t speed)
{
    switch (speed) {
    case MESA_SPEED_10M:   return 10000000ULL;
    case MESA_SPEED_100M:  return 100000000ULL;
    case MESA_SPEED_1G:    return 1000000000ULL;
    case MESA_SPEED_2500M: return 2500000000ULL;
    case MESA_SPEED_5G:    return 5000000000ULL;
    case MESA_SPEED_10G:   return 10000000000ULL;
    case MESA_SPEED_25G:   return 25000000000ULL;
    default:               return 0;
    }
}

static void afi_stop(mesa_port_no_t iport)
{
    uint32_t i;

    for (i = 0; i < afi1_cnt[iport]; i++) {
        (void)mesa_afi_free(NULL, afi1_id[iport][i]);
    }
    afi1_cnt[iport] = 0;
    if (afi_active[iport]) {
        (void)mesa_afi_fast_inj_stop(NULL, afi_id[iport]);
        (void)mesa_afi_fast_inj_free(NULL, afi_id[iport]);
        afi_active[iport] = 0;
    }
}

static void afi_frame_build(uint8_t *frame, uint32_t size, mesa_port_no_t uport)
{
    memset(frame, 0xaa, size);
    memset(frame, 0xff, 6);
    memset(&frame[6], 0x00, 6);
    frame[11] = uport;
}

/* AFI V1: The rate is in frames per second. The injection starts when the frame is
   captured and mesa_afi_free() is the only way to stop it. */
static mesa_rc afi_v1_start(mesa_port_no_t iport,
                            uint8_t       *frame,
                            uint32_t       len,
                            uint64_t       bps,
                            uint64_t      *fps_actual)
{
    uint64_t                   fps_left = bps / ((uint64_t)(len + AFI_OVERHEAD) * 8);
    mesa_packet_tx_info_t      tx_info;
    mesa_afi_frm_dscr_t        dscr;
    mesa_afi_frm_dscr_actual_t actual;

    *fps_actual = 0;
    while (fps_left > 0 && afi1_cnt[iport] < AFI_V1_IDS_MAX) {
        mesa_afi_id_t *id = &afi1_id[iport][afi1_cnt[iport]];

        memset(&dscr, 0, sizeof(dscr));
        memset(&actual, 0, sizeof(actual));
        dscr.fps = fps_left;
        if (mesa_afi_alloc(NULL, &dscr, &actual, id) != MESA_RC_OK || actual.fps == 0) {
            break;
        }
        afi1_cnt[iport]++;

        if (mesa_packet_tx_info_init(NULL, &tx_info) != MESA_RC_OK) {
            return MESA_RC_ERROR;
        }
        tx_info.dst_port_mask = 1;
        tx_info.dst_port_mask <<= iport;
        tx_info.afi_id = *id;
        if (mesa_packet_tx_frame(NULL, &tx_info, frame, len - 4) != MESA_RC_OK ||
            mesa_afi_hijack(NULL, *id) != MESA_RC_OK) {
            return MESA_RC_ERROR;
        }
        *fps_actual += actual.fps;
        fps_left = (actual.fps >= fps_left ? 0 : fps_left - actual.fps); /* Allocate the rest */
    }
    return (*fps_actual ? MESA_RC_OK : MESA_RC_ERROR);
}

static void cli_cmd_packet_afi(cli_req_t *req)
{
    packet_cli_req_t *mreq = req->module_req;
    uint32_t          len = (mreq->len ? mreq->len : 64);
    mesa_port_no_t    iport, uport;

    if (!mesa_capability(NULL, MESA_CAP_AFI_V1) && !mesa_capability(NULL, MESA_CAP_AFI_V2)) {
        cli_printf("AFI not supported\n");
        return;
    }
    for (iport = 0; iport < mesa_port_cnt(NULL); iport++) {
        uport = iport2uport(iport);
        if (req->port_list[uport] == 0) {
            continue;
        }
        if (mreq->stop) {
            if (afi_active[iport]) {
                cli_printf("Stopping AFI injection on port %u\n", uport);
            }
            afi_stop(iport);
            continue;
        }

        mesa_port_conf_t                 conf;
        mesa_afi_fast_inj_alloc_cfg_t    alloc = {0};
        mesa_afi_fast_inj_frm_cfg_t      frm = {0};
        mesa_afi_fast_inj_start_cfg_t    start = {0};
        mesa_afi_fast_inj_start_actual_t actual = {0};
        mesa_packet_tx_info_t            tx_info;
        uint8_t                          frame[1600];
        uint64_t                         bps;

        if (mesa_port_conf_get(NULL, iport, &conf) != MESA_RC_OK) {
            continue;
        }
        if (!conf.fdx) {
            cli_printf("Port %u: half duplex not supported by AFI fast injection\n", uport);
            continue;
        }
        bps = (mreq->mbps ? (uint64_t)mreq->mbps * 1000000ULL : afi_speed_bps(conf.speed));
        if (bps == 0) {
            cli_printf("Port %u: unknown speed, give <mbps>\n", uport);
            continue;
        }
        afi_stop(iport); /* Restart if already running */
        afi_frame_build(frame, sizeof(frame), uport);

        if (!mesa_capability(NULL, MESA_CAP_AFI_V2)) {
            uint64_t fps;

            if (mreq->seqs) {
                cli_printf("Port %u: -n is not supported by AFI V1\n", uport);
                continue;
            }
            if (afi_v1_start(iport, frame, len, bps, &fps) != MESA_RC_OK) {
                cli_printf("Port %u: AFI setup failed\n", uport);
                afi_stop(iport);
                continue;
            }
            cli_printf("Port %u: injecting %u byte frames at %" PRIu64 " fps until stopped\n",
                       uport, len, fps);
            continue;
        }

        alloc.port_no = iport;
        alloc.prio = 0;
        alloc.frm_cnt = 1;
        alloc.masquerade_port_no = 0;
        if (mesa_afi_fast_inj_alloc(NULL, &alloc, &afi_id[iport]) != MESA_RC_OK) {
            cli_printf("Port %u: AFI alloc failed (no free injection?)\n", uport);
            continue;
        }
        afi_active[iport] = 1;
        if (mesa_packet_tx_info_init(NULL, &tx_info) != MESA_RC_OK) {
            afi_stop(iport);
            continue;
        }
        tx_info.dst_port_mask = 1;
        tx_info.dst_port_mask <<= iport;
        tx_info.cos = alloc.prio;
        tx_info.afi_id = afi_id[iport];
        frm.frm_size = len + AFI_OVERHEAD;
        start.bps = bps;
        start.seq_cnt = mreq->seqs; /* 0 = until stopped */
        if (mesa_packet_tx_frame(NULL, &tx_info, frame, len - 4) != MESA_RC_OK ||
            mesa_afi_fast_inj_frm_hijack(NULL, afi_id[iport], &frm) != MESA_RC_OK ||
            mesa_afi_fast_inj_start(NULL, afi_id[iport], &start, &actual) != MESA_RC_OK) {
            cli_printf("Port %u: AFI setup failed\n", uport);
            afi_stop(iport);
            continue;
        }
        if (mreq->seqs) {
            cli_printf("Port %u: injecting %u sequences of %u byte frames at %" PRIu64 " bps\n",
                       uport, mreq->seqs, len, actual.bps);
        } else {
            cli_printf("Port %u: injecting %u byte frames at %" PRIu64 " bps until stopped\n",
                       uport, len, actual.bps);
        }
    }
}

static char cli_afi_descr[256];

static cli_cmd_t cli_cmd_table[] = {
    {"Packet Forward [<queue_list>] [<port_no>]",                            "Set or show packet forwarding",
     cli_cmd_packet_forward               },
    {"Packet Tx [<port_list>] [<length>] [<count>] [-f]",                    "Send broadcast frame to ports",
     cli_cmd_packet_tx                    },
    {"Packet AFI [<port_list>] [<length>] [-r] [<mbps>] [-n] [<seqs>] [-x]",
     cli_afi_descr,                                                                                           /* Filled in by packet_cli_init() */
     cli_cmd_packet_afi},
};

static int cli_parm_queue_list(cli_req_t *req)
{
    packet_cli_req_t *mreq = req->module_req;
    int               error;

    error = cli_parse_list(req->cmd, mreq->queue_list, 0, MESA_PACKET_RX_QUEUE_CNT - 1, 1);
    if (!error) {
        mreq->queue_valid = 1;
    }
    return error;
}

static int cli_parm_length(cli_req_t *req)
{
    packet_cli_req_t *mreq = req->module_req;

    return cli_parm_u32(req, &mreq->len, 64, 1518);
}

static int cli_parm_count(cli_req_t *req)
{
    packet_cli_req_t *mreq = req->module_req;

    return cli_parm_u32(req, &mreq->cnt, 1, 1000);
}

static int cli_parm_forced(cli_req_t *req)
{
    packet_cli_req_t *mreq = req->module_req;

    if (cli_parse_find(req->cmd, req->stx) == NULL)
        return 1;
    mreq->forced = 1;
    return 0;
}

static int cli_parm_mbps(cli_req_t *req)
{
    packet_cli_req_t *mreq = req->module_req;

    if (!mreq->rate_flag) {
        return 1; /* Rate must follow -r */
    }
    mreq->rate_flag = 0;
    return cli_parm_u32(req, &mreq->mbps, 1, 100000);
}

static int cli_parm_seqs(cli_req_t *req)
{
    packet_cli_req_t *mreq = req->module_req;

    if (!mreq->seqs_flag) {
        return 1; /* Count must follow -n */
    }
    mreq->seqs_flag = 0;
    return cli_parm_u32(req, &mreq->seqs, 1, 0x7fffffff);
}

static int cli_parm_seqs_flag(cli_req_t *req)
{
    packet_cli_req_t *mreq = req->module_req;

    /* Keyword only, the count follows as <seqs> */
    if (cli_parse_find(req->cmd, req->stx) == NULL)
        return 1;
    mreq->seqs_flag = 1;
    return 0;
}

static int cli_parm_rate_flag(cli_req_t *req)
{
    packet_cli_req_t *mreq = req->module_req;

    /* Keyword only, the rate follows as <mbps> */
    if (cli_parse_find(req->cmd, req->stx) == NULL)
        return 1;
    mreq->rate_flag = 1;
    return 0;
}

static int cli_parm_stop(cli_req_t *req)
{
    packet_cli_req_t *mreq = req->module_req;

    if (cli_parse_find(req->cmd, req->stx) == NULL)
        return 1;
    mreq->stop = 1;
    return 0;
}

static cli_parm_t cli_parm_table[] = {
    {"<queue_list>", "Queue list, default: All queues (0-7)",                                           CLI_PARM_FLAG_NONE,
     cli_parm_queue_list                                                                                                                      },
    {"<length>",     "Frame length including FCS (64 - 1518), default: 64 bytes",
     CLI_PARM_FLAG_NONE | CLI_PARM_FLAG_SET,                                                                                cli_parm_length   },
    {"<count>",      "Frame count (1 - 1000), default: 1",                                              CLI_PARM_FLAG_NONE, cli_parm_count    },
    {"-f",           "Force transmit regardless of port link state",                                    CLI_PARM_FLAG_NONE, cli_parm_forced   },
    {"-r",           "Set AFI rate, followed by <mbps>",                                                CLI_PARM_FLAG_NONE, cli_parm_rate_flag},
    {"<mbps>",       "Rate in Mbit/s (layer 1), default: port line rate",                               CLI_PARM_FLAG_NONE,
     cli_parm_mbps                                                                                                                            },
    {"-n",           "Number of AFI sequences to send, followed by <seqs>",                             CLI_PARM_FLAG_NONE,
     cli_parm_seqs_flag                                                                                                                       },
    {"<seqs>",
     "AFI sequence count (1 - 2147483647, one sequence may be several frames), default: Until stopped",
     CLI_PARM_FLAG_NONE,                                                                                                    cli_parm_seqs     },
    {"-x",           "Stop AFI injection",                                                              CLI_PARM_FLAG_NONE, cli_parm_stop     },
};

static void packet_cli_init(void)
{
    int  i;
    char afi_info[64];

    if (mesa_capability(NULL, MESA_CAP_AFI_V2)) {
        snprintf(afi_info, sizeof(afi_info), "Fast injections available: %u",
                 mesa_capability(NULL, MESA_CAP_AFI_FAST_INJ_CNT));
    } else if (mesa_capability(NULL, MESA_CAP_AFI_V1)) {
        snprintf(afi_info, sizeof(afi_info), "AFI V1: rate in frames/s, no -n");
    } else {
        snprintf(afi_info, sizeof(afi_info), "AFI not supported");
    }
    snprintf(cli_afi_descr, sizeof(cli_afi_descr),
             "Inject frames via AFI at line rate (or -r <mbps>), until stopped (-x) or -n <seqs> "
             "sequences sent. Frame: DMAC ff:ff:ff:ff:ff:ff, SMAC 00:00:00:00:00:<port>, "
             "rest 0xaa, no EtherType. %s",
             afi_info);

    /* Register commands */
    for (i = 0; i < sizeof(cli_cmd_table) / sizeof(cli_cmd_t); i++) {
        mscc_appl_cli_cmd_reg(&cli_cmd_table[i]);
    }

    /* Register parameters */
    for (i = 0; i < sizeof(cli_parm_table) / sizeof(cli_parm_t); i++) {
        mscc_appl_cli_parm_reg(&cli_parm_table[i]);
    }

    for (i = 0; i < MESA_PACKET_RX_QUEUE_CNT; i++) {
        packet_conf.iport[i] = MESA_PORT_NO_NONE;
    }
}

static void packet_poll(void)
{
    uint8_t               frame[1600];
    uint32_t              queue;
    mesa_packet_rx_info_t rx_info;
    mesa_packet_tx_info_t tx_info;
    mesa_port_no_t        iport = MESA_PORT_NO_NONE;

    if (!packet_conf.poll) {
        return;
    }

    /* Extract frame */
    if (mesa_packet_rx_frame(NULL, frame, sizeof(frame), &rx_info) != MESA_RC_OK) {
        return;
    }
    T_I("Rx frame on port %u, length: %u, vid: %u, qmask: 0x%02x", rx_info.port_no, rx_info.length,
        rx_info.tag.vid, rx_info.xtr_qu_mask);
    T_D_HEX(frame, rx_info.length);

    /* Check if forwarding is enabled for Rx queue */
    for (queue = 0; queue < MESA_PACKET_RX_QUEUE_CNT; queue++) {
        if (rx_info.xtr_qu_mask & (1 << queue)) {
            iport = packet_conf.iport[queue];
            break;
        }
    }
    if (iport == MESA_PORT_NO_NONE || mesa_packet_tx_info_init(NULL, &tx_info) != MESA_RC_OK) {
        return;
    }

    /* Inject frame to egress port */
    T_I("forward to port %u", iport);
    tx_info.dst_port_mask = 1;
    tx_info.dst_port_mask <<= iport;
    tx_info.dst_port = iport;
    if (mesa_packet_tx_frame(NULL, &tx_info, frame, rx_info.length) != MESA_RC_OK) {
    }
}

void mscc_appl_packet_init(mscc_appl_init_t *init)
{
    switch (init->cmd) {
    case MSCC_INIT_CMD_REG:
        mscc_appl_trace_register(&trace_module, trace_groups, TRACE_GROUP_CNT);
        break;

    case MSCC_INIT_CMD_INIT: packet_cli_init(); break;

    case MSCC_INIT_CMD_POLL_FAST: packet_poll(); break;

    default: break;
    }
}
