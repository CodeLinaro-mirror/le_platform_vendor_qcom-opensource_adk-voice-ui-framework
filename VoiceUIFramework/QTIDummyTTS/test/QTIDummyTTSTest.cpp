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
 *  @file    QTIDummyTTSTest.cpp
 *  @brief   brief description
 *
 *  DESCRIPTION
 *    description
 ***************************************************************/
#include <QTIDummyTTS/QTIDummyTTS.h>
#include <unistd.h>
#include "gtest/gtest.h"

namespace voiceUIFramework {
namespace voiceUIClient {

class TTSCallBack : public TTSCallBackInterface {
 public:
  bool IsTTSInitialized = false;
  bool IsTTSSpeakBegin = false;
  bool IsTTSSpeakEnd = false;
  bool IsTTSSpeakDone = false;
  bool IsTTSError = false;

  TTSCallBack() {
  }
  //broadcast TTS ready to use
  void TTSInitialized() {
    IsTTSInitialized = true;
    syslog(LOG_INFO, "TTSInitialized");

    //TODO Playback some voice Message saying that system is available.
  }

  //broadcast TTS speak has begun
  void TTSSpeakBegin() {
    IsTTSSpeakBegin = true;
    syslog(LOG_INFO, "TTSSpeakBegin");
  }

  //broadcast TTS utterance has ended
  void TTSSpeakEnd() {
    IsTTSSpeakEnd = true;
    syslog(LOG_INFO, "TTSSpeakEnd");
  }

  //broadcast all TTS utterance queue is done
  void TTSSpeakDone() {
    IsTTSSpeakDone = true;
    syslog(LOG_INFO, "TTSSpeakDone");
  }

  //broadcast TTS Errors
  void TTSError() {
    IsTTSError = true;
    syslog(LOG_ERR, "TTSError");
  }

  ~TTSCallBack() {
  }
};
}  // namespace voiceUIClient
}  // namespace voiceUIFramework

namespace voiceUIFramework {
namespace ttsEngineDummy {

// The fixture for testing class QTIDummyTTS.
class QTIDummyTTSTest : public ::testing::Test {
 protected:
  QTIDummyTTSTest() {
    // You can do set-up work for each test here.
  }

  virtual ~QTIDummyTTSTest() {
    // You can do clean-up work that doesn't throw exceptions here.
  }
  std::shared_ptr<TTSInterface> tts_client_;
  std::shared_ptr<TTSCallBack> tts_callback_;

  // If the constructor and destructor are not enough for setting up
  // and cleaning up each test, you can define the following methods:

  virtual void SetUp() {
    tts_callback_ = std::make_shared<voiceUIFramework::voiceUIClient::TTSCallBack>();
    tts_client_ = std::make_shared<voiceUIFramework::ttsEngineDummy::QTIDummyTTS>(tts_callback_);
    tts_client_->Initialize();
  }

  virtual void TearDown() {
  }
};

TEST_F(QTIDummyTTSTest, Initializetest) {
  EXPECT_TRUE(tts_callback_->IsTTSInitialized);
}

TEST_F(QTIDummyTTSTest, Speaktest) {
  EXPECT_TRUE(tts_client_->Speak());
}

TEST_F(QTIDummyTTSTest, SpeakIntenttest_VOLUME_INCREASE) {
  TTS_Intents test_intent = TTS_Intents::VOLUME_INCREASE;
  EXPECT_TRUE(tts_client_->Speak(test_intent));
  EXPECT_TRUE(tts_callback_->IsTTSSpeakBegin);
  usleep(3000000);
  EXPECT_TRUE(tts_callback_->IsTTSSpeakDone);
}

TEST_F(QTIDummyTTSTest, SpeakIntenttest_VOLUME_DECREASE) {
  TTS_Intents test_intent = TTS_Intents::VOLUME_DECREASE;
  EXPECT_TRUE(tts_client_->Speak(test_intent));
  EXPECT_TRUE(tts_callback_->IsTTSSpeakBegin);
  usleep(3000000);
  EXPECT_TRUE(tts_callback_->IsTTSSpeakDone);
}

TEST_F(QTIDummyTTSTest, SpeakIntenttest_KITCHEN_LIGHTS_ON) {
  TTS_Intents test_intent = TTS_Intents::KITCHEN_LIGHTS_ON;
  EXPECT_TRUE(tts_client_->Speak(test_intent));
  EXPECT_TRUE(tts_callback_->IsTTSSpeakBegin);
  usleep(3000000);
  EXPECT_TRUE(tts_callback_->IsTTSSpeakDone);
}

TEST_F(QTIDummyTTSTest, SpeakIntenttest_KITCHEN_LIGHTS_OFF) {
  TTS_Intents test_intent = TTS_Intents::KITCHEN_LIGHTS_OFF;
  EXPECT_TRUE(tts_client_->Speak(test_intent));
  EXPECT_TRUE(tts_callback_->IsTTSSpeakBegin);
  usleep(3000000);
  EXPECT_TRUE(tts_callback_->IsTTSSpeakDone);
}

TEST_F(QTIDummyTTSTest, SpeakIntenttest_UNKNOWN) {
  TTS_Intents test_intent = TTS_Intents::UNKNOWN;
  EXPECT_FALSE(tts_client_->Speak(test_intent));
  EXPECT_FALSE(tts_callback_->IsTTSSpeakBegin);
  usleep(3000000);
  EXPECT_FALSE(tts_callback_->IsTTSSpeakDone);
}

TEST_F(QTIDummyTTSTest, StopSpeakingtest) {
  EXPECT_TRUE(tts_client_->StopSpeaking());
}

TEST_F(QTIDummyTTSTest, IsSpeakingtest) {
  EXPECT_TRUE(tts_client_->IsSpeaking());
}
}  // namespace ttsEngineDummy
}  // namespace voiceUIFramework

int main(int argc, char **argv) {
  ::testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
