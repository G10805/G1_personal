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
#include "spi_command_table.h"
namespace airoha {
namespace communicator {
SpiCommandTable
    SpiCommandTableManager::sCommandTables[SPI_CHIP_MAX][SPI_CMD_CAT_MAX] = {
        {
            {0x04, 0x02, 0x06, 0x08, 0x0A, 0x0C, 0x81, 0x0E, 0x10},
            {0x0E, 0x0C, 0x0A, 0x08, 0x02, 0x04, 0x81, 0x06, 0x10},
            {0x0E, 0x0C, 0x0A, 0x08, 0x02, 0x04, 0x81, 0x06, 0x10},
        },
        {
            {0x04, 0x02, 0x06, 0x08, 0x0A, 0x0C, 0x81, 0x0E, 0x10},
            {0x0E, 0x0C, 0x0A, 0x08, 0x02, 0x04, 0x81, 0x06, 0x10},
            {0x0E, 0x0C, 0x0A, 0x08, 0x02, 0x04, 0x81, 0x06, 0x10},
        },
        {
            {0x04, 0x02, 0x06, 0x08, 0x0A, 0x0C, 0x81, 0x0E, 0x10},
            {0x0E, 0x0C, 0x0A, 0x08, 0x02, 0x04, 0x81, 0x06, 0x10},
            {0x0E, 0x0C, 0x0A, 0x08, 0x02, 0x04, 0x81, 0x06, 0x10},
        },
        {
            {0x24, 0x02, 0x06, 0x08, 0x0A, 0x0C, 0x81, 0x0E, 0x10},
            {0x66, 0x0C, 0x0A, 0x08, 0x02, 0x04, 0x81, 0x06, 0x18},
            {0x66, 0x0C, 0x0A, 0x08, 0x02, 0x04, 0x81, 0x06, 0x18},
        }};
SpiSubCommandTable
    SpiCommandTableManager::sSubCommandTable[SPI_CHIP_MAX][SPI_CMD_CAT_MAX] = {
        {{0x2000, 0x0004, 0x0008, 0x1000},
         {0x0, 0x1, 0x2, 0x55AA0000},
         {0x55AA0000, 0xFFFFFFFF, 0xFFFFFFFF, 0x55AA0000}},
        {{0x2000, 0x0004, 0x0008, 0x1000},
         {0x55AA0000, 0xFFFFFFFF, 0xFFFFFFFF, 0x55AA0000},
         {0x55AA0000, 0xFFFFFFFF, 0xFFFFFFFF, 0x55AA0000}},
        {{0x2000, 0x0004, 0x0008, 0x1000},
         {0x55AA0000, 0xFFFFFFFF, 0xFFFFFFFF, 0x55AA0000},
         {0x55AA0000, 0xFFFFFFFF, 0xFFFFFFFF, 0x55AA0000}},
        {{0x2000, 0x0004, 0x0008, 0x1000},
         {0x0, 0x1, 0x2, 0x55AA0000},
         {0x55AA0000, 0xFFFFFFFF, 0xFFFFFFFF, 0x55AA0000}}};
const SpiCommandTable& SpiCommandTableManager::getCommandTable(
    SpiChip chip, SpiCmdCategory category) {
    return sCommandTables[chip][category];
}
const SpiSubCommandTable& SpiCommandTableManager::getSubCommandTable(
    SpiChip chip, SpiCmdCategory category) {
    return sSubCommandTable[chip][category];
}
}  // namespace communicator
}  // namespace airoha
