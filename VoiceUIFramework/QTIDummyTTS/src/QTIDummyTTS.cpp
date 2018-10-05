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
 *  @file    QTIDummyTTS.cpp
 *  @brief   Dummy TTS  that plays prompt files
 *
 *  DESCRIPTION
 *
 ***************************************************************/
#include <QTIDummyTTS/QTIDummyTTS.h>

std::string volume_increase = "file:///data/voice-ui-framework/Volume_Increase.wav";
std::string volume_decrease = "file:///data/voice-ui-framework/Voulme_Decrease.wav";
std::string KL_ON = "file:///data/voice-ui-framework/Kitchen_Lights_On.wav";
std::string KL_OFF = "file:///data/voice-ui-framework/Kitchen_Lights_Off.wav";

namespace voiceUIFramework {
namespace ttsEngineDummy {

QTIDummyTTS::QTIDummyTTS() {
  syslog(LOG_INFO, "+++QTIDummyTTS::QTIDummyTTS - QTIDummyTTS Built!");
}

QTIDummyTTS::QTIDummyTTS(std::shared_ptr<voiceUIFramework::voiceUIClient::TTSCallBackInterface> tts_callback)
    : tts_callback_{tts_callback} {
  syslog(LOG_INFO, "+++QTIDummyTTS::QTIDummyTTS - QTIDummyTTS Built!");
}

bool QTIDummyTTS::Initialize() {
  syslog(LOG_INFO, "QTIDummyTTS::Initalise");
  std::string appname = "VoiceUI-QTIDummyTTS";

  player = adk::MediaPlayer::Create(appname,adk::MediaPlayer::StreamType::Cue);

  if (!player) {
    syslog(LOG_INFO, "adk::MediaPlayer::Create() - Error to create Media player instance");
    return false;
  }

  syslog(LOG_INFO, "adk::MediaPlayer::Create() - Created Media player instance");

  //register callbacks for Mediaplayer
  auto onEndOfStream = std::bind(std::mem_fn(&QTIDummyTTS::OnEndOfStream), this);
  auto onError = std::bind(std::mem_fn(&QTIDummyTTS::OnError), this, std::placeholders::_1, std::placeholders::_2, std::placeholders::_3);
  player->SetOnEndOfStreamCb(onEndOfStream);
  player->SetOnErrorCb(onError);

  //Notify ModularManager that TTS has Initialized
  tts_callback_->TTSInitialized();

  return true;
}

bool QTIDummyTTS::Speak() {
  syslog(LOG_INFO, "QTIDummyTTS::Speak");
  return true;
}

bool QTIDummyTTS::Speak(TTS_Intents &intent) {
  syslog(LOG_INFO, "QTIDummyTTS::Speak(TTS_Intents &intent)");
  bool seturi_res = false;

  if (intent == TTS_Intents::VOLUME_INCREASE) {
    seturi_res = player->SetSource(volume_increase);
  } else if (intent == TTS_Intents::VOLUME_DECREASE) {
    seturi_res = player->SetSource(volume_decrease);
  } else if (intent == TTS_Intents::KITCHEN_LIGHTS_ON) {
    seturi_res = player->SetSource(KL_ON);
  } else if (intent == TTS_Intents::KITCHEN_LIGHTS_OFF) {
    seturi_res = player->SetSource(KL_OFF);
  }

  if (seturi_res) {
    syslog(LOG_INFO, "player->Play() - Started playing the intent");
  player->Play();

  //Notify ModularManager that TTS has started
  tts_callback_->TTSSpeakBegin();

  } else {
    syslog(LOG_INFO, "player->SetUri - Failed to  Set URI");
    return false;
  }

  return true;
}

bool QTIDummyTTS::StopSpeaking() {
  syslog(LOG_INFO, "QTIDummyTTS::StopSpeaking");

  //Do Nothing
  return true;
}

bool QTIDummyTTS::IsSpeaking() {
  syslog(LOG_INFO, "QTIDummyTTS::IsSpeaking");
  //Do Nothing
  return true;
}

void QTIDummyTTS::Shutdown() {
  syslog(LOG_INFO, "QTIDummyTTS::Shutdown");
  //delete the media player instance
}

QTIDummyTTS::~QTIDummyTTS() {
  syslog(LOG_INFO, "---QTIDummyTTS::~QTIDummyTTS");
}

void QTIDummyTTS::OnEndOfStream(void) {
  syslog(LOG_INFO, "QTIDummyTTS::OnEndOfStream");
  //Notify ModularManager that TTS has ended
  tts_callback_->TTSSpeakDone();
}

void QTIDummyTTS::OnError(adk::MediaPlayer::ErrorType error_type,
    std::string error_msg, std::string debug_msg) {
  syslog(LOG_INFO, "QTIDummyTTS::OnError");
  //Notify ModularManager that TTS has failed
  tts_callback_->TTSError();
}

}  // namespace ttsEngineDummy
}  // namespace voiceUIFramework
