/* Copyright Statement:
 *
 * (C) 2020  Airoha Technology Corp. All rights reserved.
 *
 * This software/firmware and related documentation ("Airoha Software") are
 * protected under relevant copyright laws. The information contained herein
 * is confidential and proprietary to Airoha Technology Corp. ("Airoha") and/or
 * its licensors. Without the prior written permission of Airoha and/or its
 * licensors, any reproduction, modification, use or disclosure of Airoha
 * Software, and information contained herein, in whole or in part, shall be
 * strictly prohibited. You may only use, reproduce, modify, or distribute (as
 * applicable) Airoha Software if you have agreed to and been bound by the
 * applicable license agreement with Airoha ("License Agreement") and been
 * granted explicit permission to do so within the License Agreement ("Permitted
 * User").  If you are not a Permitted User, please cease any access or use of
 * Airoha Software immediately. BY OPENING THIS FILE, RECEIVER HEREBY
 * UNEQUIVOCALLY ACKNOWLEDGES AND AGREES THAT AIROHA SOFTWARE RECEIVED FROM
 * AIROHA AND/OR ITS REPRESENTATIVES ARE PROVIDED TO RECEIVER ON AN "AS-IS"
 * BASIS ONLY. AIROHA EXPRESSLY DISCLAIMS ANY AND ALL WARRANTIES, EXPRESS OR
 * IMPLIED, INCLUDING BUT NOT LIMITED TO THE IMPLIED WARRANTIES OF
 * MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE OR NONINFRINGEMENT.
 * NEITHER DOES AIROHA PROVIDE ANY WARRANTY WHATSOEVER WITH RESPECT TO THE
 * SOFTWARE OF ANY THIRD PARTY WHICH MAY BE USED BY, INCORPORATED IN, OR
 * SUPPLIED WITH AIROHA SOFTWARE, AND RECEIVER AGREES TO LOOK ONLY TO SUCH
 * THIRD PARTY FOR ANY WARRANTY CLAIM RELATING THERETO. RECEIVER EXPRESSLY
 * ACKNOWLEDGES THAT IT IS RECEIVER'S SOLE RESPONSIBILITY TO OBTAIN FROM ANY
 * THIRD PARTY ALL PROPER LICENSES CONTAINED IN AIROHA SOFTWARE. AIROHA SHALL
 * ALSO NOT BE RESPONSIBLE FOR ANY AIROHA SOFTWARE RELEASES MADE TO RECEIVER'S
 * SPECIFICATION OR TO CONFORM TO A PARTICULAR STANDARD OR OPEN FORUM.
 * RECEIVER'S SOLE AND EXCLUSIVE REMEDY AND AIROHA'S ENTIRE AND CUMULATIVE
 * LIABILITY WITH RESPECT TO AIROHA SOFTWARE RELEASED HEREUNDER WILL BE, AT
 * AIROHA'S OPTION, TO REVISE OR REPLACE AIROHA SOFTWARE AT ISSUE, OR REFUND ANY
 * SOFTWARE LICENSE FEES OR SERVICE CHARGE PAID BY RECEIVER TO AIROHA FOR SUCH
 * AIROHA SOFTWARE AT ISSUE.
 */
#pragma once
#include <pthread.h>
#include <stdint.h>
#include <stdio.h>
#include <atomic>
#include <list>
#include <string>
namespace airoha {
namespace communicator {
enum SpiChip {
    SPI_CHIP_AG3335,
    SPI_CHIP_AG3352,
    SPI_CHIP_AG3353,
    SPI_CHIP_AG3365,
    SPI_CHIP_MAX,
};
enum SpiCmdCategory {
    SPI_CMD_CAT_APP = 0,
    SPI_CMD_CAT_DA = 1,
    SPI_CMD_CAT_BROM = 2,
    SPI_CMD_CAT_MAX,
};
struct SpiCommandTable {
    uint8_t powerOn = 0xAA;
    uint8_t powerOff = 0xAA;
    uint8_t readStatus = 0xAA;
    uint8_t writeStatus = 0xAA;
    uint8_t configRead = 0xAA;
    uint8_t configWrite = 0xAA;
    uint8_t read = 0xAA;
    uint8_t write = 0xAA;
    uint8_t configType = 0xAA;
};
struct SpiSubCommandTable {
    uint32_t configReadSlvTxData = 0xDEADBEEF;
    uint32_t configReadSlvRxSize = 0xDEADBEEF;
    uint32_t configReadSlvTxSize = 0xDEADBEEF;
    uint32_t configWriteSlvRxData = 0xDEADBEEF;
};
class SpiCommandTableManager {
 public:
    static const SpiCommandTable &getCommandTable(SpiChip chip,
                                                  SpiCmdCategory category);
    static const SpiSubCommandTable &getSubCommandTable(
        SpiChip chip, SpiCmdCategory category);

 private:
    static SpiCommandTable sCommandTables[SPI_CHIP_MAX][SPI_CMD_CAT_MAX];
    static SpiSubCommandTable sSubCommandTable[SPI_CHIP_MAX][SPI_CMD_CAT_MAX];
};
}  // namespace communicator
}  // namespace airoha