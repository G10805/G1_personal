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
#include "time_sync_controller.h"
#include <mutex>
#include "native_time.h"
#define MAX_TIMESYNC_INTERVAL_MS (10000)
#define MAX_TIMESYNC_EVENT_NUMS (100)
#define MAX_RESPONSE_DUATION_MS (800)
void TimeSyncController::recordWakeupTimestamp(int64_t boottimeMs) {
    std::lock_guard<std::mutex> locker(mMutex);
    bool needClear = false;
    int64_t time = 0;
    if (boottimeMs == -1) {
        time = airoha::native::elapsedRealtime();
    } else {
        time = boottimeMs;
    }
    TimeEvent event;
    event.wakeupTimeMs = time;
    if (mEvents.size() > 0) {
        if (mEvents.size() > MAX_TIMESYNC_EVENT_NUMS) {
            needClear = true;
        }
        if (time < mEvents.back().wakeupTimeMs ||
            (time - mEvents.back().wakeupTimeMs > MAX_TIMESYNC_INTERVAL_MS)) {
            needClear = true;
        }
    }
    if (needClear) {
        clear();
    }
    mEvents.push_back(event);
}
void TimeSyncController::recordWakeupRemoteTimestamp(
    uint32_t responseTimestamp) {
    std::lock_guard<std::mutex> locker(mMutex);
    int64_t time = airoha::native::elapsedRealtime();
    int64_t lastResponseTime = -1;
    if (mEvents.size()) {
        std::list<TimeEvent>::reverse_iterator rit = mEvents.rbegin();
        for (; rit != mEvents.rend(); rit++) {
            if (rit->remoteTimeMs != -1) {
                lastResponseTime = rit->remoteTimeMs;
            }
        }
    }
    if (responseTimestamp < lastResponseTime) {
        clear();
    }
    for (auto &e : mEvents) {
        if (e.remoteTimeMs == -1 && e.wakeupTimeMs < time &&
            (time - e.wakeupTimeMs < MAX_RESPONSE_DUATION_MS)) {
            e.remoteTimeMs = responseTimestamp;
            e.responseTimeMs = time;
            e.chipRemoteTimeMs = responseTimestamp;
            e.valid = true;
            e.type = TimeEvent::EVENT_TYPE_SYSTEM_TICK;
        }
    }
}
void TimeSyncController::recordTow(int32_t towMs) {
    std::lock_guard<std::mutex> locker(mMutex);
    int64_t time = airoha::native::elapsedRealtime();
    for (auto &e : mEvents) {
        if (e.towMs == -1 && e.wakeupTimeMs < time &&
            (time - e.wakeupTimeMs < MAX_RESPONSE_DUATION_MS)) {
            e.towMs = towMs;
            e.responseTimeMs = time;
            e.valid = true;
            e.type = TimeEvent::EVENT_TYPE_TOW;
        }
    }
}
size_t TimeSyncController::retriveTimeSyncEvent(TimeEvent *dest,
                                                size_t capacity) {
    std::lock_guard<std::mutex> locker(mMutex);
    size_t i = 0;
    size_t pos = 0;
    size_t lastPosition = 0;
    for (const auto &e : mEvents) {
        pos++;
        if (e.valid) {
            if (i < capacity) {
                dest[i] = e;
                i++;
                lastPosition = pos;
            }
            if (i >= capacity) break;
        }
    }
    for (; lastPosition > 0; lastPosition--) {
        mEvents.pop_front();
    }
    return i;
}
void TimeSyncController::reset() { clear(); }
void TimeSyncController::clear() { mEvents.clear(); }
