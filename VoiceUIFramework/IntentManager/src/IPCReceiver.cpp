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
 *  @file    IPCReceiver.cpp
 *  @brief   brief description
 *
 *  DESCRIPTION
 *    description
 ***************************************************************/

#include <IntentManager/IPCDefines.h>
#include <IntentManager/IPCReceiver.h>

namespace voiceUIFramework {
namespace voiceUIIntentManager {

IPCReceiver::IPCReceiver()
    : adk::ipc::Listener("com.qti.adk.voiceui-intent.client"),
      intent_{IntentManagerEvent::UNKNOWN_INTENT} {
  syslog(LOG_INFO, "IPCReceiver::IPCReceiver - IPCReceiver Built!");

  // Message Signals Directed to VoiceUI
  voice_ui_messages_.emplace(SIGNAL_BUTTON_TAP_AVS,
                             &voiceUIFramework::voiceUIIntentManager::
                                 IPCReceiver::HandleVoiceUIIntent);
  voice_ui_messages_.emplace(SIGNAL_BUTTON_TAP_QCASR,
                             &voiceUIFramework::voiceUIIntentManager::
                                 IPCReceiver::HandleVoiceUIIntent);
  voice_ui_messages_.emplace(SIGNAL_START_ONBOARD,
                             &voiceUIFramework::voiceUIIntentManager::
                                 IPCReceiver::HandleVoiceUIIntent);

  voice_ui_messages_.emplace(SIGNAL_VOICEUI_STATUS,
                             &voiceUIFramework::voiceUIIntentManager::
                                 IPCReceiver::HandleVoiceUIIntent);
  voice_ui_messages_.emplace(SIGNAL_SET_DEFAULT_CLIENT,
                             &voiceUIFramework::voiceUIIntentManager::
                                 IPCReceiver::HandleVoiceUIIntent);
  voice_ui_messages_.emplace(SIGNAL_SET_MODULAR_CLIENT_PROPS,
                             &voiceUIFramework::voiceUIIntentManager::
                                 IPCReceiver::HandleVoiceUIIntent);

  // Message Signals broadcasted for all components
  other_adk_messages_.emplace(SIGNAL_BUTTON_PRESSED,
                              &voiceUIFramework::voiceUIIntentManager::
                                  IPCReceiver::HandleOtherAdkMessageSignal);
  other_adk_messages_.emplace(SIGNAL_AUDIO_VOLUME_UPDATED,
                              &voiceUIFramework::voiceUIIntentManager::
                                  IPCReceiver::HandleOtherAdkMessageSignal);
  other_adk_messages_.emplace(SIGNAL_AUDIO_MUTE_UPDATED,
                              &voiceUIFramework::voiceUIIntentManager::
                                  IPCReceiver::HandleOtherAdkMessageSignal);

  // Create MAP of ADK message Signals to Intents
  ipc_signal_to_intent_map_[SIGNAL_BUTTON_PRESSED] =
      IntentManagerEvent::MIC_MUTE_EVENT;
  ipc_signal_to_intent_map_[SIGNAL_BUTTON_PRESSED] =
      IntentManagerEvent::TAP_BUTTON_COMMAND;
  // For DEMO Integration
  ipc_signal_to_intent_map_[SIGNAL_BUTTON_TAP_AVS] =
      IntentManagerEvent::TAP_BUTTON_COMMAND_AVS;
  ipc_signal_to_intent_map_[SIGNAL_BUTTON_TAP_QCASR] =
      IntentManagerEvent::TAP_BUTTON_COMMAND_QCASR;
  // For DEMO Integration
  ipc_signal_to_intent_map_[SIGNAL_START_ONBOARD] =
      IntentManagerEvent::ONBOARDING_REQUESTED;

  ipc_signal_to_intent_map_[SIGNAL_VOICEUI_STATUS] =
      IntentManagerEvent::VOICEUI_STATUS;
  ipc_signal_to_intent_map_[SIGNAL_SET_DEFAULT_CLIENT] =
      IntentManagerEvent::SET_DEFAULT_CLIENT;
  ipc_signal_to_intent_map_[SIGNAL_SET_MODULAR_CLIENT_PROPS] =
      IntentManagerEvent::SET_MODULAR_CLIENT_PROPS;

  // Events from Audio Manager
  ipc_signal_to_intent_map_[SIGNAL_AUDIO_VOLUME_UPDATED] =
      IntentManagerEvent::VOL_UPDATED_EVENT;
  ipc_signal_to_intent_map_[SIGNAL_AUDIO_MUTE_UPDATED] =
      IntentManagerEvent::MUTE_UPDATED_EVENT;
}

IPCReceiver::~IPCReceiver() { syslog(LOG_INFO, "IPCReceiver::~IPCReceiver"); }

bool IPCReceiver::StartSignalListeners() {
  syslog(LOG_INFO, "IPCReceiver::StartSignalListeners - Running...");

  // Register for message signals for "Voiceui" namespace
  for (std::map<std::string, msgSignalHandler_>::iterator it =
           voice_ui_messages_.begin();
       it != voice_ui_messages_.end(); ++it) {
    DBusMatchRuleArgs match_arg_voiceui_namespace{{0, NAMESPACE_VOICEUI},
                                                  {1, it->first}};

    // Register handler for this particular signal
    ListenMessageSignalWithArgs(
        [this](AdkMessageSignalPayload msg) {
          // process message signal
          syslog(LOG_INFO,
                 "AdkMessage (Voiceui) has been received with argument: %s %s",
                 std::get<0>(msg).c_str(), std::get<1>(msg).c_str());

          auto iter = voice_ui_messages_.find(std::get<1>(msg));
          if (iter == voice_ui_messages_.end()) {
            // not found
          } else {
            (this->*iter->second)(msg);
          }
        },
        match_arg_voiceui_namespace);
  }

  for (std::map<std::string, msgSignalHandler_>::iterator it =
           other_adk_messages_.begin();
       it != other_adk_messages_.end(); ++it) {
    // Register Handler for Message Signals for our Interest
    DBusMatchRuleArgs match_arg_all_other_namespaces{{1, it->first}};

    // Register handler for this particular signal
    ListenMessageSignalWithArgs(
        [this](AdkMessageSignalPayload msg) {
          syslog(LOG_INFO,
                 "AdkMessageSignal has been received with argument: %s %s",
                 std::get<0>(msg).c_str(), std::get<1>(msg).c_str());

          auto iter = other_adk_messages_.find(std::get<1>(msg));
          if (iter == other_adk_messages_.end()) {
            // not found
          } else {
            (this->*iter->second)(msg);
          }
        },
        match_arg_all_other_namespaces);
  }

  return true;
}

void IPCReceiver::AddObserver(std::shared_ptr<IntentObserver> intent_observer) {
  intent_observer_ = intent_observer;
}

void IPCReceiver::HandleVoiceUIIntent(AdkMessageSignalPayload &msg) {
  syslog(LOG_INFO, "IPCReceiver::HandleVoiceUIIntent");

  auto ipc_namespace = std::get<0>(msg);
  auto ipc_msg = std::get<1>(msg);
  auto name_value_map = std::get<2>(msg);
  IntentManagerEvent intent_ = IntentManagerEvent::UNKNOWN_INTENT;
  IntentManagerEventExtended intent_ext_;

  syslog(LOG_INFO, "IPCReceiver::HandleVoiceUIIntent - payload_map = %s",
         ipc_msg.c_str());

  std::map<std::string, IntentManagerEvent>::iterator it =
      ipc_signal_to_intent_map_.find(ipc_msg);
  if (it != ipc_signal_to_intent_map_.end()) {
    // Found that there is a matching Intent to the signal, process further
    switch (IpcSignalHash(ipc_msg.c_str())) {
      // For DEMO Integration
      case IpcSignalHash(SIGNAL_BUTTON_TAP_AVS):
        syslog(LOG_DEBUG, "SIGNAL_BUTTON_TAP_AVS");
        if (IpcSignalHash(NAMESPACE_VOICEUI) !=
            IpcSignalHash(ipc_namespace.c_str())) {
          break;
        }
        intent_ = it->second;
        syslog(LOG_DEBUG, "SIGNAL_BUTTON_TAP_AVS - Intent_ = %s",
               IntentManagerEventToString(intent_).c_str());
        if (name_value_map.find(VARIANT_NAME_KEY) != name_value_map.end()) {
          if (intent_observer_) {
            syslog(LOG_DEBUG, "SIGNAL_BUTTON_TAP_AVS - Sending Intent");
            intent_observer_->IntentReceived(intent_);
          } else {
            syslog(LOG_ERR, "No Intent Observer Registered");
          }
        }
        break;

      case IpcSignalHash(SIGNAL_BUTTON_TAP_QCASR):
        syslog(LOG_DEBUG, "SIGNAL_BUTTON_TAP_QCASR");
        if (IpcSignalHash(NAMESPACE_VOICEUI) !=
            IpcSignalHash(ipc_namespace.c_str())) {
          break;
        }
        intent_ = it->second;
        syslog(LOG_DEBUG, "SIGNAL_BUTTON_TAP_QCASR - Intent_ = %s",
               IntentManagerEventToString(intent_).c_str());
        if (name_value_map.find(VARIANT_NAME_KEY) != name_value_map.end()) {
          if (intent_observer_) {
            syslog(LOG_DEBUG, "SIGNAL_BUTTON_TAP_QCASR - Sending Intent");
            intent_observer_->IntentReceived(intent_);
          } else {
            syslog(LOG_ERR, "No Intent Observer Registered");
          }
        }
        break;
        // For DEMO Integration
      case IpcSignalHash(SIGNAL_START_ONBOARD):
        syslog(LOG_DEBUG, "SIGNAL_START_ONBOARD");
        if (IpcSignalHash(NAMESPACE_VOICEUI) !=
            IpcSignalHash(ipc_namespace.c_str())) {
          break;
        }
        intent_ = it->second;
        syslog(LOG_DEBUG, "SIGNAL_START_ONBOARD - Intent_ = %s",
               IntentManagerEventToString(intent_).c_str());
        if (name_value_map.find(VARIANT_NAME_CLIENT) != name_value_map.end()) {
          intent_ext_.str_1 =
              name_value_map.at(VARIANT_NAME_CLIENT).as<std::string>().c_str();
          if (intent_observer_) {
            intent_observer_->IntentReceived(intent_, intent_ext_);
          } else {
            syslog(LOG_ERR, "No Intent Observer Registered");
          }
        }
        break;

      case IpcSignalHash(SIGNAL_VOICEUI_STATUS):
        syslog(LOG_DEBUG, "SIGNAL_VOICEUI_STATUS");
        if (IpcSignalHash(NAMESPACE_VOICEUI) !=
            IpcSignalHash(ipc_namespace.c_str())) {
          break;
        }

        intent_ = it->second;
  
        syslog(LOG_DEBUG, "SIGNAL_VOICEUI_STATUS - Intent_ = %s",
               IntentManagerEventToString(intent_).c_str());
        if (name_value_map.find(VARIANT_NAME_CLIENT) != name_value_map.end()) {
          intent_ext_.str_1 =
              name_value_map.at(VARIANT_NAME_CLIENT).as<std::string>().c_str();
        }
        if (name_value_map.find(VARIANT_NAME_STATUS) != name_value_map.end()) {
          intent_ext_.bool_state =
              name_value_map.at(VARIANT_NAME_STATUS).as<bool>();
        }
        if (intent_observer_) {
          intent_observer_->IntentReceived(intent_, intent_ext_);
        } else {
          syslog(LOG_ERR, "No Intent Observer Registered");
        }

        break;

      case IpcSignalHash(SIGNAL_SET_DEFAULT_CLIENT):
        syslog(LOG_DEBUG, "SIGNAL_SET_DEFAULT_CLIENT");
        if (IpcSignalHash(NAMESPACE_VOICEUI) !=
            IpcSignalHash(ipc_namespace.c_str())) {
          break;
        }
        intent_ = it->second;
        syslog(LOG_DEBUG, "SIGNAL_SET_DEFAULT_CLIENT - Intent_ = %s",
               IntentManagerEventToString(intent_).c_str());
        if (name_value_map.find(VARIANT_NAME_CLIENT) != name_value_map.end()) {
          intent_ext_.str_1 =
              name_value_map.at(VARIANT_NAME_CLIENT).as<std::string>().c_str();
          if (intent_observer_) {
            intent_observer_->IntentReceived(intent_, intent_ext_);
          } else {
            syslog(LOG_ERR, "No Intent Observer Registered");
          }
        }
        break;

      case IpcSignalHash(SIGNAL_SET_MODULAR_CLIENT_PROPS):
        syslog(LOG_DEBUG, "SIGNAL_SET_MODULAR_CLIENT_PROPS");
        if (IpcSignalHash(NAMESPACE_VOICEUI) !=
            IpcSignalHash(ipc_namespace.c_str())) {
          break;
        }
        intent_ = it->second;
        syslog(LOG_DEBUG, "SIGNAL_SET_MODULAR_CLIENT_PROPS - Intent_ = %s",
               IntentManagerEventToString(intent_).c_str());
        if (name_value_map.find(VARIANT_NAME_MODULAR_CLIENT_PATH) !=
            name_value_map.end()) {
          intent_ext_.modular_properties.path =
              name_value_map.at(VARIANT_NAME_MODULAR_CLIENT_PATH)
                  .as<std::string>()
                  .c_str();
        }
        if (name_value_map.find(VARIANT_NAME_MODULAR_CLIENT_LANGUAGE) !=
            name_value_map.end()) {
          intent_ext_.modular_properties.language =
              name_value_map.at(VARIANT_NAME_MODULAR_CLIENT_LANGUAGE)
                  .as<std::string>()
                  .c_str();
        }
        if (name_value_map.find(VARIANT_NAME_MODULAR_CLIENT_ASR) !=
            name_value_map.end()) {
          intent_ext_.modular_properties.asr =
              name_value_map.at(VARIANT_NAME_MODULAR_CLIENT_ASR)
                  .as<std::string>()
                  .c_str();
        }
        if (name_value_map.find(VARIANT_NAME_MODULAR_CLIENT_NLU) !=
            name_value_map.end()) {
          intent_ext_.modular_properties.nlu =
              name_value_map.at(VARIANT_NAME_MODULAR_CLIENT_NLU)
                  .as<std::string>()
                  .c_str();
        }
        if (name_value_map.find(VARIANT_NAME_MODULAR_CLIENT_TTS) !=
            name_value_map.end()) {
          intent_ext_.modular_properties.tts =
              name_value_map.at(VARIANT_NAME_MODULAR_CLIENT_TTS)
                  .as<std::string>()
                  .c_str();
        }
        if (intent_observer_) {
          intent_observer_->IntentReceived(intent_, intent_ext_);
          } else {
            syslog(LOG_ERR, "No Intent Observer Registered");
          }
        break;
      default:
        syslog(LOG_ERR,
               "IPCReceiver::HandleVoiceUIIntent: There is no Handle for "
               "Message = %s",
               ipc_msg.c_str());
        break;
    }
  } else {
    syslog(LOG_ERR, "Payload is not a valid message. Message  Received = %s",
           ipc_msg.c_str());
  }
}

void IPCReceiver::HandleOtherAdkMessageSignal(AdkMessageSignalPayload &msg) {
  syslog(LOG_INFO, "IPCReceiver::HandleOtherAdkMessageSignal");

  auto ipc_namespace = std::get<0>(msg);
  auto ipc_msg = std::get<1>(msg);
  auto name_value_map = std::get<2>(msg);
  IntentManagerEvent intent_ = IntentManagerEvent::UNKNOWN_INTENT;
  IntentManagerEventExtended intent_ext_;

  syslog(LOG_INFO,
         "IPCReceiver::HandleOtherAdkMessageSignal - payload_map = %s",
         ipc_msg.c_str());

  std::map<std::string, IntentManagerEvent>::iterator it =
      ipc_signal_to_intent_map_.find(ipc_msg);
  if (it != ipc_signal_to_intent_map_.end()) {
    // Found that there is a matching Intent to the signal, process further
    switch (IpcSignalHash(ipc_msg.c_str())) {
      case IpcSignalHash(SIGNAL_AUDIO_VOLUME_UPDATED):
        if (IpcSignalHash(NAMESPACE_AUDIO_MANAGER) !=
            IpcSignalHash(ipc_namespace.c_str())) {
          break;
        }
        intent_ = it->second;
        if (name_value_map.find(VARIANT_NAME_VOLUME_LEVEL) !=
            name_value_map.end()) {
          intent_ext_.value_double_1 =
              name_value_map.at(VARIANT_NAME_VOLUME_LEVEL).as<double>();
          if (intent_observer_) {
            intent_observer_->IntentReceived(intent_, intent_ext_);
          } else {
            syslog(LOG_ERR, "No Intent Observer Registered");
          }
        }

        break;
      case IpcSignalHash(SIGNAL_AUDIO_MUTE_UPDATED):
        if (IpcSignalHash(NAMESPACE_AUDIO_MANAGER) !=
            IpcSignalHash(ipc_namespace.c_str())) {
          break;
        }
        intent_ = it->second;
        if (name_value_map.find(VARIANT_NAME_MUTE) != name_value_map.end()) {
          intent_ext_.bool_state =
              name_value_map.at(VARIANT_NAME_MUTE).as<bool>();
          if (intent_observer_) {
            intent_observer_->IntentReceived(intent_, intent_ext_);
          } else {
            syslog(LOG_ERR, "No Intent Observer Registered");
          }
        }
        break;
      case IpcSignalHash(SIGNAL_BUTTON_PRESSED):
        if (IpcSignalHash(NAMESPACE_BUTTON_MANAGER) !=
            IpcSignalHash(ipc_namespace.c_str())) {
          break;
        }
        // There any many intents based out of this signal
        if (name_value_map.find(VARIANT_NAME_BUTTON_ID) !=
            name_value_map.end()) {
          const char *button_value = name_value_map.at(VARIANT_NAME_BUTTON_ID)
                                         .as<std::string>()
                                         .c_str();
          switch (IpcSignalHash(button_value)) {
            case IpcSignalHash(VARIANT_VALUE_BUTTON_MIC_MUTE):
              intent_ = IntentManagerEvent::MIC_MUTE_EVENT;
              break;
            case IpcSignalHash(VARIANT_VALUE_BUTTON_TAP):
              intent_ = IntentManagerEvent::TAP_BUTTON_COMMAND;
              break;
          }
          if (IntentManagerEvent::UNKNOWN_INTENT != intent_) {
            if (intent_observer_) {
              intent_observer_->IntentReceived(intent_);
            } else {
              syslog(LOG_ERR, "No Intent Observer Registered");
            }
          }
        } else {
          syslog(LOG_ERR, "Unknown Button Pressed Signal");
        }
        break;

      // For DEMO Integration
      case IpcSignalHash(SIGNAL_BUTTON_TAP_AVS):
        syslog(LOG_DEBUG, "SIGNAL_BUTTON_TAP_AVS");
        if (IpcSignalHash(NAMESPACE_VOICEUI) !=
            IpcSignalHash(ipc_namespace.c_str())) {
          break;
        }
        intent_ = it->second;
        syslog(LOG_DEBUG, "SIGNAL_BUTTON_TAP_AVS - Intent_ = %s",
               IntentManagerEventToString(intent_).c_str());
        if (name_value_map.find(VARIANT_NAME_KEY) != name_value_map.end()) {
          if (intent_observer_) {
            intent_observer_->IntentReceived(intent_);
          } else {
            syslog(LOG_ERR, "No Intent Observer Registered");
          }
        }
        break;
      case IpcSignalHash(SIGNAL_BUTTON_TAP_QCASR):
        syslog(LOG_DEBUG, "SIGNAL_BUTTON_TAP_QCASR");
        if (IpcSignalHash(NAMESPACE_VOICEUI) !=
            IpcSignalHash(ipc_namespace.c_str())) {
          break;
        }
        intent_ = it->second;
        syslog(LOG_DEBUG, "SIGNAL_BUTTON_TAP_QCASR - Intent_ = %s",
               IntentManagerEventToString(intent_).c_str());
        if (name_value_map.find(VARIANT_NAME_KEY) != name_value_map.end()) {
          if (intent_observer_) {
            intent_observer_->IntentReceived(intent_);
          } else {
            syslog(LOG_ERR, "No Intent Observer Registered");
          }
        }
        break;
        // For DEMO Integration

      default:
        syslog(LOG_ERR,
               "IPCReceiver::HandleOtherAdkMessageSignal: There is no Handle "
               "for Message = %s",
               ipc_msg.c_str());
        break;
    }
  } else {
    syslog(LOG_ERR,
           "IPCReceiver::HandleOtherAdkMessageSignal: Payload is not a valid "
           "event. Signal Received = %s",
           ipc_msg.c_str());
  }
  syslog(LOG_ERR,
         "IPCReceiver::HandleOtherAdkMessageSignal: DONE!!! Message = %s",
         ipc_msg.c_str());
}

}  // namespace voiceUIIntentManager
}  // namespace voiceUIFramework
