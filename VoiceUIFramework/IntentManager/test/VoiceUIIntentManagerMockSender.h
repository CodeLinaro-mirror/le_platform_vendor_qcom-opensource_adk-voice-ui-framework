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
 *  @file    VoiceUIIntentManagerMocks.h
 *  @brief   brief description
 *
 *  DESCRIPTION
 *    description
 ***************************************************************/
#ifndef META_QTI_QSAP_PROP_RECIPES_VOICE_UI_FRAMEWORK_CODE_VOICEUIFRAMEWORK_INTENTMANAGER_TEST_VOICEUIINTENTMANAGERMOCKSENDER_H_
#define META_QTI_QSAP_PROP_RECIPES_VOICE_UI_FRAMEWORK_CODE_VOICEUIFRAMEWORK_INTENTMANAGER_TEST_VOICEUIINTENTMANAGERMOCKSENDER_H_

#include <condition_variable>  // std::condition_variable
#include <memory>
#include <mutex>  // std::mutex, std::unique_lock
#include <string>
#include <thread>  // std::thread
#include <vector>

#include "IntentManager/IntentManagerEvent.h"
#include "adk/ipc/serviceemitter.h"

using voiceUIFramework::voiceUIIntentManager::IntentManagerEvent;

namespace voiceUIFramework {
namespace voiceUIIntentManagerMocks {
class GtestMockSenderService final : public adk::ipc::Emitter {
 public:
  // Needed by announce_service_on_bus()
  typedef std::shared_ptr<GtestMockSenderService> Ptr;
  // For Sync between StartServerService and gtest main
  std::mutex mtx;
  std::condition_variable cv;
  bool ready = false;

  struct SenderTestData {
    // Arg0-Emitter NameSpace or Destination name space
    std::string a0;
    // Arg0-Signal name (message signal name)
    std::string a1;
    std::string name;
    std::string value;
    IntentManagerEvent Intent;
  };

  std::vector<SenderTestData> messageSignals;


 public:
  GtestMockSenderService();

  inline void GtestMockSenderWaitForDbus() {
    std::unique_lock<std::mutex> lck(mtx);
    while (!ready)
      cv.wait(lck);
  }

  inline void GtestMockSenderSignalDbusReady() {
    std::unique_lock<std::mutex> lck(mtx);
    ready = true;
    cv.notify_all();
  }

  inline SenderTestData make_SenderTestData(const std::string& a0,
      const std::string& a1, const std::string& name,
      const std::string& value, const IntentManagerEvent& Intent) {
    SenderTestData data;
    data.a0 = a0;
    data.a1 = a1;
    data.name = name;
    data.value = value;
    data.Intent = Intent;
    return data;
  }

  void GtestMockSenderEmitMessageSignal(const std::string& a0,
      const std::string&, const std::string&, const std::string&);
  void GtestMockSenderEmitMessageSignal(double volume);
  void GtestMockSenderEmitMessageSignal(bool mute);

 private:
  // From adk::ipc::Emitter
  bool StartServerService() override;
};

}  // namespace voiceUIIntentManagerMocks
}  // namespace voiceUIFramework

#endif  // META_QTI_QSAP_PROP_RECIPES_VOICE_UI_FRAMEWORK_CODE_VOICEUIFRAMEWORK_INTENTMANAGER_TEST_VOICEUIINTENTMANAGERMOCKSENDER_H_
