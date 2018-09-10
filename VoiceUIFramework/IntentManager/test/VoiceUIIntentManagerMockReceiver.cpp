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
 *  @file    VoiceUIIntentManagerMockReceiver.cpp
 *  @brief   brief description
 *
 *  DESCRIPTION
 *    description
 ***************************************************************/

#include "VoiceUIIntentManagerMockReceiver.h"
#include <syslog.h>

namespace voiceUIFramework {
namespace voiceUIIntentManagerMocks {

using adk::ipc::Listener;
using std::string;

GtestMockReceiver::GtestMockReceiver()
    : adk::ipc::Listener("com.qti.adk.gtest-mock.client") {
  syslog(LOG_INFO, "GtestMockReceiver::GtestMockReceiver Constructor");
}

// Lambda function updates the last_message_signal_payload
// It also signals gtest waiting for response from dbus

bool GtestMockReceiver::StartSignalListeners() {
  syslog(LOG_INFO, "GtestMockReceiver::StartSignalListeners - Running...");

  // TODO (kshriniv): Spawn a observer thread that signals GtestMockReceiverSignalDbusReady after
  // time out of 10sec, this is for the program to exit when the intended message is not received

  // Register for message signals for "LED" namespace
  DBusMatchRuleArgs match_arg_message_led_namespace{{0, NAMESPACE_LED_MANAGER}};

  ListenMessageSignalWithArgs(
      [this](AdkMessageSignalPayload msg) {
        this->last_message_signal_payload = msg;
        this->GtestMockReceiverSignalDbusReady();
      },
      match_arg_message_led_namespace);

  // Listen for Audio msg signals
  DBusMatchRuleArgs match_arg_message_audio_namespace{{0, NAMESPACE_AUDIO_MANAGER}};
  ListenMessageSignalWithArgs(
      [this](AdkMessageSignalPayload msg) {
        //DO not listen to Audio Manager update messages
        std::string message = std::get<1>(msg).c_str();
        if (message.compare(SIGNAL_AUDIO_VOLUME_UPDATED) && message.compare(SIGNAL_AUDIO_MUTE_UPDATED) && message.compare(SIGNAL_AUDIO_PLAYER_STATUS_UPDATE)) {
          this->last_message_signal_payload = msg;
          this->GtestMockReceiverSignalDbusReady();
        }
      },
      match_arg_message_audio_namespace);

  // Listen to Connection Manager msg Signals
  DBusMatchRuleArgs match_arg_message_connmgr_namespace{{0, NAMESPACE_CONNECITVITY_MANAGER}};
  ListenMessageSignalWithArgs(
      [this](AdkMessageSignalPayload msg) {
        this->last_message_signal_payload = msg;
        this->GtestMockReceiverSignalDbusReady();
      },
      match_arg_message_connmgr_namespace);

  DBusMatchRuleArgs match_arg_message_voiceui_namespace{{0, NAMESPACE_VOICEUI}};

  ListenMessageSignalWithArgs(
      [this](AdkMessageSignalPayload msg) {
        std::string message = std::get<1>(msg).c_str();
        //Ignore SIGNAL_VOICEUI_EVENT for unit tests, since its just a notification event
        if (message.compare(SIGNAL_VOICEUI_EVENT)) {
          this->last_message_signal_payload = msg;
          this->GtestMockReceiverSignalDbusReady();
        }
      },
      match_arg_message_voiceui_namespace);

  GtestMockReceiverSignalDbusReady();
  return true;
}
}  // namespace voiceUIIntentManagerMocks
}  // namespace voiceUIFramework
