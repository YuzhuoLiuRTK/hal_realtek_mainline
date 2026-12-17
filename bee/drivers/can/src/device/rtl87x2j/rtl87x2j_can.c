/*
 * Copyright (c) 2026, Realtek Semiconductor Corporation
 *
 * SPDX-License-Identifier: Apache-2.0
 */

/*============================================================================*
 *                           Header Files
 *============================================================================*/
#include "rtl_can.h"

/*============================================================================*
 *                           Private Defines
 *============================================================================*/
#define CAN_CLOCK_AUTO_MODE_CONFIG_AUTOMATIC       (0x00000)
#define CAN_CLOCK_AUTO_MODE_CONFIG_ALWAYSRUN       (0x3003F)//Force off 0x2002A

/*============================================================================*
 *                           Public Functions
 *============================================================================*/
void CAN_SetClockDiv(CAN_TypeDef *CANx, CANClockDiv_TypeDef div)
{
    assert_param(IS_CAN_CLK_DIV(div));

    if (CANx == CAN0)
    {
        PCC_REG_WRITE_BITFIELD(PCC_REG_CAN, R_CAN_CLK_DIV, div);
    }
}

bool CAN_GetClock(CAN_TypeDef *CANx, CANClockSrc_TypeDef *ClockSrc, CANClockDiv_TypeDef *ClockDiv)
{
    if (CANx == CAN0)
    {
        *ClockSrc = CAN_CLOCK_SRC_40M;
        *ClockDiv = PCC_REG_READ_BITFIELD(PCC_REG_CAN, R_CAN_CLK_DIV);
    }
    return true;
}

void CAN_ClockAutoModeCmd(CAN_TypeDef *CANx, FunctionalState NewState)
{
    if (NewState == ENABLE)
    {
        CANx->CAN_QACTIVE_MANUAL_CTRL = CAN_CLOCK_AUTO_MODE_CONFIG_AUTOMATIC;
    }
    else
    {
        CANx->CAN_QACTIVE_MANUAL_CTRL = CAN_CLOCK_AUTO_MODE_CONFIG_ALWAYSRUN;
    }

    return;
}

#if (CAN_SUPPORT_SLEEP_MODE == 1)
void CAN_LowPowerClkDIV(CAN_TypeDef *CANx, CANLowPowerClkDIV_TypeDef div)
{
    if (CANx == CAN0)
    {
        PCC_REG_WRITE_BITFIELD(PCC_REG_CAN, R_CAN_LP_CLK_DIV, div);
    }
}
#endif

