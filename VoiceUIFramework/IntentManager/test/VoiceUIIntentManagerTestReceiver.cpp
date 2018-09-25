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
 *  @file    VoiceUIIntentManagerTestReceiver.cpp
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

#include <IntentManager/IPCDefines.h>
#include <IntentManager/VoiceUIIntentManagerIPC.h>
#include "VoiceUIIntentManagerMockSender.h"
#include "adk/ipc/servicefactory.h"
#include "adk/ipc/servicelistener.h"
#include "gtest/gtest.h"

using std::string;
using namespace voiceUIFramework::voiceUIIntentManager;
using namespace voiceUIFramework::voiceUIIntentManagerMocks;

namespace {

using adk::ipc::Emitter;

class VoiceUIIntentManagerMock : public VoiceUIIntentManagerIPC {
 public:
  // Redefine Configure based on TestIntent
  virtual int Configure();
};

int VoiceUIIntentManagerMock::Configure() {
  // Testing receive, dont start the send
  ipc_receiver_ = adk::ipc::resolve_service_on_bus<adk::ipc::Service, IPCReceiver>();
  // Launch a ADK connection for this service
  thread_ipc_ = std::move(std::thread{[this]() {
    ipc_receiver_->LaunchConnection();
  }});
  return 0;
}

class IntentObserverMock : public IntentObserver {
 public:
  IntentObserverMock()
      : is_intent_received(false) {
  }
  std::vector<IntentManagerEvent> intent_received_list;
  IntentManagerEventExtended intent_ext_received;

  bool is_intent_received;
  // Receive intents received by Voice UI IntentManager
  virtual void IntentReceived(IntentManagerEvent &intent);
  virtual void IntentReceived(IntentManagerEvent &intent, IntentManagerEventExtended &intent_ext);
};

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
  std::shared_ptr<IntentObserverMock> intent_observer_;

  virtual void SetUp() {
    // Do Nothing
    if (!intent_mgr_) {
      intent_mgr_ = std::make_shared<VoiceUIIntentManagerMock>();
      intent_observer_ = std::make_shared<IntentObserverMock>();
    }
  }

  virtual void TearDown() {
    // Do not Teardown
    std::this_thread::sleep_for(std::chrono::milliseconds(100));
    intent_mgr_->Shutdown();
  }
};

// Mock Functions
void IntentObserverMock::IntentReceived(IntentManagerEvent &intent) {
  is_intent_received = true;
  std::string intentStr = IntentManagerEventToString(intent);
  syslog(LOG_INFO, "IntentObserverMock::IntentReceived - Intent: %s",
      intentStr.c_str());
  intent_received_list.push_back(intent);
}

void IntentObserverMock::IntentReceived(IntentManagerEvent &intent, IntentManagerEventExtended &intent_ext) {
  is_intent_received = true;
  std::string intentStr = IntentManagerEventToString(intent);
  syslog(LOG_INFO, "IntentObserverMock::IntentReceivedExtended - Intent: %s",
      intentStr.c_str());
  intent_received_list.push_back(intent);
  intent_ext_received = intent_ext;
}

// Single Test to be run to verify
// All intents received are correct
// Wrong intents are not received
// order of Intents Received is preserved

TEST_F(VoiceUIIntentManagerTest, MethodTestReceive) {
  syslog(LOG_INFO, "\n");
  syslog(LOG_INFO, "VoiceUIIntentManagerTest::MethodTestReceive - START");

  intent_mgr_->Configure();
  // Add Intent Observer to get intents received from Intent Manager
  intent_mgr_->AddObserver(intent_observer_);

  std::this_thread::sleep_for(std::chrono::milliseconds(100));

  // Start the mock sender
  auto mockS = adk::ipc::announce_service_on_bus<adk::ipc::Service,
      GtestMockSenderService>();
  // Launch a ADK IPC connection for this service
  ASSERT_EQ(true, mockS->LaunchConnection());

  // Edit GtestMockSenderService::GtestMockSenderService to add more intents(valid ones)
  // Note that sender fires the signal every 100ms so that functionality is tested independent of
  // thread scheduling

  mockS->GtestMockSenderWaitForDbus();
  std::vector<GtestMockSenderService::SenderTestData>::iterator it;
  for (it = mockS->messageSignals.begin();
       it != mockS->messageSignals.end(); ++it) {
    mockS->GtestMockSenderEmitMessageSignal(it->a0, it->a1, it->name, it->value);
    // Wait for event to get processed
    std::this_thread::sleep_for(std::chrono::milliseconds(500));
    // Check the intent received and validate against expected intent
    ASSERT_EQ(intent_observer_->intent_received_list.at(0), it->Intent);
    intent_observer_->intent_received_list.pop_back();
  }

  // Test for Invalid signals
  // There should not be a call back on to intent observer interface

  intent_observer_->is_intent_received = false;
  mockS->GtestMockSenderEmitMessageSignal("unknown", "unknown", "unknown", "unknown");
  std::this_thread::sleep_for(std::chrono::milliseconds(500));
  ASSERT_EQ(false, intent_observer_->is_intent_received);

  intent_observer_->is_intent_received = false;
  mockS->GtestMockSenderEmitMessageSignal("unknown", "pressed", VARIANT_NAME_BUTTON_ID, VARIANT_VALUE_BUTTON_VOLUP);
  std::this_thread::sleep_for(std::chrono::milliseconds(500));
  ASSERT_EQ(false, intent_observer_->is_intent_received);

  intent_observer_->is_intent_received = false;
  mockS->GtestMockSenderEmitMessageSignal("Button", "pressed", "unknown", VARIANT_VALUE_BUTTON_VOLUP);
  std::this_thread::sleep_for(std::chrono::milliseconds(500));
  ASSERT_EQ(false, intent_observer_->is_intent_received);

  // Test for Order of Signals (to benchmark scheduling issues
  // There should not be a call back on to intent observer interface
  for (it = mockS->messageSignals.begin();
       it != mockS->messageSignals.end(); ++it) {
    mockS->GtestMockSenderEmitMessageSignal(it->a0, it->a1, it->name, it->value);
  }
  //Allow time for dbus threads to terminate
  std::this_thread::sleep_for(std::chrono::milliseconds(1000));

  // Check the intent received and validate against expected intent
  unsigned i = 0;
  for (it = mockS->messageSignals.begin();
       it != mockS->messageSignals.end(); ++it) {
    ASSERT_EQ(intent_observer_->intent_received_list.at(i), it->Intent);
    i++;
  }
  intent_observer_->intent_received_list.clear();

  // Test Extended Intents i.e. Intents with Body
  // IntentManagerEvent::VOL_UPDATED_EVENT
  intent_observer_->is_intent_received = false;
  intent_observer_->intent_received_list.clear();

  mockS->GtestMockSenderEmitMessageSignal(4.5);
  std::this_thread::sleep_for(std::chrono::milliseconds(500));
  ASSERT_EQ(true, intent_observer_->is_intent_received);
  ASSERT_EQ(intent_observer_->intent_received_list.at(0), IntentManagerEvent::VOL_UPDATED_EVENT);
  intent_observer_->intent_received_list.pop_back();

  ASSERT_EQ(4.5, intent_observer_->intent_ext_received.value_double_1);

  // IntentManagerEvent::MUTE_UPDATED_EVENT
  intent_observer_->is_intent_received = false;
  intent_observer_->intent_received_list.clear();

  mockS->GtestMockSenderEmitMessageSignal(true);
  std::this_thread::sleep_for(std::chrono::milliseconds(500));
  ASSERT_EQ(true, intent_observer_->is_intent_received);
  ASSERT_EQ(intent_observer_->intent_received_list.at(0), IntentManagerEvent::MUTE_UPDATED_EVENT);
  intent_observer_->intent_received_list.pop_back();

  ASSERT_EQ(true, intent_observer_->intent_ext_received.bool_state);

  intent_observer_->is_intent_received = false;
  intent_observer_->intent_received_list.clear();

  mockS->GtestMockSenderEmitMessageSignal(false);
  std::this_thread::sleep_for(std::chrono::milliseconds(500));
  ASSERT_EQ(true, intent_observer_->is_intent_received);
  ASSERT_EQ(intent_observer_->intent_received_list.at(0), IntentManagerEvent::MUTE_UPDATED_EVENT);
  intent_observer_->intent_received_list.pop_back();

  ASSERT_EQ(false, intent_observer_->intent_ext_received.bool_state);

  syslog(LOG_INFO, "\n");
  syslog(LOG_INFO, "VoiceUIIntentManagerTest::MethodTestReceive - END");
}
// TODO(kshriniv): Dont define further tests as we cant launch a service again
// Alternative : try fork()

}  // namespace

int main(int argc, char **argv) {
  ::testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
