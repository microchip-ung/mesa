# Copyright (c) 2004-2026 Microchip Technology Inc. and its subsidiaries.
# SPDX-License-Identifier: MIT

set(MEPA_LAN866X_ADD_DEFS)

option(MEPA_LAN866X_STATIC_MEM "LAN866X static memory" ON)
set(MEPA_LAN866X_PHY_MAX 8 CACHE STRING "Max LAN866X phys")
set(MEPA_LAN866X_ADD_DEFS ${MEPA_LAN866X_ADD_DEFS} -DMEPA_LAN866X_PHY_MAX=${MEPA_LAN866X_PHY_MAX})

if (${MEPA_LAN866X_STATIC_MEM})
	set(MEPA_LAN866X_ADD_DEFS ${MEPA_LAN866X_ADD_DEFS} -DMEPA_LAN866X_STATIC_MEM)
endif()

MEPA_DRV(LIB_NAME mepa_drv_lan866x
        SRCS     src/lan866x.c src/lan866x_private.c src/lan866x_t1s.c
        DEFS	  ${MEPA_LAN866X_ADD_DEFS}
        INCL_PUB ../../../me/include ../../include
        INCL_PRI ./src)

option(MEPA_lan866x "Add LAN866X support in libmeba" OFF)
if (${MEPA_lan866x})
    set(mepa_drvs ${mepa_drvs} mepa_drv_lan866x CACHE INTERNAL "")
    set(mepa_defs ${mepa_defs} -DMEPA_HAS_LAN866X CACHE INTERNAL "")
endif()
