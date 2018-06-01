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
 *  @file    IPCReceiver.h
 *  @brief   brief description
 *
 *  DESCRIPTION
 *    description
 ***************************************************************/

#ifndef VOICEUIFRAMEWORK_INTENTMANAGER_INCLUDE_INTENTMANAGER_IPCSENDER_H_
#define VOICEUIFRAMEWORK_INTENTMANAGER_INCLUDE_INTENTMANAGER_IPCSENDER_H_

#include <syslog.h>
#include <iostream>
#include <map>
#include <memory>
#include <string>
#include <tuple>

#include <IntentManager/IPCDefines.h>
#include <IntentManager/IntentManagerEvent.h>
#include <VoiceUIUtils/VoiceUIConfig.h>

#include "adk/ipc/serviceemitter.h"

namespace voiceUIFramework {
namespace voiceUIIntentManager {

// Used to store events to send to the ADK IPC bus (dbus signals)
using AdkMessage = adk::ipc::Service::AdkMessageSignalPayload;

class IPCSender : public adk::ipc::Emitter {
 public:
  IPCSender();
  virtual ~IPCSender();

  // Needed by adk::ipc::Emitter
  typedef std::shared_ptr<IPCSender> Ptr;

  // Translate Intent to AdkEvent and send it using SendAdkEvent()
  int SendIntent(IntentManagerEvent intent);
  int SendIntent(IntentManagerEvent intent, IntentManagerEventExtended intent_ext);

 private:
  /* adk::ipc::Emitter */
  virtual bool StartServerService();
  // Send events to ADK IPC BUS
  void SendAdkMessage(const AdkMessage msg);

  std::map<IntentManagerEvent, std::string> intent_to_ipc_signal_map_;
};
}  // namespace voiceUIIntentManager
}  // namespace voiceUIFramework

#endif /* VOICEUIFRAMEWORK_INTENTMANAGER_INCLUDE_INTENTMANAGER_IPCSENDER_H_ */
