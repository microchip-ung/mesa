# Copyright (c) 2004-2026 Microchip Technology Inc. and its subsidiaries.
# SPDX-License-Identifier: MIT

set(MEPA_LAN867A_ADD_DEFS)

option(MEPA_LAN867A_STATIC_MEM "LAN867A static memory" ON)
set(MEPA_LAN867A_PHY_MAX 8 CACHE STRING "Max LAN867A phys")
set(MEPA_LAN867A_ADD_DEFS ${MEPA_LAN867A_ADD_DEFS} -DMEPA_LAN867A_PHY_MAX=${MEPA_LAN867A_PHY_MAX})

if (${MEPA_LAN867A_STATIC_MEM})
	set(MEPA_LAN867A_ADD_DEFS ${MEPA_LAN867A_ADD_DEFS} -DMEPA_LAN867A_STATIC_MEM)
endif()

MEPA_DRV(LIB_NAME mepa_drv_lan867a
        SRCS     src/lan867a.c src/lan867a_private.c src/lan867a_t1s.c
        DEFS	  ${MEPA_LAN867A_ADD_DEFS}
        INCL_PUB ../../../me/include ../../include
        INCL_PRI ./src)

option(MEPA_lan867a "Add LAN867A support in libmeba" OFF)
if (${MEPA_lan867a})
    set(mepa_drvs ${mepa_drvs} mepa_drv_lan867a CACHE INTERNAL "")
    set(mepa_defs ${mepa_defs} -DMEPA_HAS_LAN867A CACHE INTERNAL "")
endif()
