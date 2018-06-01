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
 *  @file    QSTHWClient.h
 *  @brief   Wakeword singleton class client for STHAL
 *
 *  DESCRIPTION
 *    WakeWord Client based on Snapdragon Voice Activation using ST HAL
 ***************************************************************/

#ifndef VOICEUIFRAMEWORK_WAKEWORD_INCLUDE_QSTHWCLIENT_H_
#define VOICEUIFRAMEWORK_WAKEWORD_INCLUDE_QSTHWCLIENT_H_

#include <syslog.h>
#include <future>
#include <iostream>
#include <map>
#include <memory>
#include <string>
#include <unordered_map>

#include <Wakeword/WakeWordInterface.h>
#include <Wakeword/WakeWordUtils.h>
#include "mm-audio/pulseaudio/qti_soundtrigger/pa_qti_soundtrigger.h"

namespace voiceUIFramework {
namespace wakeword {

#define PA_QST_MODULE_ID_PRIMARY "soundtrigger.primary"

// Voice UI Framework Database Keys in context on Wakeword
#define VUI_WAKEWORD_CONCURRENCY "voiceui.framework.clientconcurrency"

typedef void pa_qst_handle_t;
using voiceUIFramework::wakeword::KwdDetectionResults;
using voiceUIFramework::wakeword::SoundTriggerData;

// pa_qst_session_data defines the data per client/session
typedef struct pa_qst_session_data {
  //Client id of the voice-ui-framework client
  VoiceUIClientID clientid;
  sound_trigger_uuid_t vendor_uuid;
  std::string sm_file_path;
  pa_qst_ses_handle_t ses_handle;
  unsigned int num_kws;
  unsigned int num_users;

  // Record the observer actions on the wakeword session
  bool loaded;
  bool started;
  // LAB data capture variable
  // STHAL data is captured till stopcapture is true
  bool stopcapture;

  unsigned int counter;
  struct sound_trigger_recognition_config *rc_config;
  struct pa_qst_phrase_recognition_event *pa_qst_event;
  bool versioned_det_event_payload;
  std::shared_ptr<WakeWordCallBackInterface> observer_client;
  // thread object that handles a pa_event_callback
  std::thread pa_event_cb_thread_;
  // Handles concurrency on callbacks
  std::mutex pa_event_mutex_;

  bool capture_kw_buffer;
  int kw_buffer_duration_in_ms;

  //Private Database Getter functions
  bool get_capture_kw_buffer();
  int get_kw_buffer_duration_in_ms();
  std::string get_soundmodel_path();
  std::string get_vendor_uuid();

  //STHAL Data
  int target_doa_idx;
  int target_channel_idx;

  pa_qst_session_data(VoiceUIClientID client, std::shared_ptr<WakeWordCallBackInterface> observer);
  pa_qst_session_data() = delete;
  //log session data
  void log_session_data();
} pa_qst_session_data_t;

typedef std::unique_ptr<pa_qst_session_data_t> SessionDataPtr;

class QSTHWClient : public WakeWordInterface {
 public:
  ~QSTHWClient();

  // Singleton creation or assign for wakeword reference.
  static std::shared_ptr<QSTHWClient> Get();

  // Add Observer
  bool AddObserver(VoiceUIClientID client, std::shared_ptr<WakeWordCallBackInterface> observer);
  //Starts wakeword engine
  virtual int StartRecognition(VoiceUIClientID client_id);
  virtual int StartRecognition();
  //keyword detected notification
  virtual void KeywordRecognized();
  //Stops wakeword engine
  virtual int StopRecognition();
  virtual int StopRecognition(VoiceUIClientID client_id);

  //Stops audio capture (LAB) once keyword is detected
  virtual void StopAudioCapture(VoiceUIClientID client_id);
  // Remove observer
  virtual bool RemoveObserver(VoiceUIClientID client);

  //shutdown wake word engine
  //virtual void Shutdown();

  //Restarts QSTHWClient
  void ReinitializeWakeWord();
  //Gets direction of arrival notification
  int GetDOADirection(VoiceUIClientID client);
  //Gets Channel Index to be used during multi-turn conversation using Audio Recorder interface.
  int GetChannelIndex(VoiceUIClientID client);

  // transient call back common to all sessions for the call back
  //
  static void pa_event_callback(struct sound_trigger_recognition_event *event, void *sessionHndl);

  // session specific thread call back
  void pa_event_handler_thread(int index);


  // Map stores the global (applied as whole on STHAL irrespective of client) wakeword params from the database
  // Applied at Initiaize to set paramters on STHAL
  // TODO; Do we need these parameters  for each client-specific session?
  // If yes, we need to expose these on the wake word Interface
  // Examples
  // PA_QST_PARAMETER_CUSTOM_CHANNEL_MIXING,
  // PA_QST_PARAMETER_SESSION_PAUSE,
  // PA_QST_PARAMETER_BAD_MIC_CHANNEL_INDEX,
  // PA_QST_PARAMETER_EC_REF_DEVICE

  static std::map<std::string, std::string> global_wakeword_params;
  // Voice Dump Settings
  static bool voice_dump_enabled_;
  static const char *voice_dump_path_;

  // Map stores the client specific wakeword params from the database
  // Applied at Initiaize to set paramters on STHAL
  // TODO; Do we need these parameters  for each active session?
  // If yes, we need to expose these on the wake word Interface
  // Example
  // SOUND_MODEL_PATH etc

  std::map<std::string, std::string> client_wakeword_params;

 private:
  QSTHWClient();

  //singleton reference for QSTHWClient
  static std::weak_ptr<QSTHWClient> qsthwClient_ptr_;

  // std::future to manage sequential access to pa_qti_sound_trigger
  // TODO  std::future pa_access_future;
  // Internal private functions to access pa_pti_soundtrigger library
  // Private functions abstracted to call APIs of pa-qti-soundtrigger

  int pa_process_initialize();
  void pa_process_detection_event(SessionDataPtr &session_data, KwdDetectionResults &res);
  void pa_capture_lab_data(SessionDataPtr &session_data);
  bool pa_process_add_observer(SessionDataPtr &session_data);
  int pa_process_deinitialize();
  bool pa_process_remove_observer(SessionDataPtr &session_data);
  bool pa_process_start_recognition(SessionDataPtr &session_data);
  bool pa_process_stop_recognition(SessionDataPtr &session_data);
  bool pa_process_get_data(SoundTriggerData type, SessionDataPtr &session_data);
  bool pa_process_set_global_params(std::string kv_pair);

  // Callfunctions
  // Utility function to get session data pointer from pa handle
  bool GetClientIdFromHdl(pa_qst_ses_handle_t hdl, VoiceUIClientID &clientid);

  void LoadWakeWordDatabase();
  bool GetVoiceDumpEnabled();
  std::string GetVoiceDumpPath();
  //int RemoveAllObservers();

  //PA related private members
  const pa_qst_handle_t *pa_qst_handle;
  // Maps a client to client specific qst data
  std::unordered_map<int, SessionDataPtr> client_data_map_;

  // TODO: Synchronise incoming observerclient threads and call back threads
  std::mutex wakeword_mutex_;
};

}  // namespace wakeword
}  // namespace voiceUIFramework

#endif /* VOICEUIFRAMEWORK_WAKEWORD_INCLUDE_QSTHWCLIENT_H_ */
