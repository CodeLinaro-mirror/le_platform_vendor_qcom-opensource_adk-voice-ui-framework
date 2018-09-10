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
 *  @file    AVSWakeWordObserver.cpp
 *  @brief   Implements WakeWord Callbacks for AVS solution
 *
 *  DESCRIPTION
 *    Implements WakeWord Callbacks for AVS solution
 ***************************************************************/

#include <AVSClientIntegration/AVSWakeWordObserver.h>

//JULIANO
#define syslog(level, fmt, ...) printf("SYSLOG: %s\n", fmt)

namespace voiceUIFramework {
namespace avsManager {

using namespace alexaClientSDK;

#define OK 0

AVSWakeWordObserver::AVSWakeWordObserver(std::shared_ptr<alexaClientSDK::avsCommon::avs::AudioInputStream> stream,
    std::shared_ptr<alexaClientSDK::defaultClient::DefaultClient> client,
    alexaClientSDK::capabilityAgents::aip::AudioProvider audioProvider, std::shared_ptr<voiceUIFramework::wakeword::WakeWordInterface> wakeword)
    : stream_{stream}, client_{client}, audioProvider_{audioProvider}, wakeword_{wakeword} {
  //Read VoiceUI Database
  auto voice_ui_config = voiceUIFramework::voiceUIUtils::VoiceUIConfig::getInstance();
  if (voice_ui_config) {
    //Read Voice Dump status
    voicedump_enable_ = voice_ui_config->ReadWithDefault<bool>(true, voiceUIUtils::Keys::k_framework_voice_dump_status_);
    //Read Voice Dump Path
    voicedump_path_ = voice_ui_config->ReadWithDefault<std::string>("/data", voiceUIUtils::Keys::k_framework_voice_dump_path_);
  } else {
    syslog(LOG_ERR, "VoiceUIConfig not Initialized");
    voicedump_enable_ = true;
    voicedump_path_ = "/data";
  }
  syslog(LOG_INFO, "Voice Dump Status = %d", voicedump_enable_);
  syslog(LOG_INFO, "Voice Dump for Local ASR Path = %s", voicedump_path_.c_str());

  //open dump file
  if (voicedump_enable_) {
    std::string filepath = std::string(voicedump_path_ + "/voiceDumpAVS");
    log_filename_ = fopen(filepath.c_str(), "wb");
  }

  syslog(LOG_INFO, "+++++++AVSWakeWordObserver Constructor called");
}

AVSWakeWordObserver::~AVSWakeWordObserver() {
  syslog(LOG_INFO, "------AVSWakeWordObserver Destructor called");
}

void AVSWakeWordObserver::ObserverAdded() {
  syslog(LOG_DEBUG, "AVSWakeWordObserver::ObserverAdded");
  if (create_kw_lab_stream() != 0) {
    syslog(LOG_ERR, "AVSWakeWordObserver::ObserverAdded - create_kw_lab_stream() FAILED");
  }
}

void AVSWakeWordObserver::ObserverRemoved() {
  syslog(LOG_DEBUG, "AVSWakeWordObserver::ObserverRemoved");
  return;
}

void AVSWakeWordObserver::StartRecognitionComplete() {
  syslog(LOG_DEBUG, "AVSWakeWordObserver::StartRecognitionComplete");
  return;
}

void AVSWakeWordObserver::OnNewVoiceBufferReceived(void* buf, size_t size) {
  //TODO: Platform Independent size_t conversion to uint - loss less
  syslog(LOG_DEBUG, "AVSWakeWordObserver::OnNewVoiceBuffer - Received buffer size =%d\n", size);

  // write to AVS inputStream
  audioBufferWriter_->write(buf, size / 2);

  //save audio in a file
  if (voicedump_enable_) {
    if (log_filename_ != nullptr) {
      fwrite(buf, 1, size, log_filename_);
      fflush(log_filename_);
    }
  }
}

void AVSWakeWordObserver::OnKeywordDetected(voiceUIFramework::wakeword::KwdDetectionResults res) {
  syslog(LOG_DEBUG, "AVSWakeWordObserver::OnKeywordDetected");

  //open dump file
  if (voicedump_enable_) {
    std::string filepath = std::string(voicedump_path_ + "/voiceDumpAVS");
    syslog(LOG_INFO, "AVSWakeWordObserver::OnKeywordDetected() - Voice Dump path: %s - %s", voicedump_path_.c_str(), filepath.c_str());
    std::cout << "$$$$$$$$$$$ PATH = " << filepath.c_str() << std::endl;
    log_filename_ = fopen(filepath.c_str(), "wb");
  }

  auto temp_client = client_.lock();
  if (temp_client) {
    alexaClientSDK::avsCommon::avs::AudioInputStream::Index aipBegin = res.keyword_start_index_;
    alexaClientSDK::avsCommon::avs::AudioInputStream::Index aipEnd = res.keyword_end_index_;

    auto startRecognition = false;

    //startRecognition = (temp_client->notifyOfWakeWord(audioProvider_, aipBegin, aipEnd, "ALEXA")).get();
    //FORCE TO TAP PROFIE
    startRecognition = (temp_client->notifyOfTapToTalk(audioProvider_, avsCommon::sdkInterfaces::KeyWordObserverInterface::UNSPECIFIED_INDEX)).get();
    std::cout << "#@@@@@@@@@@@@@# ############# notifyOfTapToTalk" << std::endl;

    syslog(LOG_DEBUG, "AVSWakeWordObserver::onKeyWordDetected - startRecognition Result = %d", startRecognition);
    std::cout << "#@@@@@@@@@@@@@# ############# Indices - Start= " << aipBegin << " - END= " << aipEnd << std::endl;

    //Restart ST Hal Keyword Recognition and bring Audio input processor to IDLE state if it fails to send Recognize Event.
    if (startRecognition == false) {
      syslog(LOG_ERR, "AVSWakeWordObserver::onKeyWordDetected - startRecognition  FAILED !!!!!");
      //Stop LAB because AVS was not able to initiate use case.
      wakeword_->StopAudioCapture(VoiceUIClientID::AVS_SOLUTION);
      //Stop AVS current activity (audio input processor)
      temp_client->stopForegroundActivity();
    }
  }
}

void AVSWakeWordObserver::StopRecognitionComplete() {
  syslog(LOG_DEBUG, "AVSWakeWordObserver::StopRecognitionComplete");
  //close dumpfile
  if (voicedump_enable_) {
    if (log_filename_ != nullptr) {
      fclose(log_filename_);
      log_filename_ = nullptr;
    }
  }
  return;
}

int AVSWakeWordObserver::create_kw_lab_stream() {
  int result = OK;

  if (stream_ == nullptr) {
    syslog(LOG_ERR, "AVSWakeWordObserver::ObserverAdded - create_kw_lab_stream() - assert_error: create_kw_lab_stream - m_stream == nullptr");
    result = -1;
  } else {
    //audioBuffer = m_stream;
    audioBufferWriter_ = stream_->createWriter(alexaClientSDK::avsCommon::avs::AudioInputStream::Writer::Policy::NONBLOCKABLE, true);
    if (audioBufferWriter_ == nullptr) {
      syslog(LOG_ERR, "AVSWakeWordObserver::ObserverAdded - assert_error: create_kw_lab_stream - audioBufferWriter == nullptr");
      result = -1;
    }
  }

  return result;
}

void AVSWakeWordObserver::SoundTriggerDataReceived(voiceUIFramework::wakeword::SoundTriggerData type, int value) {
  syslog(LOG_DEBUG, "AVSWakeWordObserver::SoundTriggerDataReceived %s  : %d\n", SoundTriggerDataToString(type).c_str(), value);
  return;
}

}  // namespace avsManager
}  // namespace voiceUIFramework
