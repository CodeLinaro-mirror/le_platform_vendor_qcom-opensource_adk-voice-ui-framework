/* Copyright (c) 2018, The Linux Foundation. All rights reserved.

Redistribution and use in source and binary forms, with or without
modification, are permitted provided that the following conditions are
met:
    * Redistributions of source code must retain the above copyright
      notice, this list of conditions and the following disclaimer.
    * Redistributions in binary form must reproduce the above
      copyright notice, this list of conditions and the following
      disclaimer in the documentation and/or other materials provided
      with the distribution.
    * Neither the name of The Linux Foundation nor the names of its
      contributors may be used to endorse or promote products derived
      from this software without specific prior written permission.

THIS SOFTWARE IS PROVIDED "AS IS" AND ANY EXPRESS OR IMPLIED
WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE IMPLIED WARRANTIES OF
MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE AND NON-INFRINGEMENT
ARE DISCLAIMED.  IN NO EVENT SHALL THE COPYRIGHT OWNER OR CONTRIBUTORS
BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR
CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF
SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR
BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY,
WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE
OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN
IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE. */

/*************************************************************
 *  @file    VoiceUIIntentManagerMockReceiver.h
 *  @brief   brief description
 *
 *  DESCRIPTION
 *    description
 ***************************************************************/

#ifndef META_QTI_QSAP_PROP_RECIPES_VOICE_UI_FRAMEWORK_CODE_VOICEUIFRAMEWORK_INTENTMANAGER_TEST_VOICEUIINTENTMANAGERMOCKRECEIVER_H_
#define META_QTI_QSAP_PROP_RECIPES_VOICE_UI_FRAMEWORK_CODE_VOICEUIFRAMEWORK_INTENTMANAGER_TEST_VOICEUIINTENTMANAGERMOCKRECEIVER_H_

#include <iostream>
#include <memory>
#include "IntentManager/IPCDefines.h"
#include "IntentManager/IntentManagerEvent.h"
#include "adk/ipc/servicelistener.h"

using voiceUIFramework::voiceUIIntentManager::IntentManagerEvent;

namespace voiceUIFramework {
namespace voiceUIIntentManagerMocks {

class GtestMockReceiver final : public adk::ipc::Listener {
 public:
  // Needed by resolve_service_on_bus()
  typedef std::shared_ptr<GtestMockReceiver> Ptr;

  // For Sync between StartSignalListeners, rx callbacks and gtest main
  std::mutex mtx;
  std::condition_variable cv;
  bool ready = false;

  //Message Signal Payload Place Holders
  AdkMessageSignalPayload last_message_signal_payload;

  GtestMockReceiver();

  inline void GtestMockReceiverWaitForDbus() {
    std::unique_lock<std::mutex> lck(mtx);
    ready = false;
    while (!ready)
      cv.wait(lck);
  }

  inline void GtestMockReceiverSignalDbusReady() {
    std::unique_lock<std::mutex> lck(mtx);
    ready = true;
    cv.notify_all();
  }

  bool StartSignalListeners() override;
};

}  // namespace voiceUIIntentManagerMocks
}  // namespace voiceUIFramework
#endif  // META_QTI_QSAP_PROP_RECIPES_VOICE_UI_FRAMEWORK_CODE_VOICEUIFRAMEWORK_INTENTMANAGER_TEST_VOICEUIINTENTMANAGERMOCKRECEIVER_H_
