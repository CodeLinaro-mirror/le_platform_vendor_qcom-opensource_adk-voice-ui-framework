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
 *  @file    VoiceUIIntentManagerTestSender.cpp
 *  @brief   brief description
 *
 *  DESCRIPTION
 *    description
 ***************************************************************/

#include <iostream>
#include <memory>
#include <string>
#include <utility>
#include <vector>

#include "IntentManager/VoiceUIIntentManagerIPC.h"
#include "VoiceUIIntentManagerMockReceiver.h"
#include "gtest/gtest.h"

using std::string;
using namespace voiceUIFramework::voiceUIIntentManager;
using namespace voiceUIFramework::voiceUIIntentManagerMocks;

namespace {

class VoiceUIIntentManagerMock : public VoiceUIIntentManagerIPC {
 public:
  // Redefine Configure based on TestIntent
  virtual int Configure();
};

int VoiceUIIntentManagerMock::Configure() {
  ipc_sender_ = adk::ipc::announce_service_on_bus<adk::ipc::Service, IPCSender>();
  // Launch a ADK connection for this service
  ipc_sender_->LaunchConnection();
  return 0;
}

// The fixture for testing class VoiceUIIntentManager.
class VoiceUIIntentManagerTest : public ::testing::Test {
 protected:
  VoiceUIIntentManagerTest() {
    syslog(LOG_INFO, "VoiceUIIntentManagerTest Constructor");
    // You can do set-up work for each test here.
  }

  virtual ~VoiceUIIntentManagerTest() {
    // You can do clean-up work that doesn't throw exceptions here.
  }

  std::shared_ptr<VoiceUIIntentManagerMock> intent_mgr_;

  virtual void SetUp() {
    // Do Nothing
    if (!intent_mgr_) {
      intent_mgr_ = std::make_shared<VoiceUIIntentManagerMock>();
    }
  }

  virtual void TearDown() {
    // Do not Teardown
    std::this_thread::sleep_for(std::chrono::milliseconds(100));
    intent_mgr_->Shutdown();
  }
};

// Single test that sends intended mesages from IntentManager
// Validation is via the payload received by the mock receiver

TEST_F(VoiceUIIntentManagerTest, MethodTestSend) {
  syslog(LOG_INFO, "\n");
  syslog(LOG_INFO, "VoiceUIIntentManagerTest::MethodTestSend - START");

  IntentManagerEvent intent;
  intent_mgr_->Configure();
  std::this_thread::sleep_for(std::chrono::milliseconds(100));

  // Instantiate a IntentIPCManager. Passing a bus pointer (wrapper to access DBus functionality for internal purposes).
  auto mockReceiver = adk::ipc::resolve_service_on_bus<adk::ipc::Service, GtestMockReceiver>();

  std::thread thread_ipc_ = std::move(std::thread{[mockReceiver]() {
    mockReceiver->LaunchConnection();
  }});

  //Wait for test receiver to register for signal handlers
  mockReceiver->GtestMockReceiverWaitForDbus();

  intent = IntentManagerEvent::LED_PATTERN_IDLE;
  intent_mgr_->SendIntent(intent);

  //Waifor message to be received by the Rx Thread of the test
  mockReceiver->GtestMockReceiverWaitForDbus();

  ASSERT_STREQ(NAMESPACE_VOICEUI, std::get<0>(mockReceiver->last_message_signal_payload).c_str());
  //signal namme
  ASSERT_STREQ(SIGNAL_LED_STATUS_IDLE, std::get<1>(mockReceiver->last_message_signal_payload).c_str());

  //Process message signal received for the match
  //Signal owner name
  //ASSERT_STREQ(NAMESPACE_LED_MANAGER, std::get<0>(mockReceiver->last_message_signal_payload).c_str());
  //signal namme
  //ASSERT_STREQ(SIGNAL_LED_START_PATTERN, std::get<1>(mockReceiver->last_message_signal_payload).c_str());
  //Variants
  //auto name_value_map = std::get<2>(mockReceiver->last_message_signal_payload);
  //ASSERT_NE(name_value_map.find(VARIANT_NAME_GROUP), name_value_map.end());
  //ASSERT_NE(name_value_map.find(VARIANT_NAME_PATTERN), name_value_map.end());
  //ASSERT_STREQ("1", name_value_map.at(VARIANT_NAME_GROUP).as<std::string>().c_str());
  //ASSERT_STREQ("1", name_value_map.at(VARIANT_NAME_PATTERN).as<std::string>().c_str());

  intent = IntentManagerEvent::LED_PATTERN_LISTENING;
  intent_mgr_->SendIntent(intent);

  //Waifor message to be received by the Rx Thread of the test
  mockReceiver->GtestMockReceiverWaitForDbus();

  ASSERT_STREQ(NAMESPACE_VOICEUI, std::get<0>(mockReceiver->last_message_signal_payload).c_str());
  //signal namme
  ASSERT_STREQ(SIGNAL_LED_STATUS_LISTENING, std::get<1>(mockReceiver->last_message_signal_payload).c_str());

  //Process message signal received for the match
  //Signal owner name
  //ASSERT_STREQ(NAMESPACE_LED_MANAGER, std::get<0>(mockReceiver->last_message_signal_payload).c_str());
  //signal namme
  //ASSERT_STREQ(SIGNAL_LED_START_PATTERN, std::get<1>(mockReceiver->last_message_signal_payload).c_str());
  //Variants
  //name_value_map = std::get<2>(mockReceiver->last_message_signal_payload);
  //ASSERT_NE(name_value_map.find(VARIANT_NAME_GROUP), name_value_map.end());
  //ASSERT_NE(name_value_map.find(VARIANT_NAME_PATTERN), name_value_map.end());
  //ASSERT_STREQ("1", name_value_map.at(VARIANT_NAME_GROUP).as<std::string>().c_str());
  //ASSERT_STREQ("2", name_value_map.at(VARIANT_NAME_PATTERN).as<std::string>().c_str());

  intent = IntentManagerEvent::LED_PATTERN_SPEAKING;
  intent_mgr_->SendIntent(intent);

  //Waifor message to be received by the Rx Thread of the test
  mockReceiver->GtestMockReceiverWaitForDbus();

  ASSERT_STREQ(NAMESPACE_VOICEUI, std::get<0>(mockReceiver->last_message_signal_payload).c_str());
  //signal namme
  ASSERT_STREQ(SIGNAL_LED_STATUS_SPEAKING, std::get<1>(mockReceiver->last_message_signal_payload).c_str());

  //Process message signal received for the match
  //Signal owner name
  //ASSERT_STREQ(NAMESPACE_LED_MANAGER, std::get<0>(mockReceiver->last_message_signal_payload).c_str());
  //signal namme
  //ASSERT_STREQ(SIGNAL_LED_START_PATTERN, std::get<1>(mockReceiver->last_message_signal_payload).c_str());
  //Variants
  //name_value_map = std::get<2>(mockReceiver->last_message_signal_payload);
  //ASSERT_NE(name_value_map.find(VARIANT_NAME_GROUP), name_value_map.end());
  //ASSERT_NE(name_value_map.find(VARIANT_NAME_PATTERN), name_value_map.end());
  //ASSERT_STREQ("1", name_value_map.at(VARIANT_NAME_GROUP).as<std::string>().c_str());
  //ASSERT_STREQ("3", name_value_map.at(VARIANT_NAME_PATTERN).as<std::string>().c_str());

  //Test Sending of Absolute Volume Intent
  intent = IntentManagerEvent::SET_VOLUME_ABSOLUTE;
  IntentManagerEventExtended intent_ext;
  intent_ext.value_double_1 = .45;

  intent_mgr_->SendIntent(intent, intent_ext);

  //Waifor message to be received by the Rx Thread of the test
  mockReceiver->GtestMockReceiverWaitForDbus();

  //Process message signal received for the match
  //Signal owner name
  ASSERT_STREQ(NAMESPACE_AUDIO_MANAGER, std::get<0>(mockReceiver->last_message_signal_payload).c_str());
  //signal namme
  ASSERT_STREQ(SIGNAL_AUDIO_VOLUME_SET, std::get<1>(mockReceiver->last_message_signal_payload).c_str());
  //Variants
  auto name_value_map = std::get<2>(mockReceiver->last_message_signal_payload);
  ASSERT_NE(name_value_map.find(VARIANT_NAME_VALUE), name_value_map.end());
  EXPECT_DOUBLE_EQ(0.45, name_value_map.at(VARIANT_NAME_VALUE).as<double>());

  //Relative Volume Increase with no Step Specified
  intent = IntentManagerEvent::INCREASE_VOLUME;
  intent_mgr_->SendIntent(intent);
  //Waifor message to be received by the Rx Thread of the test
  mockReceiver->GtestMockReceiverWaitForDbus();
  //Process message signal received for the match
  //Signal owner name
  ASSERT_STREQ(NAMESPACE_AUDIO_MANAGER, std::get<0>(mockReceiver->last_message_signal_payload).c_str());
  //signal namme
  ASSERT_STREQ(SIGNAL_AUDIO_VOLUME_UP, std::get<1>(mockReceiver->last_message_signal_payload).c_str());
  //Variants
  name_value_map = std::get<2>(mockReceiver->last_message_signal_payload);
  ASSERT_NE(name_value_map.find(VARIANT_NAME_STEP), name_value_map.end());
  ASSERT_EQ(VARIANT_VALUE_STEP_VOLUME, name_value_map.at(VARIANT_NAME_STEP).as<double>());

  //Relative Volume Increase with Step Specified by client
  intent = IntentManagerEvent::INCREASE_VOLUME;
  intent_ext.value_double_1 = 0.2;

  intent_mgr_->SendIntent(intent, intent_ext);

  //Waifor message to be received by the Rx Thread of the test
  mockReceiver->GtestMockReceiverWaitForDbus();

  //Process message signal received for the match
  //Signal owner name
  ASSERT_STREQ(NAMESPACE_AUDIO_MANAGER, std::get<0>(mockReceiver->last_message_signal_payload).c_str());
  //signal namme
  ASSERT_STREQ(SIGNAL_AUDIO_VOLUME_UP, std::get<1>(mockReceiver->last_message_signal_payload).c_str());
  //Variants
  name_value_map = std::get<2>(mockReceiver->last_message_signal_payload);
  ASSERT_NE(name_value_map.find(VARIANT_NAME_STEP), name_value_map.end());
  ASSERT_EQ(0.2, name_value_map.at(VARIANT_NAME_STEP).as<double>());

  //Test Sending of Light Intent - target on/off

  intent = IntentManagerEvent::SET_LIGHT_STATE;
  intent_ext.ts.target = "kitchen";
  intent_ext.ts.state = "off";

  intent_mgr_->SendIntent(intent, intent_ext);

  //Waifor message to be received by the Rx Thread of the test
  mockReceiver->GtestMockReceiverWaitForDbus();

  //Process message signal received for the match
  //Signal owner name
  //ASSERT_STREQ(NAMESPACE_VOICEUI, std::get<0>(mockReceiver->last_message_signal_payload).c_str());
  //signal namme
  //ASSERT_STREQ(SIGNAL_VOICEUI_EVENT, std::get<1>(mockReceiver->last_message_signal_payload).c_str());
  //Variants
  //name_value_map = std::get<2>(mockReceiver->last_message_signal_payload);
  //ASSERT_NE(name_value_map.find(VARIANT_NAME_MESSAGE), name_value_map.end());
  //auto string_to_compare = intent_ext.ts.target + " lights " + intent_ext.ts.state;
  //ASSERT_STREQ(string_to_compare.c_str(), name_value_map.at(VARIANT_NAME_MESSAGE).as<std::string>().c_str());

  //Waifor message to be received by the Rx Thread of the test
  //mockReceiver->GtestMockReceiverWaitForDbus();

  ASSERT_STREQ(NAMESPACE_CONNECITVITY_MANAGER, std::get<0>(mockReceiver->last_message_signal_payload).c_str());
  //signal namme
  ASSERT_STREQ(SIGNAL_SET_ZIGBEE_LIGHT_STATE, std::get<1>(mockReceiver->last_message_signal_payload).c_str());
  //Variants
  name_value_map = std::get<2>(mockReceiver->last_message_signal_payload);
  ASSERT_NE(name_value_map.find(VARIANT_NAME_TARGET), name_value_map.end());
  ASSERT_NE(name_value_map.find(VARIANT_NAME_STATE), name_value_map.end());
  ASSERT_STREQ("kitchen", name_value_map.at(VARIANT_NAME_TARGET).as<std::string>().c_str());
  ASSERT_STREQ("off", name_value_map.at(VARIANT_NAME_STATE).as<std::string>().c_str());

  //Test Sending of Thermostat Intent - on/off

  intent = IntentManagerEvent::SET_CONTROL_DEVICE_STATE;
  intent_ext.ts.target = "thermostat";
  intent_ext.ts.state = "on";

  intent_mgr_->SendIntent(intent, intent_ext);

  //Waifor message to be received by the Rx Thread of the test
  mockReceiver->GtestMockReceiverWaitForDbus();

  //Process message signal received for the match
  //Signal owner name
  ASSERT_STREQ(NAMESPACE_CONNECITVITY_MANAGER, std::get<0>(mockReceiver->last_message_signal_payload).c_str());
  //signal namme
  ASSERT_STREQ(SIGNAL_SET_ZIGBEE_DEVICE, std::get<1>(mockReceiver->last_message_signal_payload).c_str());
  //Variants
  name_value_map = std::get<2>(mockReceiver->last_message_signal_payload);
  ASSERT_NE(name_value_map.find(VARIANT_NAME_STATE), name_value_map.end());
  ASSERT_STREQ("on", name_value_map.at(VARIANT_NAME_STATE).as<std::string>().c_str());

  //Test Sending of Thermostat Intent - set temperature

  intent = IntentManagerEvent::SET_THERMOSTAT_STATE_ABSOLUTE;
  intent_ext.value_uint = 35;

  intent_mgr_->SendIntent(intent, intent_ext);

  //Waifor message to be received by the Rx Thread of the test
  mockReceiver->GtestMockReceiverWaitForDbus();

  //Process message signal received for the match
  //Signal owner name
  ASSERT_STREQ(NAMESPACE_CONNECITVITY_MANAGER, std::get<0>(mockReceiver->last_message_signal_payload).c_str());
  //signal namme
  ASSERT_STREQ(SIGNAL_SET_ZIGBEE_THERMOSTAT, std::get<1>(mockReceiver->last_message_signal_payload).c_str());
  //Variants
  name_value_map = std::get<2>(mockReceiver->last_message_signal_payload);
  ASSERT_NE(name_value_map.find(VARIANT_NAME_TEMPERATURE), name_value_map.end());
  ASSERT_EQ(35, name_value_map.at(VARIANT_NAME_TEMPERATURE).as<std::uint32_t>());

  //Test Sending of Thermostat Intent - increase temparature

  intent = IntentManagerEvent::INCREASE_THERMOSTAT_TEMPERATURE;
  intent_ext.value_uint = 5;

  intent_mgr_->SendIntent(intent, intent_ext);

  //Waifor message to be received by the Rx Thread of the test
  mockReceiver->GtestMockReceiverWaitForDbus();

  //Process message signal received for the match
  //Signal owner name
  ASSERT_STREQ(NAMESPACE_CONNECITVITY_MANAGER, std::get<0>(mockReceiver->last_message_signal_payload).c_str());
  //signal namme
  ASSERT_STREQ(SIGNAL_INC_ZIGBEE_THERMOSTAT_TEMP, std::get<1>(mockReceiver->last_message_signal_payload).c_str());
  //Variants
  name_value_map = std::get<2>(mockReceiver->last_message_signal_payload);
  ASSERT_NE(name_value_map.find(VARIANT_NAME_STEP), name_value_map.end());
  ASSERT_EQ(5, name_value_map.at(VARIANT_NAME_STEP).as<std::uint32_t>());

  //Test Sending of Thermostat Intent - increase temparature

  intent = IntentManagerEvent::DECREASE_THERMOSTAT_TEMPERATURE;
  intent_ext.value_uint = 5;

  intent_mgr_->SendIntent(intent, intent_ext);

  //Waifor message to be received by the Rx Thread of the test
  mockReceiver->GtestMockReceiverWaitForDbus();

  //Process message signal received for the match
  //Signal owner name
  ASSERT_STREQ(NAMESPACE_CONNECITVITY_MANAGER, std::get<0>(mockReceiver->last_message_signal_payload).c_str());
  //signal namme
  ASSERT_STREQ(SIGNAL_DEC_ZIGBEE_THERMOSTAT_TEMP, std::get<1>(mockReceiver->last_message_signal_payload).c_str());
  //Variants
  name_value_map = std::get<2>(mockReceiver->last_message_signal_payload);
  ASSERT_NE(name_value_map.find(VARIANT_NAME_STEP), name_value_map.end());
  ASSERT_EQ(5, name_value_map.at(VARIANT_NAME_STEP).as<std::uint32_t>());

  //Test Sending of security Intent - door, open/close

  intent = IntentManagerEvent::SET_SECURITY_STATE;
  intent_ext.ts.target = "frontdoor";
  intent_ext.ts.state = "open";

  intent_mgr_->SendIntent(intent, intent_ext);

  //Waifor message to be received by the Rx Thread of the test
  mockReceiver->GtestMockReceiverWaitForDbus();

  //Process message signal received for the match
  //Signal owner name
  ASSERT_STREQ(NAMESPACE_CONNECITVITY_MANAGER, std::get<0>(mockReceiver->last_message_signal_payload).c_str());
  //signal namme
  ASSERT_STREQ(SIGNAL_SET_ZIGBEE_SECURITY, std::get<1>(mockReceiver->last_message_signal_payload).c_str());
  //Variants
  name_value_map = std::get<2>(mockReceiver->last_message_signal_payload);
  ASSERT_NE(name_value_map.find(VARIANT_NAME_TARGET), name_value_map.end());
  ASSERT_NE(name_value_map.find(VARIANT_NAME_STATE), name_value_map.end());
  ASSERT_STREQ("frontdoor", name_value_map.at(VARIANT_NAME_TARGET).as<std::string>().c_str());
  ASSERT_STREQ("open", name_value_map.at(VARIANT_NAME_STATE).as<std::string>().c_str());

  // Test Toggle Mute State
  intent = IntentManagerEvent::TOGGLE_MUTE_STATE;
  intent_mgr_->SendIntent(intent);
  mockReceiver->GtestMockReceiverWaitForDbus();
  ASSERT_STREQ(NAMESPACE_AUDIO_MANAGER, std::get<0>(mockReceiver->last_message_signal_payload).c_str());
  ASSERT_STREQ(SIGNAL_AUDIO_MUTE_TOGGLE, std::get<1>(mockReceiver->last_message_signal_payload).c_str());

  // Test Toggle Set Mute State
  intent = IntentManagerEvent::SET_MUTE_STATE;
  intent_ext.bool_state = true;
  intent_mgr_->SendIntent(intent, intent_ext);
  mockReceiver->GtestMockReceiverWaitForDbus();
  ASSERT_STREQ(NAMESPACE_AUDIO_MANAGER, std::get<0>(mockReceiver->last_message_signal_payload).c_str());
  ASSERT_STREQ(SIGNAL_AUDIO_MUTE_SET, std::get<1>(mockReceiver->last_message_signal_payload).c_str());
  name_value_map = std::get<2>(mockReceiver->last_message_signal_payload);
  ASSERT_NE(name_value_map.find(VARIANT_NAME_MUTE), name_value_map.end());
  ASSERT_EQ(true, name_value_map.at(VARIANT_NAME_MUTE).as<bool>());

  intent_ext.bool_state = false;
  intent_mgr_->SendIntent(intent, intent_ext);
  mockReceiver->GtestMockReceiverWaitForDbus();
  ASSERT_STREQ(NAMESPACE_AUDIO_MANAGER, std::get<0>(mockReceiver->last_message_signal_payload).c_str());
  ASSERT_STREQ(SIGNAL_AUDIO_MUTE_SET, std::get<1>(mockReceiver->last_message_signal_payload).c_str());
  name_value_map = std::get<2>(mockReceiver->last_message_signal_payload);
  ASSERT_NE(name_value_map.find(VARIANT_NAME_MUTE), name_value_map.end());
  ASSERT_EQ(false, name_value_map.at(VARIANT_NAME_MUTE).as<bool>());

  intent = IntentManagerEvent::START_PLAYBACK;
  intent_ext.str_1 = "living_room";
  intent_mgr_->SendIntent(intent, intent_ext);
  mockReceiver->GtestMockReceiverWaitForDbus();
  ASSERT_STREQ(NAMESPACE_AUDIO_MANAGER, std::get<0>(mockReceiver->last_message_signal_payload).c_str());
  ASSERT_STREQ(SIGNAL_AUDIO_TRACK_PLAY, std::get<1>(mockReceiver->last_message_signal_payload).c_str());
  name_value_map = std::get<2>(mockReceiver->last_message_signal_payload);
  ASSERT_NE(name_value_map.find(SIGNAL_AUDIO_TRACK_PLAY), name_value_map.end());
  ASSERT_STREQ("living_room", name_value_map.at(SIGNAL_AUDIO_TRACK_PLAY).as<std::string>().c_str());

  intent = IntentManagerEvent::STOP_PLAYBACK;
  intent_mgr_->SendIntent(intent);
  mockReceiver->GtestMockReceiverWaitForDbus();
  ASSERT_STREQ(NAMESPACE_AUDIO_MANAGER, std::get<0>(mockReceiver->last_message_signal_payload).c_str());
  ASSERT_STREQ(SIGNAL_AUDIO_TRACK_STOP, std::get<1>(mockReceiver->last_message_signal_payload).c_str());

  intent = IntentManagerEvent::PAUSE_PLAYBACK;
  intent_mgr_->SendIntent(intent);
  mockReceiver->GtestMockReceiverWaitForDbus();
  ASSERT_STREQ(NAMESPACE_AUDIO_MANAGER, std::get<0>(mockReceiver->last_message_signal_payload).c_str());
  ASSERT_STREQ(SIGNAL_AUDIO_TRACK_PAUSE, std::get<1>(mockReceiver->last_message_signal_payload).c_str());

  intent = IntentManagerEvent::PLAY_NEXT_TRACK;
  intent_mgr_->SendIntent(intent);
  mockReceiver->GtestMockReceiverWaitForDbus();
  ASSERT_STREQ(NAMESPACE_AUDIO_MANAGER, std::get<0>(mockReceiver->last_message_signal_payload).c_str());
  ASSERT_STREQ(SIGNAL_AUDIO_TRACK_NEXT, std::get<1>(mockReceiver->last_message_signal_payload).c_str());

  intent = IntentManagerEvent::PLAY_PREVIOUS_TRACK;
  intent_mgr_->SendIntent(intent);
  mockReceiver->GtestMockReceiverWaitForDbus();
  ASSERT_STREQ(NAMESPACE_AUDIO_MANAGER, std::get<0>(mockReceiver->last_message_signal_payload).c_str());
  ASSERT_STREQ(SIGNAL_AUDIO_TRACK_PREVIOUS, std::get<1>(mockReceiver->last_message_signal_payload).c_str());

  intent = IntentManagerEvent::TOGGLE_PLAY_PAUSE;
  intent_mgr_->SendIntent(intent);
  mockReceiver->GtestMockReceiverWaitForDbus();
  ASSERT_STREQ(NAMESPACE_AUDIO_MANAGER, std::get<0>(mockReceiver->last_message_signal_payload).c_str());
  ASSERT_STREQ(SIGNAL_AUDIO_TRACK_PLAY_PAUSE_TOGGLE, std::get<1>(mockReceiver->last_message_signal_payload).c_str());

  intent = IntentManagerEvent::SELECT_SOURCE;
  intent_ext.str_1 = "hdmi";
  intent_mgr_->SendIntent(intent, intent_ext);
  mockReceiver->GtestMockReceiverWaitForDbus();
  ASSERT_STREQ(NAMESPACE_AUDIO_MANAGER, std::get<0>(mockReceiver->last_message_signal_payload).c_str());
  ASSERT_STREQ(SIGNAL_AUDIO_SOURCE_SELECT, std::get<1>(mockReceiver->last_message_signal_payload).c_str());
  name_value_map = std::get<2>(mockReceiver->last_message_signal_payload);
  ASSERT_NE(name_value_map.find(VARIANT_NAME_SOURCE_NAME), name_value_map.end());
  ASSERT_STREQ("hdmi", name_value_map.at(VARIANT_NAME_SOURCE_NAME).as<std::string>().c_str());

  intent = IntentManagerEvent::SELECT_SOURCE;
  intent_ext.str_1 = "tv";
  intent_mgr_->SendIntent(intent, intent_ext);
  mockReceiver->GtestMockReceiverWaitForDbus();
  ASSERT_STREQ(NAMESPACE_AUDIO_MANAGER, std::get<0>(mockReceiver->last_message_signal_payload).c_str());
  ASSERT_STREQ(SIGNAL_AUDIO_SOURCE_SELECT, std::get<1>(mockReceiver->last_message_signal_payload).c_str());
  name_value_map = std::get<2>(mockReceiver->last_message_signal_payload);
  ASSERT_NE(name_value_map.find(VARIANT_NAME_SOURCE_NAME), name_value_map.end());
  ASSERT_STREQ("ARC", name_value_map.at(VARIANT_NAME_SOURCE_NAME).as<std::string>().c_str());

  //TODO (kshrini) extended Intents
  if (thread_ipc_.joinable()) {
    syslog(LOG_INFO, "VoiceUIIntentManager::Shutdown() - Join ADK Connection Thread 1");
    thread_ipc_.join();
  }

  syslog(LOG_INFO, "\n");
  syslog(LOG_INFO, "VoiceUIIntentManagerTest::MethodTestSend - END");
}

}  // namespace

int main(int argc, char **argv) {
  ::testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
