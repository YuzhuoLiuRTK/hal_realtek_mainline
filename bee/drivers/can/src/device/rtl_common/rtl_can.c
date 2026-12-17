/*
 * Copyright (c) 2026, Realtek Semiconductor Corporation
 *
 * SPDX-License-Identifier: Apache-2.0
 */

/*============================================================================*
 *                           Header Files
 *============================================================================*/
#include "rtl_can.h"
#include "rtl_rcc.h"

/*============================================================================*
 *                           Private Functions
 *============================================================================*/
#if (CAN_SUPPORT_SLEEP_MODE == 1)
extern void CAN_LowPowerClkDIV(CAN_TypeDef *CANx, CANLowPowerClkDIV_TypeDef div);
#endif

/*============================================================================*
 *                           Public Functions
 *============================================================================*/
/**
 * @brief Deinitializes the CAN peripheral registers to their default values.
 *
 * @param[in] CANx Selected CAN peripheral.
 */
void CAN_DeInit(CAN_TypeDef *CANx)
{
#ifdef CAN0
    if (CANx == CAN0)
    {
        RCC_ClockCmd(CAN0_CLOCK, DISABLE);
        return;
    }
#endif
#ifdef CAN1
    if (CANx == CAN1)
    {
        RCC_ClockCmd(CAN1_CLOCK, DISABLE);
        return;
    }
#endif
#ifdef CAN2
    if (CANx == CAN2)
    {
        RCC_ClockCmd(CAN2_CLOCK, DISABLE);
        return;
    }
#endif
}

/**
 * @brief Initializes the CAN peripheral according to the specified
 *        parameters in the CAN_InitStruct.
 *
 * @param[in] CANx Selected CAN peripheral.
 * @param[in] CAN_InitStruct Pointer to a CAN_InitTypeDef structure that
 *            contains the configuration information for the specified CAN peripheral.
 */
void CAN_Init(CAN_TypeDef *CANx, CAN_InitTypeDef *CAN_InitStruct)
{
    CAN_0x00_TYPE_TypeDef can_reg_0x00 = {.d32 = CANx->CAN_CTL};
    CAN_0x0C_TYPE_TypeDef can_reg_0x0C = {.d32 = CANx->CAN_BIT_TIMING};
    CAN_0x2C_TYPE_TypeDef can_reg_0x2C = {.d32 = CANx->CAN_ERR_CNT_CTL};
    CAN_0x40_TYPE_TypeDef can_reg_0x40 = {.d32 = CANx->CAN_TIME_STAMP};
    CAN_0x54_TYPE_TypeDef can_reg_0x54 = {.d32 = CANx->CAN_TEST};
    CAN_0x2F0_TYPE_TypeDef can_reg_0x2f0 = {.d32 = CANx->CAN_MB_BA_END};
    CAN_0x200_0x23C_TYPE_TypeDef can_reg_0x200_0x23c = {.d32 = 0};

    /* common configuration */
    can_reg_0x00.b.auto_re_tx_en = CAN_InitStruct->CAN_AutoReTxEn;
    can_reg_0x00.b.rx_fifo_en = CAN_InitStruct->CAN_RxFifoEn;
    can_reg_0x00.b.can_rxdma_en = CAN_InitStruct->CAN_RxDMAEn;

    can_reg_0x40.b.can_time_stamp_en = CAN_InitStruct->CAN_TimeStamp.b.can_time_stamp_en;
    can_reg_0x40.b.can_time_stamp_div = CAN_InitStruct->CAN_TimeStamp.b.can_time_stamp_div;

    can_reg_0x2C.b.can_error_warn_th = CAN_InitStruct->CAN_ErrorWarnThd;

    /* CAN 2.0 A/B configuration */
    can_reg_0x0C.d32 = CAN_InitStruct->CAN_BitTiming.d32;

    /* CAN test mode configuration */
    if (CAN_TEST_MODE_NONE == CAN_InitStruct->CAN_TestModeSel)
    {
        can_reg_0x00.b.test_mode_en = DISABLE;
    }
    else
    {
        can_reg_0x00.b.test_mode_en = ENABLE;
#if (CAN_SUPPORT_EXT_LOOPBACK == 1)
        can_reg_0x54.b.can_test_cfg = CAN_InitStruct->CAN_TestModeSel;
#else
        can_reg_0x54.b.can_silence_en = CAN_InitStruct->CAN_TestModeSel == CAN_TEST_MODE_SILENCE;
        can_reg_0x54.b.can_lpb_en = CAN_InitStruct->CAN_TestModeSel == CAN_TEST_MODE_INT_LOOPBACK;
#endif
    }

    /* adjust CAN message buffer base address */
    for (uint8_t index = 0; index < CAN_MESSAGE_BUFFER_MAX_CNT; index++)
    {
        can_reg_0x200_0x23c.d32 = CANx->CAN_MB0_15_CTRL[index];
        can_reg_0x200_0x23c.b.can_msg_ba = CAN_MESSAGE_BUFFER_DEFAULT_LEN * index;
        CANx->CAN_MB0_15_CTRL[index] = can_reg_0x200_0x23c.d32;
    }

    can_reg_0x2f0.b.can_msg_ba_end = CAN_MESSAGE_BUFFER_MAX_CNT * CAN_MESSAGE_BUFFER_DEFAULT_LEN;

    CANx->CAN_MB_BA_END = can_reg_0x2f0.d32;
    CANx->CAN_CTL = can_reg_0x00.d32;
    CANx->CAN_BIT_TIMING = can_reg_0x0C.d32;
    CANx->CAN_ERR_CNT_CTL = can_reg_0x2C.d32;
    CANx->CAN_TIME_STAMP = can_reg_0x40.d32;
    CANx->CAN_TEST = can_reg_0x54.d32;
}

/**
 * @brief Fills each CAN_InitStruct member with its default value.
 *
 * @param[in] CAN_InitStruct Pointer to an CAN_InitTypeDef structure which will be initialized.
 */
void CAN_StructInit(CAN_InitTypeDef *CAN_InitStruct)
{
    /* common configuration */
    CAN_InitStruct->CAN_AutoReTxEn                   = ENABLE;
    CAN_InitStruct->CAN_RxFifoEn                     = DISABLE;
    CAN_InitStruct->CAN_RxDMAEn                      = DISABLE;
    CAN_InitStruct->CAN_TimeStamp.b.can_time_stamp_en  = DISABLE;
    CAN_InitStruct->CAN_TimeStamp.b.can_time_stamp_div = 0;
    CAN_InitStruct->CAN_ErrorWarnThd                 = CAN_DEFAULT_ERR_WARN_TH;

    /* CAN 2.0 A/B configuration */
    /* baud rate period = ((tseg_1 +1) + (tseg_2+1) + 1 ) * (brp + 1) * clk_can */
    CAN_InitStruct->CAN_BitTiming.b.can_brp            = 7;
    CAN_InitStruct->CAN_BitTiming.b.can_sjw            = 3;
    CAN_InitStruct->CAN_BitTiming.b.can_tseg2          = 3;
    CAN_InitStruct->CAN_BitTiming.b.can_tseg1          = 4;

    /* CAN test mode configuration */
    CAN_InitStruct->CAN_TestModeSel             = CAN_TEST_MODE_NONE;
}

/**
 * @brief Enable or disable the selected CAN mode.
 *
 * @param[in] CANx Selected CAN peripheral.
 * @param[in] NewState New state of the operation mode.
 *            This parameter can be: ENABLE or DISABLE.
 */
void CAN_Cmd(CAN_TypeDef *CANx, FunctionalState NewState)
{
    /* Check the parameters */
    assert_param(IS_FUNCTIONAL_STATE(NewState));
    CAN_0x00_TYPE_TypeDef can_reg_0x00 = {.d32 = CANx->CAN_CTL};

    if (NewState != DISABLE)
    {
        /* enable can bus and set bus_on_req */
        can_reg_0x00.b.can_en = ENABLE;
        can_reg_0x00.b.bus_on_req = SET;
    }
    else
    {
        /* disable can bus */
        can_reg_0x00.b.can_en = DISABLE;
    }
    CANx->CAN_CTL = can_reg_0x00.d32;
}

/**
 * @brief Enable or disable the specified CAN interrupt source.
 *
 * @param[in] CANx Selected CAN peripheral.
 * @param[in] CAN_INT Specifies the CAN interrupt source to be enable or disable.
 *            This parameter can be the following values:
 *            - CAN_RAM_MOVE_DONE_INT: This bit is set to 1 when data move from register to CAN IP internal RAM finished.
 *            - CAN_BUS_OFF_INT: This bit is set to 1 when the state of bus is off.
 *            - CAN_WAKE_UP_INT: This bit is set to 1 when CAN awakened from low power mode.
 *            - CAN_ERROR_INT: This bit is set to 1 when there is an error during transmission.
 *            - CAN_RX_INT: This bit is set to 1 when data is received.
 *            - CAN_TX_INT: This bit is set to 1 when sending is completed.
 * @param[in] newState New state of the specified CAN interrupt.
 *            This parameter can be: ENABLE or DISABLE.
 */
void CAN_INTConfig(CAN_TypeDef *CANx, uint32_t CAN_INT, FunctionalState newState)
{
    /* Check the parameters */
    assert_param(IS_CAN_INT_CONFIG(CAN_INT));
    assert_param(IS_FUNCTIONAL_STATE(newState));

    CAN_0x18_TYPE_TypeDef can_reg_0x18 = {.d32 = CANx->CAN_INT_EN};

    if (newState == ENABLE)
    {
        can_reg_0x18.d32 |= CAN_INT;
    }
    else
    {
        can_reg_0x18.d32 &= (~CAN_INT);
    }

    CANx->CAN_INT_EN = can_reg_0x18.d32;
}

/**
 * @brief Config message buffer TX interrupt.
 *
 * @param[in] CANx Selected CAN peripheral.
 * @param[in] message_buffer_index CAN message buffer index.
 * @param[in] newState The TX state of message buffer.
 */
void CAN_MBTxINTConfig(CAN_TypeDef *CANx, uint8_t message_buffer_index, FunctionalState newState)
{
    /* Check the parameters */
    assert_param(IS_FUNCTIONAL_STATE(newState));

    CAN_0x20_TYPE_TypeDef can_reg_0x20 = {.d32 = CANx->CAN_MB_TXINT_EN};

    if (newState == ENABLE)
    {
        can_reg_0x20.b.can_mb_txint_en |= (1UL << message_buffer_index);
    }
    else
    {
        can_reg_0x20.b.can_mb_txint_en &= (~(1UL << message_buffer_index));
    }

    CANx->CAN_MB_TXINT_EN = can_reg_0x20.d32;
}

/**
 * @brief Config message buffer RX interrupt.
 *
 * @param[in] CANx Selected CAN peripheral.
 * @param[in] message_buffer_index CAN message buffer index.
 * @param[in] newState The RX state of message buffer.
 */
void CAN_MBRxINTConfig(CAN_TypeDef *CANx, uint8_t message_buffer_index, FunctionalState newState)
{
    /* Check the parameters */
    assert_param(IS_FUNCTIONAL_STATE(newState));

    CAN_0x1C_TYPE_TypeDef can_reg_0x1c = {.d32 = CANx->CAN_MB_RXINT_EN};

    if (newState == ENABLE)
    {
        can_reg_0x1c.b.can_mb_rxint_en |= (1UL << message_buffer_index);
    }
    else
    {
        can_reg_0x1c.b.can_mb_rxint_en &= (~(1UL << message_buffer_index));
    }
    CANx->CAN_MB_RXINT_EN = can_reg_0x1c.d32;
}

#if (CAN_SUPPORT_INT_MSK_STS == 1)
/**
 * @brief Mask or unmask the specified CAN interrupt source.
 *
 * @param[in] CANx Selected CAN peripheral.
 * @param[in] CAN_INT_FLAG Specifies the CAN interrupt source to be mask or unmask.
 *            This parameter can be the following values:
 *            - CAN_RAM_MOVE_DONE_INT: This bit is set to 1 when data move from register to CAN IP internal RAM finished.
 *            - CAN_BUS_OFF_INT: This bit is set to 1 when the state of bus is off.
 *            - CAN_WAKE_UP_INT: This bit is set to 1 when CAN awakened from low power mode.
 *            - CAN_ERROR_INT: This bit is set to 1 when there is an error during transmission.
 *            - CAN_RX_INT: This bit is set to 1 when data is received.
 *            - CAN_TX_INT: This bit is set to 1 when sending is completed.
 * @param[in] NewState New state of the specified CAN interrupt.
 *            This parameter can be: ENABLE or DISABLE.
 */
void CAN_MaskINTConfig(CAN_TypeDef *CANx, uint32_t CAN_INT_FLAG, FunctionalState NewState)
{
    /* Check the parameters */
    assert_param(IS_CAN_INT_FLAG(CAN_INT_FLAG));
    assert_param(IS_FUNCTIONAL_STATE(NewState));

    CAN_0x18_TYPE_TypeDef can_reg_0x18 = {.d32 = CANx->CAN_INT_EN};

    if (NewState != DISABLE)
    {
        can_reg_0x18.d32 |= (CAN_INT_FLAG << 16);
    }
    else
    {
        can_reg_0x18.d32 &= ~(CAN_INT_FLAG << 16);
    }
    CANx->CAN_INT_EN = can_reg_0x18.d32;
}
#endif

/**
 * @brief Get the specified CAN interrupt raw status.
 *
 * @param[in] CANx Selected CAN peripheral.
 * @param[in] CAN_INT_FLAG The specified CAN interrupt.
 *            This parameter can be one of the following values:
 *            - CAN_RAM_MOVE_DONE_INT_FLAG: This bit is set to 1 when data move from register to CAN IP internal RAM finished.
 *            - CAN_BUS_OFF_INT_FLAG: This bit is set to 1 when the state of bus is off.
 *            - CAN_WAKE_UP_INT_FLAG: This bit is set to 1 when CAN awakened from low power mode.
 *            - CAN_ERROR_INT_FLAG: This bit is set to 1 when there is an error during transmission.
 *            - CAN_RX_INT_FLAG: This bit is set to 1 when data is received.
 *            - CAN_TX_INT_FLAG: This bit is set to 1 when sending is completed.
 *
 * @return The new state of CAN_INT (SET or RESET).
 */
ITStatus CAN_GetINTRawStatus(CAN_TypeDef *CANx, uint32_t CAN_INT_FLAG)
{
    ITStatus bit_status = RESET;
    /* Check the parameters */
    assert_param(IS_CAN_INT_FLAG(CAN_INT_FLAG));

    if ((CANx->CAN_INT_FLAG & CAN_INT_FLAG) != (uint32_t)RESET)
    {
        bit_status = SET;
    }
    /* Return the CAN_INT status */
    return  bit_status;
}
/**
 * @brief Get the specified CAN interrupt status.
 *
 * @param[in] CANx Selected CAN peripheral.
 * @param[in] CAN_INT_FLAG The specified CAN interrupt.
 *            This parameter can be one of the following values:
 *            - CAN_RAM_MOVE_DONE_INT_FLAG: This bit is set to 1 when data move from register to CAN IP internal RAM finished.
 *            - CAN_BUS_OFF_INT_FLAG: This bit is set to 1 when the state of bus is off.
 *            - CAN_WAKE_UP_INT_FLAG: This bit is set to 1 when CAN awakened from low power mode.
 *            - CAN_ERROR_INT_FLAG: This bit is set to 1 when there is an error during transmission.
 *            - CAN_RX_INT_FLAG: This bit is set to 1 when data is received.
 *            - CAN_TX_INT_FLAG: This bit is set to 1 when sending is completed.
 *
 * @return The new state of CAN_INT (SET or RESET).
 */
ITStatus CAN_GetINTStatus(CAN_TypeDef *CANx, uint32_t CAN_INT_FLAG)
{
    ITStatus bit_status = RESET;

    /* Check the parameters */
    assert_param(IS_CAN_INT_FLAG(CAN_INT_FLAG));
#if CAN_SUPPORT_INT_MSK_STS
    if ((CANx->CAN_INT_FLAG & (CAN_INT_FLAG << 16)) != (uint32_t)RESET)
    {
        bit_status = SET;
    }
#else
    bit_status = CAN_GetINTRawStatus(CANx, CAN_INT_FLAG);
#endif
    /* Return the CAN_INT status */
    return  bit_status;
}

/**
 * @brief Clear the CAN interrupt pending bit.
 *
 * @param[in] CANx Selected CAN peripheral.
 * @param[in] CAN_INT_FLAG Specifies the interrupt pending bit to clear.
 *            This parameter can be any combination of the following values:
 *            - CAN_RAM_MOVE_DONE_INT_FLAG: This bit is set to 1 when data move from register to CAN IP internal RAM finished.
 *            - CAN_BUS_OFF_INT_FLAG: This bit is set to 1 when the state of bus is off.
 *            - CAN_WAKE_UP_INT_FLAG: This bit is set to 1 when CAN awakened from low power mode.
 *            - CAN_ERROR_INT_FLAG: This bit is set to 1 when there is an error during transmission.
 *            - CAN_RX_INT_FLAG: This bit is set to 1 when data is received.
 *            - CAN_TX_INT_FLAG: This bit is set to 1 when sending is completed.
 */
void CAN_ClearINTPendingBit(CAN_TypeDef *CANx, uint32_t CAN_INT_FLAG)
{
    /* Check the parameters */
    assert_param(IS_CAN_INT_FLAG(CAN_INT_FLAG));

    /* write 1 to clear */
    CANx->CAN_INT_FLAG = CAN_INT_FLAG;
}

/**
 * @brief Gets the specified CAN error status.
 *
 * @param[in] CANx Selected CAN peripheral.
 * @param[in] CAN_ERR_STAT The specified CAN error.
 *            This parameter can be one of the following values:
 *            - CAN_ERROR_RX: This bit is set to 1 when an error occurred during the receiving process.
 *            - CAN_ERROR_TX: This bit is set to 1 when an error occurred during the sending process.
 *            - CAN_ERROR_ACK: This bit is set to 1 when the latest error is ack error.
 *            - CAN_ERROR_STUFF: This bit is set to 1 when the latest error is stuff error.
 *            - CAN_ERROR_CRC: This bit is set to 1 when the latest error is crc error.
 *            - CAN_ERROR_FORM: This bit is set to 1 when the latest error is form error.
 *            - CAN_ERROR_BIT1: This bit is set to 1 when the latest error is bit error, tx=1 but rx=0.
 *            - CAN_ERROR_BIT0: This bit is set to 1 when the latest error is bit error, tx=0 but rx=1.
 *
 * @return The new state of CAN_INT (SET or RESET).
 */
FlagStatus CAN_GetErrorStatus(CAN_TypeDef *CANx, uint32_t CAN_ERR_STAT)
{
    FlagStatus bit_status = RESET;

    /* Check the parameters */
    assert_param(IS_CAN_ERROR_STATUS(CAN_ERR_STAT));

    if ((CANx->CAN_ERR_STATUS & CAN_ERR_STAT) != (uint32_t)RESET)
    {
        bit_status = SET;
    }

    /* Return the FlagStatus */
    return  bit_status;
}

/**
 * @brief Clears the specified CAN error status.
 *
 * @param[in] CANx Selected CAN peripheral.
 * @param[in] CAN_ERR_STAT The specified CAN error.
 *            This parameter can be one of the following values:
 *            - CAN_ERROR_RX: This bit is set to 1 when an error occurred during the receiving process.
 *            - CAN_ERROR_TX: This bit is set to 1 when an error occurred during the sending process.
 *            - CAN_ERROR_ACK: This bit is set to 1 when the latest error is ack error.
 *            - CAN_ERROR_STUFF: This bit is set to 1 when the latest error is stuff error.
 *            - CAN_ERROR_CRC: This bit is set to 1 when the latest error is crc error.
 *            - CAN_ERROR_FORM: This bit is set to 1 when the latest error is form error.
 *            - CAN_ERROR_BIT1: This bit is set to 1 when the latest error is bit error, tx=1 but rx=0.
 *            - CAN_ERROR_BIT0: This bit is set to 1 when the latest error is bit error, tx=0 but rx=1.
 */
void CAN_CLearErrorStatus(CAN_TypeDef *CANx, uint32_t CAN_ERR_STAT)
{
    /* Check the parameters */
    assert_param(IS_CAN_ERROR_STATUS(CAN_ERR_STAT));

    /* write 1 to clear */
    CANx->CAN_ERR_STATUS = CAN_ERR_STAT;
}

/**
 * @brief Sets the CAN message buffer TX mode.
 *
 * @param[in] CANx Selected CAN peripheral.
 * @param[in] p_tx_frame_params The CAN frame parameter.
 * @param[in] p_frame_data The specified CAN data.
 * @param[in] data_len The length of CAN data to be sent.
 *
 * @return The state of set buffer @ref CANError_TypeDef.
 */
CANError_TypeDef CAN_SetMsgBufTxMode(CAN_TypeDef *CANx, CANTxFrame_TypeDef *p_tx_frame_params,
                                     const uint8_t *p_frame_data,
                                     uint8_t data_len)
{
    CAN_0x340_TYPE_TypeDef can_reg_0x340 = {.d32 = 0};
    CAN_0x348_TYPE_TypeDef can_reg_0x348 = {.d32 = 0};
    CAN_0x34C_TYPE_TypeDef can_reg_0x34C = {.d32 = 0};
    CAN_0x00_TYPE_TypeDef can_reg_0x00 = {.d32 = CANx->CAN_CTL};
    CAN_0x300_0x33C_TYPE_TypeDef can_reg_0x300_0x33c = {.d32 = 0};

    /* Check the parameters */
    if (can_reg_0x00.b.rx_fifo_en == ENABLE)
    {
        if (p_tx_frame_params->msg_buf_id >= CAN_MESSAGE_FIFO_START_ID)
        {
            return CAN_MSG_ID_ERR;
        }
    }
    else
    {
        if (p_tx_frame_params->msg_buf_id >= CAN_MESSAGE_BUFFER_MAX_CNT)
        {
            return CAN_MSG_ID_ERR;
        }
    }

    if ((p_tx_frame_params->standard_frame_id > CAN_STAND_FRAME_ID_MAX_VALUE)
        || (p_tx_frame_params->extend_frame_id > CAN_EXTEND_FRAME_ID_MAX_VALUE))
    {
        return CAN_ID_ERR;
    }

    if (data_len > CAN_STAND_DATA_MAX_LEN)
    {
        return CAN_DATA_LEN_ERR;
    }
    /* fill frame configuration */
    switch (p_tx_frame_params->frame_type)
    {
    case CAN_STD_DATA_FRAME:
        {
            can_reg_0x340.b.can_ram_rtr = CAN_RTR_DATA_FRAME;
            can_reg_0x340.b.can_ram_ide = CAN_IDE_STANDARD_FORMAT;
        }
        break;

    case CAN_EXT_DATA_FRAME:
        {
            can_reg_0x340.b.can_ram_rtr = CAN_RTR_DATA_FRAME;
            can_reg_0x340.b.can_ram_ide = CAN_IDE_EXTEND_FORMAT;
        }
        break;

    case CAN_STD_REMOTE_FRAME:
        {
            can_reg_0x340.b.can_ram_rtr = CAN_RTR_REMOTE_FRAME;
            can_reg_0x340.b.can_ram_ide = CAN_IDE_STANDARD_FORMAT;
        }
        break;

    case CAN_EXT_REMOTE_FRAME:
        {
            can_reg_0x340.b.can_ram_rtr = CAN_RTR_REMOTE_FRAME;
            can_reg_0x340.b.can_ram_ide = CAN_IDE_EXTEND_FORMAT;
        }
        break;

    default:
        return CAN_TYPE_ERR;
    }

    /* fill frame id */
    can_reg_0x340.b.can_ram_id = ((p_tx_frame_params->standard_frame_id & CAN_STAND_FRAME_ID_MAX_VALUE)
                                  << CAN_STD_FRAME_ID_POS
                                  | (p_tx_frame_params->extend_frame_id & CAN_EXTEND_FRAME_ID_MAX_VALUE)) ;
    /* set frame TX */
    can_reg_0x348.b.can_ram_rxtx = SET;  /* 0 - Rx, 1 - Tx */

    /* set autoreply bit */
    can_reg_0x348.b.can_ram_autoreply = p_tx_frame_params->auto_reply_bit;
    if (p_tx_frame_params->auto_reply_bit == SET)
    {
        /* autoreply should match ID */
        CAN_0x344_TYPE_TypeDef can_reg_0x344 = {.d32 = 0};
        can_reg_0x344.b.can_ram_ide_mask = CAN_RX_FRAME_MATCH_IDE;
        can_reg_0x344.b.can_ram_rtr_mask = CAN_RX_FRAME_MATCH_RTR;
        can_reg_0x344.b.can_ram_id_mask = CAN_RX_FRAME_MATCH_ALL_ID;
        CANx->CAN_RAM_MASK = can_reg_0x344.d32;
    }

    /* fill frame data */
    if (data_len <= CAN_STAND_DATA_MAX_LEN)
    {
        can_reg_0x348.b.can_ram_dlc = data_len;
    }

    uint8_t blkcount  = data_len / 4;
    uint8_t remainder = data_len % 4;

    uint32_t *p = (uint32_t *)p_frame_data;

    for (uint8_t index = 0; index < blkcount; index++)
    {
        CANx->CAN_RAM_DATA[CAN_RAM_DATA_MAX_INDEX - index] = p[index];
    }

    if (remainder != 0)
    {
        for (uint8_t index = 0; index < remainder; index++)
        {
            can_reg_0x300_0x33c.d8[index] =  p_frame_data[blkcount * 4 + index];
        }
        CANx->CAN_RAM_DATA[CAN_RAM_DATA_MAX_INDEX - blkcount] = can_reg_0x300_0x33c.d32;
    }

    /* set CAN message buffer access control */
    can_reg_0x34C.b.can_ram_acc_num = p_tx_frame_params->msg_buf_id;
    can_reg_0x34C.b.can_ram_acc_mask = SET;
    can_reg_0x34C.b.can_ram_acc_cs = SET;
    can_reg_0x34C.b.can_ram_acc_arb = SET;
    can_reg_0x34C.b.can_ram_acc_data = 0xFFFF;  /* set data exchange field */
    can_reg_0x34C.b.can_ram_buffer_en = SET;
    can_reg_0x34C.b.can_ram_dir = SET;  /* 0 - read, 1 - write */
    can_reg_0x34C.b.can_ram_start = SET;

    CANx->CAN_RAM_ARB = can_reg_0x340.d32;
    CANx->CAN_RAM_CS = can_reg_0x348.d32;
    CANx->CAN_RAM_CMD = can_reg_0x34C.d32;

    return CAN_NO_ERR;
}

/**
 * @brief Sets the CAN message buffer RX mode.
 *
 * @param[in] CANx Selected CAN peripheral.
 * @param[in] p_rx_frame_params The CAN frame parameter.
 *
 * @return The state of set buffer @ref CANError_TypeDef.
 */
CANError_TypeDef CAN_SetMsgBufRxMode(CAN_TypeDef *CANx, CANRxFrame_TypeDef *p_rx_frame_params)
{
    CAN_0x340_TYPE_TypeDef can_reg_0x340 = {.d32 = 0};
    CAN_0x344_TYPE_TypeDef can_reg_0x344 = {.d32 = 0};
    CAN_0x348_TYPE_TypeDef can_reg_0x348 = {.d32 = 0};
    CAN_0x34C_TYPE_TypeDef can_reg_0x34C = {.d32 = 0};
    CAN_0x00_TYPE_TypeDef can_reg_0x00 = {.d32 = CANx->CAN_CTL};
    CAN_0x200_0x23C_TYPE_TypeDef can_reg_0x200_0x23c = {.d32 = 0};

    if (!p_rx_frame_params->rx_msg_buf_enable)
    {
        can_reg_0x34C.b.can_ram_acc_num = p_rx_frame_params->msg_buf_id;
        can_reg_0x34C.b.can_ram_buffer_en = RESET;
        can_reg_0x34C.b.can_ram_start = SET;
        CANx->CAN_RAM_CMD = can_reg_0x34C.d32;
    }
    else
    {
        /* Check the parameters */
        if (can_reg_0x00.b.rx_fifo_en == ENABLE)
        {
            if (p_rx_frame_params->msg_buf_id > CAN_MESSAGE_FIFO_START_ID)
            {
                return CAN_MSG_ID_ERR;
            }
        }
        else
        {
            if (p_rx_frame_params->msg_buf_id >= CAN_MESSAGE_BUFFER_MAX_CNT)
            {
                return CAN_MSG_ID_ERR;
            }
        }

        if ((p_rx_frame_params->frame_id_mask != CAN_RX_FRAME_IGNORE_ID)
            && ((p_rx_frame_params->standard_frame_id > CAN_STAND_FRAME_ID_MAX_VALUE)
                || (p_rx_frame_params->extend_frame_id > CAN_EXTEND_FRAME_ID_MAX_VALUE)))
        {
            return CAN_ID_ERR;
        }

        /* fill arb and mask field configuration */
        can_reg_0x344.b.can_ram_rtr_mask = p_rx_frame_params->frame_rtr_mask;
        can_reg_0x340.b.can_ram_rtr = p_rx_frame_params->frame_rtr_bit;

        can_reg_0x344.b.can_ram_ide_mask = p_rx_frame_params->frame_ide_mask;
        can_reg_0x340.b.can_ram_ide = p_rx_frame_params->frame_ide_bit;

        can_reg_0x344.b.can_ram_id_mask = p_rx_frame_params->frame_id_mask & CAN_FRAME_ID_MASK_MAX_VALUE;
        can_reg_0x340.b.can_ram_id = ((p_rx_frame_params->standard_frame_id & CAN_STAND_FRAME_ID_MAX_VALUE)
                                      << CAN_STD_FRAME_ID_POS
                                      | (p_rx_frame_params->extend_frame_id & CAN_EXTEND_FRAME_ID_MAX_VALUE)) ;

        /* set frame RX */
        can_reg_0x348.b.can_ram_rxtx = RESET;  /* 0 - Rx, 1 - Tx */

        /* set autoreply bit */
        can_reg_0x348.b.can_ram_autoreply = p_rx_frame_params->auto_reply_bit;

        /* set CAN message buffer access control */
        can_reg_0x34C.b.can_ram_acc_num = p_rx_frame_params->msg_buf_id;
        can_reg_0x34C.b.can_ram_acc_mask = SET;
        can_reg_0x34C.b.can_ram_acc_cs = SET;
        can_reg_0x34C.b.can_ram_acc_arb = SET;
        can_reg_0x34C.b.can_ram_buffer_en = SET;
        can_reg_0x34C.b.can_ram_dir = SET;  /* 0 - read, 1 - write */
        can_reg_0x34C.b.can_ram_start = SET;

        if (ENABLE == p_rx_frame_params->rx_dma_en)
        {
            can_reg_0x200_0x23c.d32 = CANx->CAN_MB0_15_CTRL[p_rx_frame_params->msg_buf_id];
            can_reg_0x200_0x23c.b.can_msg_rxdma_en = ENABLE;
            CANx->CAN_MB0_15_CTRL[p_rx_frame_params->msg_buf_id] = can_reg_0x200_0x23c.d32;
        }

        CANx->CAN_RAM_ARB = can_reg_0x340.d32;
        CANx->CAN_RAM_MASK = can_reg_0x344.d32;
        CANx->CAN_RAM_CS = can_reg_0x348.d32;
        CANx->CAN_RAM_CMD = can_reg_0x34C.d32;
    }

    return CAN_NO_ERR;
}

static const uint8_t CAN_DlcBytesTable[] =
{
    0, 1, 2, 3, 4, 5, 6, 7, 8, 12, 16, 20, 24, 32, 48, 64,
};

/**
 * @brief Gets message buffer information.
 *
 * @param[in] CANx Selected CAN peripheral.
 * @param[in] msg_buf_id Message buffer id.
 * @param[out] p_mb_info Message buffer information.
 *
 * @return The state of get buffer information @ref CANError_TypeDef.
 */
CANError_TypeDef CAN_GetMsgBufInfo(CAN_TypeDef *CANx, uint8_t msg_buf_id,
                                   CANMsgBufInfo_TypeDef *p_mb_info)
{
    uint32_t timeout;

    CAN_0x340_TYPE_TypeDef can_reg_0x340 = {.d32 = 0};
    CAN_0x344_TYPE_TypeDef can_reg_0x344 = {.d32 = 0};
    CAN_0x348_TYPE_TypeDef can_reg_0x348 = {.d32 = 0};
    CAN_0x34C_TYPE_TypeDef can_reg_0x34C = {.d32 = 0};
    CAN_0x200_0x23C_TYPE_TypeDef can_reg_0x200_0x23c = {.d32 = 0};

    /* Check the parameters */
    if (msg_buf_id >= CAN_MESSAGE_BUFFER_MAX_CNT)
    {
        return CAN_MSG_ID_ERR;
    }

    /* set CAN message buffer access control */
    can_reg_0x34C.b.can_ram_acc_num = msg_buf_id;
    can_reg_0x34C.b.can_ram_acc_mask = SET;
    can_reg_0x34C.b.can_ram_acc_cs = SET;
    can_reg_0x34C.b.can_ram_acc_arb = SET;
    can_reg_0x34C.b.can_ram_acc_data = 0xFFFF;  /* set data exchange field */
    can_reg_0x34C.b.can_ram_dir = RESET;  /* 0 - read, 1 - write */
    can_reg_0x34C.b.can_ram_start = SET;
    can_reg_0x34C.b.can_ram_buffer_en = SET;

    CANx->CAN_RAM_CMD = can_reg_0x34C.d32;

    timeout = 100;
    while ((CAN_GetRamState(CANx) != CAN_RAM_STATE_IDLE) && --timeout);
    if (timeout == 0)
    {
        return CAN_TIMEOUT_ERR;
    }

    can_reg_0x340.d32 = CANx->CAN_RAM_ARB;
    can_reg_0x344.d32 = CANx->CAN_RAM_MASK;
    can_reg_0x348.d32 = CANx->CAN_RAM_CS;

    p_mb_info->rtr_bit = (CANRtrSel_TypeDef)(can_reg_0x340.b.can_ram_rtr);
    p_mb_info->ide_bit = (CANIdeSel_TypeDef)(can_reg_0x340.b.can_ram_ide);
    p_mb_info->standard_frame_id = (can_reg_0x340.b.can_ram_id >> CAN_STD_FRAME_ID_POS) &
                                   CAN_STAND_FRAME_ID_MAX_VALUE;
    p_mb_info->extend_frame_id  = can_reg_0x340.b.can_ram_id & CAN_EXTEND_FRAME_ID_MAX_VALUE;

    p_mb_info->rtr_mask = can_reg_0x344.b.can_ram_rtr_mask;
    p_mb_info->ide_mask = can_reg_0x344.b.can_ram_ide_mask;
    p_mb_info->id_mask = can_reg_0x344.b.can_ram_id_mask;

    p_mb_info->rx_timestamp = can_reg_0x348.b.can_ram_timestamp;
    p_mb_info->esi_bit = can_reg_0x348.b.can_ram_esi;
    p_mb_info->auto_reply_bit = can_reg_0x348.b.can_ram_autoreply;
    p_mb_info->rxtx_bit = can_reg_0x348.b.can_ram_rxtx;
    p_mb_info->rx_lost_bit = can_reg_0x348.b.can_ram_lost;

    /* convert dlc to data length */
    p_mb_info->data_length = CAN_DlcBytesTable[can_reg_0x348.b.can_ram_dlc];
    /* get message buffer rx dma enable flag */
    can_reg_0x200_0x23c.d32 = CANx->CAN_MB0_15_CTRL[msg_buf_id];
    p_mb_info->rx_dma_en = can_reg_0x200_0x23c.b.can_msg_rxdma_en;

    return CAN_NO_ERR;
}

/**
 * @brief Gets the RAM data of message buffer.
 *
 * @param[in] CANx Selected CAN peripheral.
 * @param[in] data_len The length of RAM data.
 * @param[out] p_data Data buffer to be received.
 *
 * @return The state of get RAM data @ref CANError_TypeDef.
 */
CANError_TypeDef CAN_GetRamData(CAN_TypeDef *CANx, uint8_t data_len, uint8_t *p_data)
{
    /* Check the parameters */
    if ((data_len == 0) || (data_len > CAN_STAND_DATA_MAX_LEN))
    {
        return CAN_DATA_LEN_ERR;
    }

    uint8_t blkcount  = data_len / 4;
    uint8_t remainder = data_len % 4;
    CAN_0x300_0x33C_TYPE_TypeDef can_reg_0x300_0x33c = {.d32 = 0};
    uint32_t *p = (uint32_t *)p_data;

    for (uint8_t index = 0; index < blkcount; index++)
    {
        p[index] = CANx->CAN_RAM_DATA[CAN_RAM_DATA_MAX_INDEX - index];
    }

    if (remainder != 0)
    {
        can_reg_0x300_0x33c.d32 = CANx->CAN_RAM_DATA[CAN_RAM_DATA_MAX_INDEX - blkcount];
        for (uint8_t index = 0; index < remainder; index++)
        {
            p_data[blkcount * 4 + index] = can_reg_0x300_0x33c.d8[index];
        }
    }

    return CAN_NO_ERR;
}

/**
 * @brief Check the type of frame.
 *
 * @param[in] rtr_bit Refer to @ref CANRtrSel_TypeDef.
 * @param[in] ide_bit Refer to @ref CANIdeSel_TypeDef.
 *
 * @return The type of frame, refer to @ref CANDataFrameSel_TypeDef.
 */
CANDataFrameSel_TypeDef CAN_CheckFrameType(uint8_t rtr_bit, uint8_t ide_bit)
{
    CANDataFrameSel_TypeDef can_frame_type = CAN_INVALID_DATA_FRAME;

    if ((rtr_bit == CAN_RTR_DATA_FRAME)
        && (ide_bit == CAN_IDE_STANDARD_FORMAT)
       )
    {
        can_frame_type = CAN_STD_DATA_FRAME;
    }
    else if ((rtr_bit == CAN_RTR_DATA_FRAME)
             && (ide_bit == CAN_IDE_EXTEND_FORMAT)
            )
    {
        can_frame_type = CAN_EXT_DATA_FRAME;
    }
    else if ((rtr_bit == CAN_RTR_REMOTE_FRAME)
             && (ide_bit == CAN_IDE_STANDARD_FORMAT)
            )
    {
        can_frame_type = CAN_STD_REMOTE_FRAME;
    }
    else if ((rtr_bit == CAN_RTR_REMOTE_FRAME)
             && (ide_bit == CAN_IDE_EXTEND_FORMAT)
            )
    {
        can_frame_type = CAN_EXT_REMOTE_FRAME;
    }
    else
    {
        can_frame_type = CAN_INVALID_DATA_FRAME;
    }

    return can_frame_type;
}

/**
 * @brief Gets CAN FIFO status.
 *
 * @param[in] CANx Selected CAN peripheral.
 * @param[out] CAN_FifoStatus The status of CAN FIFO.
 */
void CAN_GetFifoStatus(CAN_TypeDef *CANx, CANFifoStatus_TypeDef *CAN_FifoStatus)
{
    CAN_0x08_TYPE_TypeDef can_reg_0x08 = {.d32 = CANx->CAN_FIFO_STS};

    CAN_FifoStatus->fifo_msg_lvl = can_reg_0x08.b.fifo_msg_lvl;
    CAN_FifoStatus->fifo_msg_empty = can_reg_0x08.b.fifo_msg_empty;
    CAN_FifoStatus->fifo_msg_full = can_reg_0x08.b.fifo_msg_full;
    CAN_FifoStatus->fifo_msg_overflow = can_reg_0x08.b.fifo_msg_overflow;
}

/**
 * @brief Sets TX message trigger by timestamp timer.
 *
 * @param[in] CANx Selected CAN peripheral.
 * @param[in] newState The state of TX trigger.
 * @param[in] trigger_timestamp_begin End of trigger time.
 * @param[in] close_offset Start of trigger time.
 */
void CAN_TxTriggerConfig(CAN_TypeDef *CANx, FunctionalState newState,
                         uint16_t trigger_timestamp_begin,
                         uint16_t close_offset)
{
    /* Check the parameters */
    assert_param(IS_FUNCTIONAL_STATE(newState));

    CAN_0x44_TYPE_TypeDef can_reg_0x44 = {.d32 = 0};

    if (newState == ENABLE)
    {
        can_reg_0x44.b.tx_trigger_en = ENABLE;
        can_reg_0x44.b.tx_trigger_begin = trigger_timestamp_begin;
        can_reg_0x44.b.tx_trigger_close_offset = close_offset;
    }
    else
    {
        can_reg_0x44.b.tx_trigger_en = DISABLE;
    }

    CANx->CAN_MB_TRIGGER = can_reg_0x44.d32;
}

/**
 * @brief Get can bus state.
 *
 * @param[in] CANx Selected CAN peripheral.
 *
 * @return The state of bus(CAN_BUS_STATE_ON or CAN_BUS_STATE_OFF).
 */
uint32_t CAN_GetBusState(CAN_TypeDef *CANx)
{
    CAN_0x04_TYPE_TypeDef can_reg_0x04 = {.d32 = CANx->CAN_STS};
    return ((can_reg_0x04.b.bus_on_state) ? CAN_BUS_STATE_ON : CAN_BUS_STATE_OFF);
}

/**
 * @brief Get message buffer ram state.
 *
 * @param[in] CANx Selected CAN peripheral.
 *
 * @return The state of message buffer ram(CAN_RAM_STATE_EXCHANGING or CAN_RAM_STATE_IDLE).
 */
uint32_t CAN_GetRamState(CAN_TypeDef *CANx)
{
    CAN_0x34C_TYPE_TypeDef can_reg_0x34c = {.d32 = CANx->CAN_RAM_CMD};
    return ((can_reg_0x34c.b.can_ram_start) ? CAN_RAM_STATE_EXCHANGING : CAN_RAM_STATE_IDLE);
}

/**
 * @brief Get message buffer TX done flag.
 *
 * @param[in] CANx Selected CAN peripheral.
 * @param[in] message_buffer_index CAN message buffer index.
 *
 * @return The flag of message buffer TX done.
 */
FlagStatus CAN_GetMBnTxDoneFlag(CAN_TypeDef *CANx, uint8_t message_buffer_index)
{
    CAN_0x38_TYPE_TypeDef can_reg_0x38 = {.d32 = CANx->CAN_TX_DONE};
    return (can_reg_0x38.b.can_tx_done & (1UL << message_buffer_index)) ? SET : RESET;
}

/**
 * @brief Clear message buffer TX done flag.
 *
 * @param[in] CANx Selected CAN peripheral.
 * @param[in] message_buffer_index CAN message buffer index.
 */
void CAN_ClearMBnTxDoneFlag(CAN_TypeDef *CANx, uint8_t message_buffer_index)
{
    CANx->CAN_TX_DONE = (1UL << message_buffer_index);
}

/**
 * @brief Get message buffer TX error flag.
 *
 * @param[in] CANx Selected CAN peripheral.
 * @param[in] message_buffer_index CAN message buffer index.
 *
 * @return The flag of message buffer TX error.
 */
FlagStatus CAN_GetMBnTxErrorFlag(CAN_TypeDef *CANx, uint8_t message_buffer_index)
{
    CAN_0x34_TYPE_TypeDef can_reg_0x34 = {.d32 = CANx->CAN_TX_ERROR_FLAG};
    return (can_reg_0x34.b.can_tx_error_flag & (1UL << message_buffer_index)) ? SET : RESET;
}

/**
 * @brief Clear message buffer TX error flag.
 *
 * @param[in] CANx Selected CAN peripheral.
 * @param[in] message_buffer_index CAN message buffer index.
 */
void CAN_ClearMBnTxErrorFlag(CAN_TypeDef *CANx, uint8_t message_buffer_index)
{
    CANx->CAN_TX_ERROR_FLAG = (1UL << message_buffer_index);
}

/**
 * @brief Get message buffer TX finish flag, it indicates the TX message in the message buffer finish sending.
 *
 * @param[in] CANx Selected CAN peripheral.
 * @param[in] message_buffer_index CAN message buffer index.
 *
 * @return The flag of message buffer TX finish.
 */
FlagStatus CAN_GetMBnStatusTxFinishFlag(CAN_TypeDef *CANx, uint8_t message_buffer_index)
{
    return (FlagStatus)(((CAN_0x100_0x13C_TYPE_TypeDef)(
                             CANx->CAN_MB0_15_STS[message_buffer_index])).b.can_msg_tx_done);
}

/**
 * @brief Get message buffer TX request flag, it indicates the TX message in buffer is pending for transmit.
 *
 * @param[in] CANx Selected CAN peripheral.
 * @param[in] message_buffer_index CAN message buffer index.
 *
 * @return The flag of message buffer TX request.
 */
FlagStatus CAN_GetMBnStatusTxReqFlag(CAN_TypeDef *CANx, uint8_t message_buffer_index)
{
    CAN_0x100_0x13C_TYPE_TypeDef can_reg_0x100_0x13c = {.d32 = CANx->CAN_MB0_15_STS[message_buffer_index]};
    return (FlagStatus)(can_reg_0x100_0x13c.b.can_msg_tx_req);
}

/**
 * @brief Get message buffer RX done flag.
 *
 * @param[in] CANx Selected CAN peripheral.
 * @param[in] message_buffer_index CAN message buffer index.
 *
 * @return The flag of message buffer RX done.
 */
FlagStatus CAN_GetMBnRxDoneFlag(CAN_TypeDef *CANx, uint8_t message_buffer_index)
{
    CAN_0x3C_TYPE_TypeDef can_reg_0x3c = {.d32 = CANx->CAN_RX_DONE};
    return (can_reg_0x3c.b.can_rx_done & (1UL << message_buffer_index)) ? SET : RESET;
}

/**
 * @brief Clear message buffer RX done flag.
 *
 * @param[in] CANx Selected CAN peripheral.
 * @param[in] message_buffer_index CAN message buffer index.
 */
void CAN_ClearMBnRxDoneFlag(CAN_TypeDef *CANx, uint8_t message_buffer_index)
{
    CANx->CAN_RX_DONE = (1UL << message_buffer_index);
}

/**
 * @brief Get message buffer RX valid flag, it indicates new message has been received in the message buffer.
 *
 * @param[in] CANx Selected CAN peripheral.
 * @param[in] message_buffer_index CAN message buffer index.
 *
 * @return The flag of message buffer RX valid.
 */
FlagStatus CAN_GetMBnStatusRxValidFlag(CAN_TypeDef *CANx, uint8_t message_buffer_index)
{
    CAN_0x100_0x13C_TYPE_TypeDef can_reg_0x100_0x13c = {.d32 = CANx->CAN_MB0_15_STS[message_buffer_index]};
    return (FlagStatus)(can_reg_0x100_0x13c.b.can_msg_rx_vld);
}

/**
 * @brief Get message buffer RX ready flag, it indicates the message buffer is ready for receiving a new message.
 *
 * @param[in] CANx Selected CAN peripheral.
 * @param[in] message_buffer_index CAN message buffer index.
 *
 * @return The flag of message buffer RX ready.
 */
FlagStatus CAN_GetMBnStatusRxReadyFlag(CAN_TypeDef *CANx, uint8_t message_buffer_index)
{
    CAN_0x100_0x13C_TYPE_TypeDef can_reg_0x100_0x13c = {.d32 = CANx->CAN_MB0_15_STS[message_buffer_index]};
    return (FlagStatus)(can_reg_0x100_0x13c.b.can_msg_rx_rdy);
}

/**
 * @brief Enable or disable can time stamp.
 *
 * @param[in] CANx Selected CAN peripheral.
 * @param[in] newState New state of the time stamp.
 */
void CAN_TimeStampConfig(CAN_TypeDef *CANx, FunctionalState newState)
{
    /* Check the parameters */
    assert_param(IS_FUNCTIONAL_STATE(newState));

    CAN_0x40_TYPE_TypeDef can_reg_0x40 = {.d32 = CANx->CAN_TIME_STAMP};
    can_reg_0x40.b.can_time_stamp_en = newState;
    CANx->CAN_TIME_STAMP = can_reg_0x40.d32;
}

/**
 * @brief Get time stamp count.
 *
 * @param[in] CANx Selected CAN peripheral.
 *
 * @return Time stamp count.
 */
uint16_t CAN_GetTimeStampCount(CAN_TypeDef *CANx)
{
    CAN_0x40_TYPE_TypeDef can_reg_0x40 = {.d32 = CANx->CAN_TIME_STAMP};
    return (can_reg_0x40.b.can_time_stamp);
}

/**
 * @brief Get RX DMA block size(word).
 *
 * @param[in] CANx Selected CAN peripheral.
 *
 * @return RX DMA block size.
 */
uint32_t CAN_GetRxDMAMsize(CAN_TypeDef *CANx)
{
    CAN_0x48_TYPE_TypeDef can_reg_0x48 = {.d32 = CANx->CAN_RXDMA_MSIZE};
    return (can_reg_0x48.b.can_rxdma_msize);
}

/**
 * @brief Get message buffer RX DMA enable flag.
 *
 * @param[in] CANx Selected CAN peripheral.
 * @param[in] message_buffer_index CAN message buffer index.
 *
 * @return The flag of message buffer RX DMA enable.
 */
FlagStatus CAN_GetMBnRxDMAEnFlag(CAN_TypeDef *CANx, uint8_t message_buffer_index)
{
    CAN_0x200_0x23C_TYPE_TypeDef can_reg_0x200_0x23c = {.d32 = CANx->CAN_MB0_15_CTRL[message_buffer_index]};
    return (FlagStatus)(can_reg_0x200_0x23c.b.can_msg_rxdma_en);
}

/**
 * @brief Set message buffer RX DMA enable.
 *
 * @param[in] CANx Selected CAN peripheral.
 * @param[in] message_buffer_index CAN message buffer index.
 * @param[in] newState New state of the message buffer RX DMA enable.
 */
void CAN_SetMBnRxDMAEnFlag(CAN_TypeDef *CANx, uint8_t message_buffer_index,
                           FunctionalState newState)
{
    /* Check the parameters */
    assert_param(IS_FUNCTIONAL_STATE(newState));

    CAN_0x200_0x23C_TYPE_TypeDef can_reg_0x200_0x23c = {.d32 = CANx->CAN_MB0_15_CTRL[message_buffer_index]};
    can_reg_0x200_0x23c.b.can_msg_rxdma_en = newState;
    CANx->CAN_MB0_15_CTRL[message_buffer_index] = can_reg_0x200_0x23c.d32;
}

/**
 * @brief Set test mode.
 *
 * @param[in] CANx Selected CAN peripheral.
 * @param[in] CAN_TestModeSel Test mode to set @ref CANTestModeSel_TypeDef.
 */
void CAN_SetTestMode(CAN_TypeDef *CANx, uint8_t CAN_TestModeSel)
{
    CAN_0x00_TYPE_TypeDef can_reg_0x00 = {.d32 = CANx->CAN_CTL};
    CAN_0x54_TYPE_TypeDef can_reg_0x54 = {.d32 = CANx->CAN_TEST};

    if (CAN_TEST_MODE_NONE == CAN_TestModeSel)
    {
        can_reg_0x00.b.test_mode_en = DISABLE;
    }
    else
    {
        can_reg_0x00.b.test_mode_en = ENABLE;
#if (CAN_SUPPORT_EXT_LOOPBACK == 1)
        can_reg_0x54.b.can_test_cfg = CAN_TestModeSel;
#else
        can_reg_0x54.b.can_silence_en = CAN_TestModeSel == CAN_TEST_MODE_SILENCE;
        can_reg_0x54.b.can_lpb_en = CAN_TestModeSel == CAN_TEST_MODE_INT_LOOPBACK;
#endif
    }

    CANx->CAN_CTL = can_reg_0x00.d32;
    CANx->CAN_TEST = can_reg_0x54.d32;
}

/**
 * @brief Enable or disable CAN auto-re-tx function.
 *
 * @param[in] CANx Selected CAN peripheral.
 * @param[in] NewState The state of CAN auto-re-tx function.
 */
void CAN_AutoReTxCmd(CAN_TypeDef *CANx, FunctionalState NewState)
{
    /* Check the parameters */
    assert_param(IS_FUNCTIONAL_STATE(NewState));

    CAN_0x00_TYPE_TypeDef can_reg_0x00 = {.d32 = CANx->CAN_CTL};
    can_reg_0x00.b.auto_re_tx_en = NewState;
    CANx->CAN_CTL = can_reg_0x00.d32;
}

/**
 * @brief Set can bit timing.
 *
 * @param[in] CANx Selected CAN peripheral.
 * @param[in] CAN_BitTiming Pointer to a CAN_0x0C_TYPE_TypeDef structure that
 *            contains the bit timing information for the specified CAN peripheral.
 */
void CAN_SetTiming(CAN_TypeDef *CANx, CAN_0x0C_TYPE_TypeDef *CAN_BitTiming)
{
    CANx->CAN_BIT_TIMING = CAN_BitTiming->d32;
}

/**
 * @brief Get error passive status.
 *
 * @param[in] CANx Selected CAN peripheral.
 *
 * @return The flag of error passive status.
 */
FlagStatus CAN_GetErrorPassiveStatus(CAN_TypeDef *CANx)
{
    CAN_0x30_TYPE_TypeDef can_reg_0x30 = {.d32 = CANx->CAN_ERR_CNT_STS};
    return can_reg_0x30.b.can_error_passive;
}

/**
 * @brief Get error warning status.
 *
 * @param[in] CANx Selected CAN peripheral.
 *
 * @return The flag of error warning status.
 */
FlagStatus CAN_GetErrorWarningStatus(CAN_TypeDef *CANx)
{
    CAN_0x30_TYPE_TypeDef can_reg_0x30 = {.d32 = CANx->CAN_ERR_CNT_STS};
    return can_reg_0x30.b.can_error_warning;
}

/**
 * @brief Get TX error counter.
 *
 * @param[in] CANx Selected CAN peripheral.
 *
 * @return The counter of TX error.
 */
int CAN_GetTxErrorCnt(CAN_TypeDef *CANx)
{
    CAN_0x30_TYPE_TypeDef can_reg_0x30 = {.d32 = CANx->CAN_ERR_CNT_STS};
    return can_reg_0x30.b.can_tec;
}

/**
 * @brief Get RX error counter.
 *
 * @param[in] CANx Selected CAN peripheral.
 *
 * @return The counter of RX error.
 */
int CAN_GetRxErrorCnt(CAN_TypeDef *CANx)
{
    CAN_0x30_TYPE_TypeDef can_reg_0x30 = {.d32 = CANx->CAN_ERR_CNT_STS};
    return can_reg_0x30.b.can_rec;
}

#if (CAN_SUPPORT_SLEEP_MODE == 1)
/**
 * @brief Check CAN sleep state.
 *
 * @param[in] CANx Selected CAN peripheral.
 *
 * @return The flag of CAN sleep state.
 */
FlagStatus CAN_CheckSleepStatus(CAN_TypeDef *CANx)
{
    CAN_0x50_TYPE_TypeDef can_reg_0x50 = {.d32 = CANx->CAN_SLEEP_MODE};
    return (can_reg_0x50.b.can_sleep_state);
}

/**
 * @brief Enable or disable CAN lower power clock.
 *
 * @param[in] CANx Selected CAN peripheral.
 * @param[in] newState Enable or disable CAN lower power clock.
 * @param[in] div Low power clock div @ref CANLowPowerClkDIV_TypeDef.
 */
void CAN_LowPowerClkCmd(CAN_TypeDef *CANx, FunctionalState newState, CANLowPowerClkDIV_TypeDef div)
{
    /* Check the parameters */
    assert_param(IS_FUNCTIONAL_STATE(newState));
    assert_param(IS_CAN_LOWER_CLK_DIV(div));

    CAN_0x50_TYPE_TypeDef can_reg_0x50 = {.d32 = CANx->CAN_SLEEP_MODE};

    if (newState == ENABLE)
    {
        CAN_LowPowerClkDIV(CANx, div);
        can_reg_0x50.b.can_lp_ck_en = 1;
        CANx->CAN_SLEEP_MODE = can_reg_0x50.d32;
    }
    else
    {
        can_reg_0x50.b.can_lp_ck_en = 0;
        CANx->CAN_SLEEP_MODE = can_reg_0x50.d32;
        CAN_LowPowerClkDIV(CANx, div);
    }
}

/**
 * @brief Config wake up pin fit function.
 *
 * @param[in] CANx Selected CAN peripheral.
 * @param[in] newState Enable or disable CAN wake up pin fit function.
 * @param[in] flt_length Config wake up pin fit length.
 *                       minimu value is 1. The unit is low power clock period.
 */
void CAN_SetWakeUpPinFltFunction(CAN_TypeDef *CANx, FunctionalState newState, uint8_t flt_length)
{
    /* Check the parameters */
    assert_param(IS_FUNCTIONAL_STATE(newState));

    CAN_0x50_TYPE_TypeDef can_reg_0x50 = {.d32 = CANx->CAN_SLEEP_MODE};

    if (newState == ENABLE)
    {
        if (flt_length < 1)
        {
            flt_length = 1;
        }
        can_reg_0x50.b.can_wakepin_flt_en = 1;
        can_reg_0x50.b.can_wakepin_flt_length = flt_length;
    }
    else
    {
        can_reg_0x50.b.can_wakepin_flt_en = 0;
    }

    CANx->CAN_SLEEP_MODE = can_reg_0x50.d32;
}

/**
 * @brief Request CAN to sleep mode.
 *
 * @param[in] CANx Selected CAN peripheral.
 */
void CAN_RequestToSleepMode(CAN_TypeDef *CANx)
{
    CAN_0x50_TYPE_TypeDef can_reg_0x50 = {.d32 = CANx->CAN_SLEEP_MODE};
    can_reg_0x50.b.can_sleep_req = 1;
    CANx->CAN_SLEEP_MODE = can_reg_0x50.d32;
}

/**
 * @brief Manual wake up CAN.
 *
 * @param[in] CANx Selected CAN peripheral.
 */
void CAN_ManualWakeup(CAN_TypeDef *CANx)
{
    CAN_0x50_TYPE_TypeDef can_reg_0x50 = {.d32 = CANx->CAN_SLEEP_MODE};
    can_reg_0x50.b.can_manual_wakeup = 1;
    CANx->CAN_SLEEP_MODE = can_reg_0x50.d32;
}
#endif

