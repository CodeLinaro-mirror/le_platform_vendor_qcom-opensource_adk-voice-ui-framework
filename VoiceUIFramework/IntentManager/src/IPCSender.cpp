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
 *  @file    IntentIPCManager.cpp
 *  @brief   brief description
 *
 *  DESCRIPTION
 *    description
 ***************************************************************/

#include <IntentManager/IPCSender.h>

namespace voiceUIFramework {
namespace voiceUIIntentManager {

IPCSender::IPCSender()
    : adk::ipc::Emitter("com.qti.adk.voiceui-intent.server") {
  syslog(LOG_INFO, "IPCSender::IPCSender - IPCSender Built!");

  // Create MAP of Intents to IPC message signals

  // LED Intents
  intent_to_ipc_signal_map_[IntentManagerEvent::LED_PATTERN_IDLE] =
      SIGNAL_LED_STATUS_IDLE;
  intent_to_ipc_signal_map_[IntentManagerEvent::LED_PATTERN_LISTENING] =
      SIGNAL_LED_STATUS_LISTENING;
  intent_to_ipc_signal_map_[IntentManagerEvent::LED_PATTERN_SPEAKING] =
      SIGNAL_LED_STATUS_SPEAKING;
  intent_to_ipc_signal_map_[IntentManagerEvent::LED_PATTERN_ONBOARDING] =
      SIGNAL_LED_STATUS_IDLE;

  // Volume Intents
  intent_to_ipc_signal_map_[IntentManagerEvent::INCREASE_VOLUME] =
      SIGNAL_AUDIO_VOLUME_UP;
  intent_to_ipc_signal_map_[IntentManagerEvent::DECREASE_VOLUME] =
      SIGNAL_AUDIO_VOLUME_DOWN;
  intent_to_ipc_signal_map_[IntentManagerEvent::SET_VOLUME_ABSOLUTE] =
      SIGNAL_AUDIO_VOLUME_SET;

  // Mute Intents
  intent_to_ipc_signal_map_[IntentManagerEvent::TOGGLE_MUTE_STATE] =
      SIGNAL_AUDIO_MUTE_TOGGLE;
  intent_to_ipc_signal_map_[IntentManagerEvent::SET_MUTE_STATE] =
      SIGNAL_AUDIO_MUTE_SET;

  // Zigbee Intents
  intent_to_ipc_signal_map_[IntentManagerEvent::SET_LIGHT_STATE] =
      SIGNAL_SET_ZIGBEE_LIGHT_STATE;
  intent_to_ipc_signal_map_[IntentManagerEvent::SET_CONTROL_DEVICE_STATE] =
      SIGNAL_SET_ZIGBEE_DEVICE;
  intent_to_ipc_signal_map_[IntentManagerEvent::SET_THERMOSTAT_STATE_ABSOLUTE] =
      SIGNAL_SET_ZIGBEE_THERMOSTAT;
  intent_to_ipc_signal_map_
      [IntentManagerEvent::INCREASE_THERMOSTAT_TEMPERATURE] =
          SIGNAL_INC_ZIGBEE_THERMOSTAT_TEMP;
  intent_to_ipc_signal_map_
      [IntentManagerEvent::DECREASE_THERMOSTAT_TEMPERATURE] =
          SIGNAL_DEC_ZIGBEE_THERMOSTAT_TEMP;
  intent_to_ipc_signal_map_[IntentManagerEvent::SET_SECURITY_STATE] =
      SIGNAL_SET_ZIGBEE_SECURITY;

  // CALL Intents
  intent_to_ipc_signal_map_[IntentManagerEvent::HANDLE_CALL] =
      SIGNAL_HANDLE_CALL;

  // Playback Control intents
  intent_to_ipc_signal_map_[IntentManagerEvent::START_PLAYBACK] =
      SIGNAL_AUDIO_TRACK_PLAY;
  intent_to_ipc_signal_map_[IntentManagerEvent::STOP_PLAYBACK] =
      SIGNAL_AUDIO_TRACK_STOP;
  intent_to_ipc_signal_map_[IntentManagerEvent::PLAY_NEXT_TRACK] =
      SIGNAL_AUDIO_TRACK_NEXT;
  intent_to_ipc_signal_map_[IntentManagerEvent::PLAY_PREVIOUS_TRACK] =
      SIGNAL_AUDIO_TRACK_PREVIOUS;
  intent_to_ipc_signal_map_[IntentManagerEvent::PAUSE_PLAYBACK] =
      SIGNAL_AUDIO_TRACK_PAUSE;
  intent_to_ipc_signal_map_[IntentManagerEvent::TOGGLE_PLAY_PAUSE] =
      SIGNAL_AUDIO_TRACK_PLAY_PAUSE_TOGGLE;

  // Source Select
  intent_to_ipc_signal_map_[IntentManagerEvent::SELECT_SOURCE] =
      SIGNAL_AUDIO_SOURCE_SELECT;

  // Display Manager Notification
  intent_to_ipc_signal_map_[IntentManagerEvent::DISPLAY_MANAGER_NOTIFICATION] =
      SIGNAL_NOTIFICATION;

  intent_to_ipc_signal_map_[IntentManagerEvent::AVS_ONBOARDING_PROMPT] = SIGNAL_AUDIO_PROMPT_PLAY;
  intent_to_ipc_signal_map_[IntentManagerEvent::UNKNOWN_INTENT] = SIGNAL_UNKNOWN;
  // Database file updated
  intent_to_ipc_signal_map_[IntentManagerEvent::DB_FILE_UPDATED] =
      SIGNAL_DB_UPDATED;

  // Authenticate AVS instructions
  intent_to_ipc_signal_map_[IntentManagerEvent::AUTHENTICATE_AVS] =
      SIGNAL_AVS_AUTHENTICATE;

  // Report Onboarding Error
  intent_to_ipc_signal_map_[IntentManagerEvent::ONBOARDING_ERROR] =
      SIGNAL_ONBOARDING_ERROR;

  // Report Onboarding Success
  intent_to_ipc_signal_map_[IntentManagerEvent::ONBOARDING_SUCCESS] =
      SIGNAL_ONBOARDING_SUCCESS;

  intent_to_ipc_signal_map_[IntentManagerEvent::UNKNOWN_INTENT] =
      SIGNAL_UNKNOWN;
}
IPCSender::~IPCSender() {
  syslog(LOG_INFO, "IPCSender::~IPCSender");
}

int IPCSender::SendIntent(IntentManagerEvent intent) {
  syslog(LOG_INFO, "IPCSender::SendIntent - Intent to be sent: %s ",
      IntentManagerEventToString(intent).c_str());

  // Create signals to emit
  std::map<std::string, AdkVariant> event_map;

  // TODO: Verify if we need this Interator
  std::map<IntentManagerEvent, std::string>::iterator it =
      intent_to_ipc_signal_map_.find(intent);
  std::tuple<std::string, std::string, std::map<std::string, AdkVariant>>
      arg_br;

  if (it != intent_to_ipc_signal_map_.end()) {
    switch (it->first) {
      // Volume up and down where step is NOT defined by the client, can be used
      // by local ASR
      case IntentManagerEvent::INCREASE_VOLUME:
        event_map[VARIANT_NAME_STEP] =
            AdkVariant::encode<double>(VARIANT_VALUE_STEP_VOLUME);
        arg_br = std::make_tuple(NAMESPACE_AUDIO_MANAGER,
            SIGNAL_AUDIO_VOLUME_UP, event_map);
        break;
      case IntentManagerEvent::DECREASE_VOLUME:
        event_map[VARIANT_NAME_STEP] =
            AdkVariant::encode<double>(VARIANT_VALUE_STEP_VOLUME);
        arg_br = std::make_tuple(NAMESPACE_AUDIO_MANAGER,
            SIGNAL_AUDIO_VOLUME_DOWN, event_map);
        break;
      case IntentManagerEvent::TOGGLE_MUTE_STATE:
        arg_br = std::make_tuple(NAMESPACE_AUDIO_MANAGER,
            SIGNAL_AUDIO_MUTE_TOGGLE, event_map);
        break;
      case IntentManagerEvent::START_PLAYBACK:
        arg_br = std::make_tuple(NAMESPACE_AUDIO_MANAGER,
            SIGNAL_AUDIO_TRACK_PLAY, event_map);
        break;
      case IntentManagerEvent::STOP_PLAYBACK:
        arg_br = std::make_tuple(NAMESPACE_AUDIO_MANAGER,
            SIGNAL_AUDIO_TRACK_STOP, event_map);
        break;
      case IntentManagerEvent::PAUSE_PLAYBACK:
        arg_br = std::make_tuple(NAMESPACE_AUDIO_MANAGER,
            SIGNAL_AUDIO_TRACK_PAUSE, event_map);
        break;
      case IntentManagerEvent::PLAY_NEXT_TRACK:
        arg_br = std::make_tuple(NAMESPACE_AUDIO_MANAGER,
            SIGNAL_AUDIO_TRACK_NEXT, event_map);
        break;
      case IntentManagerEvent::PLAY_PREVIOUS_TRACK:
        arg_br = std::make_tuple(NAMESPACE_AUDIO_MANAGER,
            SIGNAL_AUDIO_TRACK_PREVIOUS, event_map);
        break;
      case IntentManagerEvent::TOGGLE_PLAY_PAUSE:
        arg_br =
            std::make_tuple(NAMESPACE_AUDIO_MANAGER,
                SIGNAL_AUDIO_TRACK_PLAY_PAUSE_TOGGLE, event_map);
        break;
      case IntentManagerEvent::LED_PATTERN_IDLE:
        event_map[VARIANT_NAME_KEY] = AdkVariant::encode<std::string>("Null");
        arg_br = std::make_tuple(NAMESPACE_VOICEUI, SIGNAL_LED_STATUS_IDLE,
            event_map);
        break;
      case IntentManagerEvent::LED_PATTERN_LISTENING:
        event_map[VARIANT_NAME_KEY] = AdkVariant::encode<std::string>("Null");
        arg_br = std::make_tuple(NAMESPACE_VOICEUI, SIGNAL_LED_STATUS_LISTENING,
            event_map);
        break;
      case IntentManagerEvent::LED_PATTERN_SPEAKING:
        event_map[VARIANT_NAME_KEY] = AdkVariant::encode<std::string>("Null");
        arg_br = std::make_tuple(NAMESPACE_VOICEUI, SIGNAL_LED_STATUS_SPEAKING,
            event_map);
        break;
      case IntentManagerEvent::LED_PATTERN_ONBOARDING:
        event_map[VARIANT_NAME_KEY] = AdkVariant::encode<std::string>("Null");
        arg_br = std::make_tuple(NAMESPACE_VOICEUI, SIGNAL_LED_STATUS_IDLE,
            event_map);
        break;
        // Send To Voice Prompt for Onboard and onboard failure
      case IntentManagerEvent::AVS_ONBOARDING_PROMPT:
        event_map[VARIANT_NAME_TYPE] = AdkVariant::encode<std::string>("Cue");
        event_map[VARIANT_NAME_NAME] = AdkVariant::encode<std::string>("Alexa_Voice_Service_needs_to_be_on-boarded");
        arg_br = std::make_tuple(NAMESPACE_AUDIO_MANAGER, SIGNAL_AUDIO_PROMPT_PLAY, event_map);
        break;
    }
    SendAdkMessage(arg_br);
  } else {
    syslog(LOG_ERR,
        "Intent is not a valid ADK-IPC Message, Ignoring Intent = %s",
        IntentManagerEventToString(intent).c_str());
  }
  return 0;
}

int IPCSender::SendIntent(IntentManagerEvent intent,
    IntentManagerEventExtended intent_ext) {
  syslog(LOG_INFO, "IPCSender::SendIntentExtended - Intent to be sent: %s ",
      IntentManagerEventToString(intent).c_str());

  // Create signals to emit
  std::map<std::string, AdkVariant> event_map;

  std::map<IntentManagerEvent, std::string>::iterator it =
      intent_to_ipc_signal_map_.find(intent);
  std::tuple<std::string, std::string, std::map<std::string, AdkVariant>>
      arg_br;
  std::tuple<std::string, std::string, std::map<std::string, AdkVariant>> arg_br_2;
  if (it != intent_to_ipc_signal_map_.end()) {
    switch (it->first) {
      // Step is defined by the client
      case IntentManagerEvent::INCREASE_VOLUME:
        event_map[VARIANT_NAME_STEP] =
            AdkVariant::encode<double>(intent_ext.value_double_2);
        arg_br = std::make_tuple(NAMESPACE_AUDIO_MANAGER,
            SIGNAL_AUDIO_VOLUME_UP, event_map);
        break;
      case IntentManagerEvent::DECREASE_VOLUME:
        event_map[VARIANT_NAME_STEP] =
            AdkVariant::encode<double>(intent_ext.value_double_2);
        arg_br = std::make_tuple(NAMESPACE_AUDIO_MANAGER,
            SIGNAL_AUDIO_VOLUME_DOWN, event_map);
        break;

      case IntentManagerEvent::SET_VOLUME_ABSOLUTE:
        event_map[VARIANT_NAME_VALUE] =
            AdkVariant::encode<double>(intent_ext.value_double_1);
        arg_br = std::make_tuple(NAMESPACE_AUDIO_MANAGER,
            SIGNAL_AUDIO_VOLUME_SET, event_map);
        break;
      case IntentManagerEvent::SET_LIGHT_STATE:
        event_map[VARIANT_NAME_TARGET] =
            AdkVariant::encode<std::string>(intent_ext.ts.target);
        event_map[VARIANT_NAME_STATE] =
            AdkVariant::encode<std::string>(intent_ext.ts.state);
        arg_br = std::make_tuple(NAMESPACE_CONNECITVITY_MANAGER,
            SIGNAL_SET_ZIGBEE_LIGHT_STATE, event_map);
        // Integration - For Demo purpose ONLY
        // Send notifications on zigbee-light intents for rules manager(inturn
        // display manager) to consume
        {
          std::map<std::string, AdkVariant> event_map2;
          std::tuple<std::string, std::string,
              std::map<std::string, AdkVariant>>
              arg_status;
          event_map2[VARIANT_NAME_MESSAGE] = AdkVariant::encode<std::string>(
              intent_ext.ts.target + " lights " + intent_ext.ts.state);
          arg_status = std::make_tuple(NAMESPACE_VOICEUI, SIGNAL_VOICEUI_EVENT,
              event_map2);
          SendAdkMessage(arg_status);
        }
        break;
      case IntentManagerEvent::SET_CONTROL_DEVICE_STATE:
        event_map[VARIANT_NAME_TARGET] =
            AdkVariant::encode<std::string>(intent_ext.ts.target);
        event_map[VARIANT_NAME_STATE] =
            AdkVariant::encode<std::string>(intent_ext.ts.state);
        arg_br = std::make_tuple(NAMESPACE_CONNECITVITY_MANAGER,
            SIGNAL_SET_ZIGBEE_DEVICE, event_map);
        break;
      case IntentManagerEvent::SET_THERMOSTAT_STATE_ABSOLUTE:
        event_map[VARIANT_NAME_TEMPERATURE] =
            AdkVariant::encode<std::uint32_t>(intent_ext.value_uint);
        arg_br = std::make_tuple(NAMESPACE_CONNECITVITY_MANAGER,
            SIGNAL_SET_ZIGBEE_THERMOSTAT, event_map);
        break;
      case IntentManagerEvent::INCREASE_THERMOSTAT_TEMPERATURE:
        event_map[VARIANT_NAME_STEP] =
            AdkVariant::encode<std::uint32_t>(intent_ext.value_uint);
        arg_br = std::make_tuple(NAMESPACE_CONNECITVITY_MANAGER,
            SIGNAL_INC_ZIGBEE_THERMOSTAT_TEMP, event_map);
        break;
      case IntentManagerEvent::DECREASE_THERMOSTAT_TEMPERATURE:
        event_map[VARIANT_NAME_STEP] =
            AdkVariant::encode<std::uint32_t>(intent_ext.value_uint);
        arg_br = std::make_tuple(NAMESPACE_CONNECITVITY_MANAGER,
            SIGNAL_DEC_ZIGBEE_THERMOSTAT_TEMP, event_map);
        break;
      case IntentManagerEvent::HANDLE_CALL:
        event_map[VARIANT_NAME_TARGET] =
            AdkVariant::encode<std::string>(intent_ext.ts.target);
        event_map[VARIANT_NAME_STATE] =
            AdkVariant::encode<std::string>(intent_ext.ts.state);
        arg_br = std::make_tuple(NAMESPACE_CONNECITVITY_MANAGER,
            SIGNAL_HANDLE_CALL, event_map);
        break;
      case IntentManagerEvent::SET_SECURITY_STATE:
        event_map[VARIANT_NAME_TARGET] =
            AdkVariant::encode<std::string>(intent_ext.ts.target);
        event_map[VARIANT_NAME_STATE] =
            AdkVariant::encode<std::string>(intent_ext.ts.state);
        arg_br = std::make_tuple(NAMESPACE_CONNECITVITY_MANAGER,
            SIGNAL_SET_ZIGBEE_SECURITY, event_map);
        break;
      case IntentManagerEvent::SET_MUTE_STATE:
        event_map[VARIANT_NAME_MUTE] =
            AdkVariant::encode<bool>(intent_ext.bool_state);
        arg_br = std::make_tuple(NAMESPACE_AUDIO_MANAGER, SIGNAL_AUDIO_MUTE_SET,
            event_map);
        break;
      case IntentManagerEvent::SELECT_SOURCE: {
        // If the source is TV, fetch target source name from database

        if ((intent_ext.str_1).compare("tv") == 0) {
          auto voice_ui_config =
              voiceUIFramework::voiceUIUtils::VoiceUIConfig::getInstance();
          std::string db_source;
          if (voice_ui_config) {
            db_source = voice_ui_config->ReadWithDefault<std::string>(
                "eARC", "voiceui.intent.source.tv");
            syslog(LOG_INFO, "Source %s", db_source.c_str());
          } else {
            syslog(LOG_ERR, "VoiceUIConfig not Initialized");
          }
          event_map[VARIANT_NAME_SOURCE_NAME] =
              AdkVariant::encode<std::string>(db_source);
        } else {
          event_map[VARIANT_NAME_SOURCE_NAME] =
              AdkVariant::encode<std::string>(intent_ext.str_1);
        }
        arg_br = std::make_tuple(NAMESPACE_AUDIO_MANAGER,
            SIGNAL_AUDIO_SOURCE_SELECT, event_map);
      } break;
      case IntentManagerEvent::START_PLAYBACK:
        event_map[SIGNAL_AUDIO_TRACK_PLAY] =
            AdkVariant::encode<std::string>(intent_ext.str_1);
        arg_br = std::make_tuple(NAMESPACE_AUDIO_MANAGER,
            SIGNAL_AUDIO_TRACK_PLAY, event_map);
        break;
      case IntentManagerEvent::DISPLAY_MANAGER_NOTIFICATION:
        event_map[VARIANT_NAME_NOTIFICATION_DOMAIN] =
            AdkVariant::encode<std::string>(intent_ext.notification.domain);
        event_map[VARIANT_NAME_NOTIFICATION_MESSAGE] =
            AdkVariant::encode<std::string>(intent_ext.notification.message);
        event_map[VARIANT_NAME_NOTIFICATION_DISPLAY_TIME] =
            AdkVariant::encode<std::string>(
                intent_ext.notification.display_time);
        event_map[VARIANT_NAME_NOTIFICATION_PRIORITY] =
            AdkVariant::encode<std::string>(intent_ext.notification.priority);

        arg_br = std::make_tuple(NAMESPACE_DISPLAY_MANAGER, SIGNAL_NOTIFICATION,
            event_map);
        break;
      case IntentManagerEvent::DB_FILE_UPDATED:
        event_map[VARIANT_NAME_KEY] =
            AdkVariant::encode<std::string>(intent_ext.str_1);
        arg_br =
            std::make_tuple(NAMESPACE_VOICEUI, SIGNAL_DB_UPDATED, event_map);
        break;
      case IntentManagerEvent::AUTHENTICATE_AVS:
        event_map[VARIANT_NAME_URL] =
            AdkVariant::encode<std::string>(intent_ext.str_1);
        event_map[VARIANT_NAME_CODE] =
            AdkVariant::encode<std::string>(intent_ext.str_2);

        arg_br = std::make_tuple(NAMESPACE_VOICEUI, SIGNAL_AVS_AUTHENTICATE,
            event_map);
        break;
      case IntentManagerEvent::ONBOARDING_ERROR:
        event_map[VARIANT_NAME_CLIENT] =
            AdkVariant::encode<std::string>(intent_ext.str_1);
        event_map[VARIANT_NAME_ERROR] =
            AdkVariant::encode<std::string>(intent_ext.str_2);
        event_map[VARIANT_NAME_REATTEMPT] =
            AdkVariant::encode<std::uint32_t>(intent_ext.value_uint);

        arg_br = std::make_tuple(NAMESPACE_VOICEUI, SIGNAL_ONBOARDING_ERROR,
            event_map);
        if (intent_ext.str_1 == "AVS") {
          event_map[VARIANT_NAME_TYPE] = AdkVariant::encode<std::string>("Cue");
          event_map[VARIANT_NAME_NAME] = AdkVariant::encode<std::string>("Alexa_Voice_Service_on-boarding_has_failed");
          arg_br_2 = std::make_tuple(NAMESPACE_AUDIO_MANAGER, SIGNAL_AUDIO_PROMPT_PLAY, event_map);
        }
        SendAdkMessage(arg_br_2);
        break;

      case IntentManagerEvent::ONBOARDING_SUCCESS:
        event_map[VARIANT_NAME_CLIENT] =
            AdkVariant::encode<std::string>(intent_ext.str_1);
        arg_br = std::make_tuple(NAMESPACE_VOICEUI, SIGNAL_ONBOARDING_SUCCESS,
            event_map);
        if (intent_ext.str_1 == "AVS") {
          event_map[VARIANT_NAME_TYPE] = AdkVariant::encode<std::string>("Cue");
          event_map[VARIANT_NAME_NAME] = AdkVariant::encode<std::string>("Alexa_Voice_Service_is_ready");
          arg_br_2 = std::make_tuple(NAMESPACE_AUDIO_MANAGER, SIGNAL_AUDIO_PROMPT_PLAY, event_map);
        }
        SendAdkMessage(arg_br_2);
        break;

      default:
        syslog(LOG_ERR,
            "Intent is not a Supported ADK-IPC Message,Ignoring Intent = %s",
            IntentManagerEventToString(intent).c_str());
        break;
    }

    SendAdkMessage(arg_br);
  } else {
    syslog(LOG_ERR,
        "Intent is not a valid ADK-IPC Message,Ignoring Intent = %s",
        IntentManagerEventToString(intent).c_str());
  }
  return 0;
}

bool IPCSender::StartServerService() {
  return true;
}

void IPCSender::SendAdkMessage(const AdkMessage cmd) {
  syslog(LOG_INFO, "ADK Message to be sent: %s %s", std::get<0>(cmd).c_str(),
      std::get<1>(cmd).c_str());
  // Send Message to QSAP IPC Bus
  EmitMessageSignal(cmd);
}

}  // namespace voiceUIIntentManager
}  // namespace voiceUIFramework
