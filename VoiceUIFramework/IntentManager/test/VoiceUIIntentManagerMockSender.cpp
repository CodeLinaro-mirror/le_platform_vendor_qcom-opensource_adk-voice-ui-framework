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

#include <map>
#include <string>
#include <tuple>

#include <IntentManager/IPCDefines.h>
#include "adk/ipc/servicefactory.h"
#include "test/VoiceUIIntentManagerMockSender.h"

namespace voiceUIFramework {
namespace voiceUIIntentManagerMocks {

using adk::ipc::Emitter;
using std::string;

#define MAKE_MESSAGE_SIGNALS(...) \
  messageSignals.push_back(make_SenderTestData(__VA_ARGS__));

GtestMockSenderService::GtestMockSenderService()
    : Emitter(
          "com.qti.adk.gtest-mock.server") {
  // Populate the valid message signals to Test
  MAKE_MESSAGE_SIGNALS(NAMESPACE_BUTTON_MANAGER, SIGNAL_BUTTON_PRESSED, VARIANT_NAME_BUTTON_ID, VARIANT_VALUE_BUTTON_VOLUP, IntentManagerEvent::VOL_UP_EVENT);
  MAKE_MESSAGE_SIGNALS(NAMESPACE_BUTTON_MANAGER, SIGNAL_BUTTON_PRESSED, VARIANT_NAME_BUTTON_ID, VARIANT_VALUE_BUTTON_VOLDOWN, IntentManagerEvent::VOL_DOWN_EVENT);
  MAKE_MESSAGE_SIGNALS(NAMESPACE_BUTTON_MANAGER, SIGNAL_BUTTON_PRESSED, VARIANT_NAME_BUTTON_ID, VARIANT_VALUE_BUTTON_VOLMUTE, IntentManagerEvent::MUTE_EVENT);
  MAKE_MESSAGE_SIGNALS(NAMESPACE_BUTTON_MANAGER, SIGNAL_BUTTON_PRESSED, VARIANT_NAME_BUTTON_ID, VARIANT_VALUE_BUTTON_MIC_MUTE, IntentManagerEvent::MIC_MUTE_EVENT);
  MAKE_MESSAGE_SIGNALS(NAMESPACE_BUTTON_MANAGER, SIGNAL_BUTTON_PRESSED, VARIANT_NAME_BUTTON_ID, VARIANT_VALUE_BUTTON_TAP, IntentManagerEvent::TAP_BUTTON_COMMAND);

  // TODO(kshriniv) Add Other Message Signals implemented by Intent Manager
}

void GtestMockSenderService::GtestMockSenderEmitMessageSignal(const string& a0,
    const string& a1, const string& name, const string& value) {
  std::map<std::string, AdkVariant> map1;
  map1[name] = AdkVariant::encode<std::string>(value);
  auto arg_br = std::make_tuple(a0, a1, map1);
  // Note that the map payload cannot be printed out once encoded in the
  // variant and emitted as it is emptied from the map
  std::cout << "senderthread_ -> emitted AdkMessage signal with arguments "
            << std::get<0>(arg_br) << " " << std::get<1>(arg_br) << " "
            << std::endl;
  EmitMessageSignal(arg_br);
}

void GtestMockSenderService::GtestMockSenderEmitMessageSignal(double volume) {
  std::map<std::string, AdkVariant> map1;
  map1[VARIANT_NAME_VOLUME_LEVEL] = AdkVariant::encode<double>(volume);
  auto arg_br = std::make_tuple(NAMESPACE_AUDIO_MANAGER, SIGNAL_AUDIO_VOLUME_UPDATED, map1);
  // Note that the map payload cannot be printed out once encoded in the
  // variant and emitted as it is emptied from the map
  std::cout << "senderthread_ -> emitted AdkMessage signal with arguments "
            << std::get<0>(arg_br) << " " << std::get<1>(arg_br) << " "
            << std::endl;
  EmitMessageSignal(arg_br);
}

void GtestMockSenderService::GtestMockSenderEmitMessageSignal(bool mutestate) {
  std::map<std::string, AdkVariant> map1;
  map1[VARIANT_NAME_MUTE] = AdkVariant::encode<bool>(mutestate);
  auto arg_br = std::make_tuple(NAMESPACE_AUDIO_MANAGER, SIGNAL_AUDIO_MUTE_UPDATED, map1);
  // Note that the map payload cannot be printed out once encoded in the
  // variant and emitted as it is emptied from the map
  std::cout << "senderthread_ -> emitted AdkMessage signal with arguments "
            << std::get<0>(arg_br) << " " << std::get<1>(arg_br) << " "
            << std::endl;
  EmitMessageSignal(arg_br);
}

// Override
bool GtestMockSenderService::StartServerService() {
  GtestMockSenderSignalDbusReady();
  return true;
}
}  // namespace voiceUIIntentManagerMocks
}  // namespace voiceUIFramework
