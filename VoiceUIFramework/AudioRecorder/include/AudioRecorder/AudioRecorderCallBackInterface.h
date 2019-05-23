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
 *  @file    AudioRecorderCallBackInterface.h
 *  @brief   Interface to handle Audio recorder call back
 *
 *  DESCRIPTION
 *    Handles call back containing voice packages
 ***************************************************************/

#ifndef VOICEUIFRAMEWORK_AUDIORECORDER_INCLUDE_AUDIORECORDER_AUDIORECORDERCALLBACKINTERFACE_H_
#define VOICEUIFRAMEWORK_AUDIORECORDER_INCLUDE_AUDIORECORDER_AUDIORECORDERCALLBACKINTERFACE_H_

namespace voiceUIFramework {
namespace audioRecorder {

#include <cstdint>

class AudioRecorderCallBackInterface {
 public:
  virtual ~AudioRecorderCallBackInterface() = default;
  //Callback when new voice package is received
  virtual void OnNewVoiceBuffer(uint8_t* buf, uint32_t size) = 0;
  //Callback when Recognition has started to initialize voice UI Solution
  virtual bool InitializeRecognition() = 0;
};

}  // namespace audioRecorder
}  // namespace voiceUIFramework

#endif /* VOICEUIFRAMEWORK_AUDIORECORDER_INCLUDE_AUDIORECORDER_AUDIORECORDERCALLBACKINTERFACE_H_ */
