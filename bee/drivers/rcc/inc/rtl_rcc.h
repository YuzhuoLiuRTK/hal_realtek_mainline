/*
 * Copyright (c) 2026, Realtek Semiconductor Corporation
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#ifndef RTL_RCC_H
#define RTL_RCC_H

#ifdef __cplusplus
extern "C" {
#endif

#include "utils/rtl_utils.h"
#if defined (CONFIG_SOC_SERIES_RTL87X2G)
#include "rcc/src/device/rtl87x2g/rtl_rcc_def.h"
#elif defined (CONFIG_SOC_SERIES_RTL87X2J)
#include "rcc/src/device/rtl87x2j/rtl_rcc_def.h"
#elif defined (CONFIG_SOC_SERIES_RTL87X3J)
#include "rcc/src/device/rtl87x3j/rtl_rcc_def.h"
#elif defined (CONFIG_SOC_SERIES_RTL87X3K)
#include "rcc/src/device/rtl87x3k/rtl_rcc_def.h"
#endif

/**
 * @defgroup RCC_DRIVER Driver
 * @ingroup RCC
 * @brief Reset and Clock Control (RCC) driver.
 * @{
 */

/**
 * @defgroup    Clock_Divider Clock Divider
  * @brief Clock Divider.
 * @{
 */
typedef enum
{
    CLOCK_DIV_1,    /**< The RCC clock divider is set to 1. */
    CLOCK_DIV_2,    /**< The RCC clock divider is set to 2. */
    CLOCK_DIV_4,    /**< The RCC clock divider is set to 4. */
    CLOCK_DIV_8,    /**< The RCC clock divider is set to 8. */
    CLOCK_DIV_16,   /**< The RCC clock divider is set to 16. */
    CLOCK_DIV_32,   /**< The RCC clock divider is set to 32. */
    CLOCK_DIV_40,   /**< The RCC clock divider is set to 40. */
    CLOCK_DIV_64,   /**< The RCC clock divider is set to 64. */
} RCCClockDiv_Typedef;

/** @brief Check if the input parameter is valid. @hideinitializer */
#define IS_DIV(DIV)   (((DIV) == CLOCK_DIV_1) || \
                       ((DIV) == CLOCK_DIV_2) || \
                       ((DIV) == CLOCK_DIV_4) || \
                       ((DIV) == CLOCK_DIV_8) || \
                       ((DIV) == CLOCK_DIV_16) || \
                       ((DIV) == CLOCK_DIV_32) || \
                       ((DIV) == CLOCK_DIV_40) || \
                       ((DIV) == CLOCK_DIV_64))

/** @} */ /* End of group Clock_Divider */

#if (RCC_SUPPORT_AUTO_CLOCK == 0)
/**
 * @brief  Enable or disable the APB peripheral clock.
 *
 * @param[in] APBPeriph Specifies the APB peripheral to gates its clock.
 *            This parameter can refer to @ref APB_Peripheral_Func.
 * @param[in] APBPeriph_Clock Specifies the APB peripheral clock config.
 *            This parameter can refer to @ref APB_Peripheral_Clock (must be the same with APBPeriph).
 * @param[in] NewState New state of the specified peripheral clock.
 *            This parameter can be one of the following values:
 *            - ENABLE: Enable the specified peripheral clock.
 *            - DISABLE: Disable the specified peripheral clock.
 *
 * <b>Example usage</b>
 * @code{.c}
 *
 * void driver_spi_init(void)
 * {
 *     RCC_PeriphClockCmd(APBPeriph_SPI0, APBPeriph_SPI0_CLOCK, ENABLE);
 * }
 * @endcode
 */
void RCC_PeriphClockCmd(uint32_t APBPeriph, uint32_t APBPeriph_Clock, FunctionalState NewState);
#endif

/**
 * @brief  Enable or disable the APB peripheral.
 *
 * @param[in] APBPeriph Specifies the APB peripheral.
 *            This parameter can refer APB Peripheral.
 * @param[in] NewState New state of the specified peripheral.
 *            This parameter can be one of the following values:
 *            - ENABLE: Enable the specified peripheral.
 *            - DISABLE: Disable the specified peripheral.
 *
 * @note   On RTL87x3K the peripheral function enable is always on: ENABLE does
 *         nothing, and DISABLE resets the peripheral (same as RCC_ClockReset()).
 */
void RCC_ClockCmd(uint32_t APBPeriph, FunctionalState NewState);

#if (RCC_SUPPORT_AUTO_CLOCK == 0)
/**
 * @brief  Enable or disable the specified APB peripheral clock.
 *
 * @param[in] APBPeriph_Clock Specifies the APB peripheral to gates its clock.
 *            This parameter can refer APB Peripheral.
 * @param[in] NewState New state of the specified APB peripheral clock.
 *            This parameter can be one of the following values:
 *            - ENABLE: Enable the specified APB peripheral clock.
 *            - DISABLE: Disable the specified APB peripheral clock.
 */
void RCC_PeriClockConfig(uint32_t APBPeriph_Clock, FunctionalState NewState);
#endif

#if (RCC_SUPPORT_CLOCKGATECMD_API == 1)
/**
 * @brief  Enable or disable the specified RCC Clock Source Gating.
 *
 * @param[in] ClockGate Specifies the clock source to gate.
 *            This parameter can be one of the following values:
 *            - CLOCK_GATE_5M: 5M clock source for ADC and KEYSCAN.
 *            - CLOCK_GATE_10M: 10M clock source for bluewiz.
 *            - CLOCK_GATE_20M: 20M clock source for 2wssi and QDEC.
 * @param[in] NewState New state of the specified RCC Clock Source.
 *            This parameter can be one of the following values:
 *            - ENABLE: Enable the specified RCC Clock Source.
 *            - DISABLE: Disable the specified RCC Clock Source.
 *
 * <b>Example usage</b>
 * @code{.c}
 *
 * void driver_xx_init(void)
 * {
 *     RCC_ClockGateCmd(CLOCK_GATE_5M, ENABLE);
 * }
 * @endcode
 */
extern void RCC_ClockGateCmd(uint32_t ClockGate, FunctionalState NewState);
#endif

#if (RCC_SUPPORT_CLOCKRESET_API == 1)
/**
 * @brief  Trigger the function reset of the specified peripheral.
 *
 * @details The reset bit is write-auto-clear: the hardware asserts the reset
 *          and clears the bit itself, so this is a one-shot and the caller
 *          does not need to release it.
 *
 * @param[in] Reset Specifies the peripheral to reset.
 *            This parameter can refer to @ref RCC_PERIPH_RESET.
 *
 * <b>Example usage</b>
 * @code{.c}
 *
 * void driver_uart0_init(void)
 * {
 *     RCC_ClockReset(UART0_RESET);
 * }
 * @endcode
 */
void RCC_ClockReset(uint32_t Reset);
#endif

/** @} */ /* End of group RCC_DRIVER */

#ifdef __cplusplus
}
#endif

#endif /* RTL_RCC_H */

