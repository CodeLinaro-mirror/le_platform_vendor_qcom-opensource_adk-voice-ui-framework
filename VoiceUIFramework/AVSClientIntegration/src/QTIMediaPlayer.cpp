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
 *  @file    QTIMediaPlayer.cpp
 *  @brief   
 *
 *  DESCRIPTION
 *
 ***************************************************************/

#include <cmath>
#include <cstring>
#include <unordered_map>

#include <AVSCommon/AVS/Attachment/AttachmentReader.h>
#include <AVSCommon/AVS/SpeakerConstants/SpeakerConstants.h>
#include <AVSCommon/Utils/Memory/Memory.h>
#include <PlaylistParser/PlaylistParser.h>
#include <PlaylistParser/UrlContentToAttachmentConverter.h>

#include <MediaPlayer/AttachmentReaderSource.h>
#include <MediaPlayer/ErrorTypeConversion.h>
#include <MediaPlayer/IStreamSource.h>
#include <MediaPlayer/Normalizer.h>

#include <AVSClientIntegration/QTIMediaPlayer.h>

/// The interval to wait (in milliseconds) between successive attempts to read audio data when none is available.
//ToDo need to remove extra intervals after integration test
static const guint RETRY_INTERVALS_MILLISECONDS[] = {0, 10, 10, 10, 20, 20, 50, 100, 200, 300, 400, 500, 600, 700, 800, 900, 1000, 2000, 3000, 4000, 5000};

namespace alexaClientSDK {
namespace mediaPlayer {

using namespace avsCommon::avs::attachment;
using namespace avsCommon::avs::speakerConstants;
using namespace avsCommon::sdkInterfaces;
using namespace avsCommon::utils;
using namespace avsCommon::utils::mediaPlayer;
using namespace avsCommon::utils::memory;
using namespace avsCommon::utils::configuration;

//ToDo need to check Mediaplyer:: or QCMediaplyer::
/// A counter used to increment the source id when a new source is set.
static QTIMediaPlayer::SourceId g_id{0};

//ToDo need to check Mediaplyer:: or QCMediaplyer::
/// A link to @c MediaPlayerInterface::ERROR.
static const QTIMediaPlayer::SourceId ERROR_SOURCE_ID = QTIMediaPlayer::ERROR;

/// GStreamer Volume Element Minimum.
static const int8_t GST_SET_VOLUME_MIN = 0;

/// GStreamer Volume Element Maximum.
static const int8_t GST_SET_VOLUME_MAX = 1;

/// GStreamer Volume Adjust Minimum.
static const int8_t GST_ADJUST_VOLUME_MIN = -1;

/// GStreamer Volume Adjust Maximum.
static const int8_t GST_ADJUST_VOLUME_MAX = 1;

/// Represents the zero volume to avoid the actual 0.0 value. Used as a fix for GStreamer crashing on 0 volume for PCM.
//static const gdouble VOLUME_ZERO = 0.0000001;
static const double VOLUME_ZERO = 0.0;

std::shared_ptr<QTIMediaPlayer> QTIMediaPlayer::create(
    std::shared_ptr<avsCommon::sdkInterfaces::HTTPContentFetcherInterfaceFactoryInterface> contentFetcherFactory,
    SpeakerInterface::Type type,
    std::string name) {
  syslog(LOG_INFO, "QTIMediaPlayer: createCalled ");

  std::shared_ptr<QTIMediaPlayer> mediaPlayer(new QTIMediaPlayer(contentFetcherFactory, type, name));
  if (mediaPlayer->init(name)) {
    return mediaPlayer;
  } else {
    return nullptr;
  }
};

QTIMediaPlayer::~QTIMediaPlayer() {
  syslog(LOG_INFO, "~QTIMediaPlayerCalled");
  cleanUpSource();
}

//ToDo need to remove promise and future if there is no blocking call (big change)

QTIMediaPlayer::SourceId QTIMediaPlayer::setSource(
    std::shared_ptr<avsCommon::avs::attachment::AttachmentReader> reader,
    const avsCommon::utils::AudioFormat* audioFormat) {
  syslog(LOG_INFO, "QTIMediaPlayer : setSourceCalled and sourceType = AttachmentReader");
  std::promise<QTIMediaPlayer::SourceId> promise;
  auto future = promise.get_future();

  handleSetAttachmentReaderSource(std::move(reader), &promise, audioFormat);

  return future.get();
}

QTIMediaPlayer::SourceId QTIMediaPlayer::setSource(std::shared_ptr<std::istream> stream, bool repeat) {
  syslog(LOG_INFO, "QTIMediaPlayer : setSourceCalled and sourceType = istream");
  std::promise<QTIMediaPlayer::SourceId> promise;
  auto future = promise.get_future();

  handleSetIStreamSource(stream, repeat, &promise);

  return future.get();
}

QTIMediaPlayer::SourceId QTIMediaPlayer::setSource(const std::string& url, std::chrono::milliseconds offset) {
  syslog(LOG_INFO, "QTIMediaPlayer : setSourceForUrlCalled and url = %s ", url.c_str());
  std::promise<QTIMediaPlayer::SourceId> promise;
  auto future = promise.get_future();

  handleSetUrlSource(url, offset, &promise);

  return future.get();
}

uint64_t QTIMediaPlayer::getNumBytesBuffered() {
  syslog(LOG_INFO, "QTIMediaPlayer : getNumBytesBuffered ");
  if (player) {
    syslog(LOG_INFO, "QTIMediaPlayer : getNumBytesBuffered : ADK-MP GetBufferLevelCalled");
    return player->GetBufferLevel();
  } else {
    syslog(LOG_INFO, "QTIMediaPlayer : getNumBytesBuffered : ADK-MP error nullptr");
  }
  syslog(LOG_INFO, "QTIMediaPlayer : getNumBytesBuffered : 0");
  return 0;
}

bool QTIMediaPlayer::play(QTIMediaPlayer::SourceId id) {
  syslog(LOG_INFO, "QTIMediaPlayer : playCalled");
  std::promise<bool> promise;
  auto future = promise.get_future();

  handlePlay(id, &promise);

  return future.get();
}

bool QTIMediaPlayer::stop(QTIMediaPlayer::SourceId id) {
  syslog(LOG_INFO, "QTIMediaPlayer : stopCalled");
  std::promise<bool> promise;
  auto future = promise.get_future();

  handleStop(id, &promise);

  return future.get();
}

bool QTIMediaPlayer::pause(QTIMediaPlayer::SourceId id) {
  syslog(LOG_INFO, "QTIMediaPlayer : pausedCalled");
  std::promise<bool> promise;
  auto future = promise.get_future();

  handlePause(id, &promise);

  return future.get();
}

bool QTIMediaPlayer::resume(QTIMediaPlayer::SourceId id) {
  syslog(LOG_INFO, "QTIMediaPlayer : resumeCalled");

  std::promise<bool> promise;
  auto future = promise.get_future();

  handleResume(id, &promise);

  return future.get();
}

std::chrono::milliseconds QTIMediaPlayer::getOffset(QTIMediaPlayer::SourceId id) {
  syslog(LOG_INFO, "QTIMediaPlayer : getOffsetCalled");

  std::promise<std::chrono::milliseconds> promise;
  auto future = promise.get_future();

  handleGetOffset(id, &promise);

  return future.get();
}

void QTIMediaPlayer::setObserver(std::shared_ptr<MediaPlayerObserverInterface> observer) {
  syslog(LOG_INFO, "QTIMediaPlayer : setObserverCalled");
  std::promise<void> promise;
  auto future = promise.get_future();

  handleSetObserver(&promise, observer);

  future.wait();
}

bool QTIMediaPlayer::setVolume(int8_t volume) {
  syslog(LOG_INFO, "QTIMediaPlayer : setVolumeCalled=%d", volume);

  std::promise<bool> promise;
  auto future = promise.get_future();

  handleSetVolume(&promise, volume);

  return future.get();
}

void QTIMediaPlayer::handleSetVolumeInternal(double gstVolume) {
  syslog(LOG_INFO, "QTIMediaPlayer : handleSetVolumeInternal: and gstVolume=%f", gstVolume);
  if (gstVolume == 0) {
    //g_object_set(m_pipeline.volume, "volume", VOLUME_ZERO, NULL);

    auto res = player->SetVolume(VOLUME_ZERO);
    if (!res) {
      syslog(LOG_INFO, "QTIMediaPlayer : handleSetVolumeInternal SetVolume(VOLUME_ZERO) Fail");
    }
  } else {
    // g_object_set(m_pipeline.volume, "volume", gstVolume, NULL);
    auto res = player->SetVolume(gstVolume);
    if (!res) {
      syslog(LOG_INFO, "QTIMediaPlayer : handleSetVolumeInternal SetVolume(gstVolume) Fail");
    }
  }
}

void QTIMediaPlayer::handleSetVolume(std::promise<bool>* promise, int8_t volume) {
  syslog(LOG_INFO, "QTIMediaPlayer : handleSetVolumeCalled new_volume=%d", volume);

  //*************** added to avoid infinite loop : do not call setvolume if previous volume is same as new volume************************
  auto toAVSVolume =
      Normalizer::create(GST_SET_VOLUME_MIN, GST_SET_VOLUME_MAX, AVS_SET_VOLUME_MIN, AVS_SET_VOLUME_MAX);
  if (!toAVSVolume) {
    syslog(LOG_INFO, "QTIMediaPlayer :handleSetVolumeCalledFailed reason : createNormalizerFailed");
    promise->set_value(false);
    return;
  }

  double avsVolume;
  double gstVolume1;

  gstVolume1 = player->GetVolume();

  if (!toAVSVolume->normalize(gstVolume1, &avsVolume)) {
    syslog(LOG_INFO, "QTIMediaPlayer : handleSetVolumeCalledFailed reason : normalizeVolumeFailed");
    promise->set_value(false);
    return;
  }

  // AVS Volume will be between 0 and 100.
  int8_t prev_volume = static_cast<int8_t>(std::round(avsVolume));
  syslog(LOG_INFO, "QTIMediaPlayer : handleSetVolumeCalled prev_volume=%d", prev_volume);

  if (volume == prev_volume) {
    syslog(LOG_INFO, "QTIMediaPlayer : handleSetVolumeCalled: new_volume is same as prev_volume so return");
    promise->set_value(true);
    return;
  }
  syslog(LOG_INFO, "QTIMediaPlayer : handleSetVolumeCalled: new_volume!= prev_volume ");

  //*************** added to avoid infinite loop************************

  auto toGstVolume =
      Normalizer::create(AVS_SET_VOLUME_MIN, AVS_SET_VOLUME_MAX, GST_SET_VOLUME_MIN, GST_SET_VOLUME_MAX);
  if (!toGstVolume) {
    syslog(LOG_INFO, "QTIMediaPlayer : handleSetVolumeFailed  reason: createNormalizerFailed");
    promise->set_value(false);
    return;
  }
  double gstVolume;

  if (!toGstVolume->normalize(volume, &gstVolume)) {
    syslog(LOG_INFO, "QTIMediaPlayer : handleSetVolumeFailed  reason: normalizeVolumeFailed");
    promise->set_value(false);
    return;
  }
  handleSetVolumeInternal(gstVolume);
  promise->set_value(true);
}

bool QTIMediaPlayer::adjustVolume(int8_t delta) {
  syslog(LOG_INFO, "QTIMediaPlayer : adjustVolumeCalled=%d", delta);

  std::promise<bool> promise;
  auto future = promise.get_future();

  handleAdjustVolume(&promise, delta);

  return future.get();
}

void QTIMediaPlayer::handleAdjustVolume(std::promise<bool>* promise, int8_t delta) {
  syslog(LOG_INFO, "QTIMediaPlayer : handleAdjustVolumeCalled and delta =%d", delta);
  auto toGstDeltaVolume =
      Normalizer::create(AVS_ADJUST_VOLUME_MIN, AVS_ADJUST_VOLUME_MAX, GST_ADJUST_VOLUME_MIN, GST_ADJUST_VOLUME_MAX);

  if (!toGstDeltaVolume) {
    syslog(LOG_INFO, "QTIMediaPlayer : handleAdjustVolumeFailed  reason: createNormalizerFailed");
    promise->set_value(false);
    return;
  }

  double gstVolume;
  //g_object_get(m_pipeline.volume, "volume", &gstVolume, NULL);
  gstVolume = player->GetVolume();

  double gstDelta;
  if (!toGstDeltaVolume->normalize(delta, &gstDelta)) {
    syslog(LOG_INFO, "QTIMediaPlayer : adjustVolumeFailed  reason: normalizeVolumeFailed");
    promise->set_value(false);
    return;
  }

  gstVolume += gstDelta;

  // If adjustment exceeds bounds, cap at max/min.
  gstVolume = std::min(gstVolume, static_cast<double>(GST_SET_VOLUME_MAX));
  gstVolume = std::max(gstVolume, static_cast<double>(GST_SET_VOLUME_MIN));

  handleSetVolumeInternal(gstVolume);

  promise->set_value(true);
}

bool QTIMediaPlayer::setMute(bool mute) {
  syslog(LOG_INFO, "QTIMediaPlayer : setMuteCalled=%d", mute);

  std::promise<bool> promise;
  auto future = promise.get_future();

  handleSetMute(&promise, mute);

  return future.get();
}

void QTIMediaPlayer::handleSetMute(std::promise<bool>* promise, bool mute) {
  syslog(LOG_INFO, "QTIMediaPlayer : handleSetMuteCalled new_mute=%d", mute);

  //*************** added to avoid infinite loop :do not call setmute if previous mute is same as new mute************************
  bool prev_mute = player->GetMute();

  syslog(LOG_INFO, "QTIMediaPlayer : handleSetMuteCalled prev_mute=%d", prev_mute);

  if (mute == prev_mute) {
    syslog(LOG_INFO, "QTIMediaPlayer : handleSetMuteCalled: new_mute is same as prev_mute so return");
    promise->set_value(true);
    return;
  }
  syslog(LOG_INFO, "QTIMediaPlayer : handleSetMuteCalled: new_mute!= prev_mute ");

  //*************** added to avoid infinite loop : do not call setvolume if previous volume is same as new volume************************

  player->SetMute(mute);

  promise->set_value(true);
}

bool QTIMediaPlayer::getSpeakerSettings(SpeakerInterface::SpeakerSettings* settings) {
  syslog(LOG_INFO, "QTIMediaPlayer : getSpeakerSettingsCalled");

  std::promise<bool> promise;
  auto future = promise.get_future();

  handleGetSpeakerSettings(&promise, settings);

  return future.get();
}
void QTIMediaPlayer::handleGetSpeakerSettings(
    std::promise<bool>* promise,
    avsCommon::sdkInterfaces::SpeakerInterface::SpeakerSettings* settings) {
  syslog(LOG_INFO, "QTIMediaPlayer : handleGetSpeakerSettingsCalled");
  if (!settings) {
    syslog(LOG_INFO, "QTIMediaPlayer : getSpeakerSettingsFailed reason : nullSettings");
    promise->set_value(false);
    return;
  }

  auto toAVSVolume =
      Normalizer::create(GST_SET_VOLUME_MIN, GST_SET_VOLUME_MAX, AVS_SET_VOLUME_MIN, AVS_SET_VOLUME_MAX);
  if (!toAVSVolume) {
    syslog(LOG_INFO, "QTIMediaPlayer : handleGetSpeakerSettingsFailed reason : createNormalizerFailed");
    promise->set_value(false);
    return;
  }

  double avsVolume;
  double gstVolume;
  bool mute;
  //g_object_get(m_pipeline.volume, "volume", &gstVolume, "mute", &mute, NULL);
  gstVolume = player->GetVolume();
  mute = player->GetMute();

  if (!toAVSVolume->normalize(gstVolume, &avsVolume)) {
    syslog(LOG_INFO, "QTIMediaPlayer : handleGetSpeakerSettingsFailed reason : normalizeVolumeFailed");
    promise->set_value(false);
    return;
  }

  // AVS Volume will be between 0 and 100.
  settings->volume = static_cast<int8_t>(std::round(avsVolume));
  settings->mute = mute;

  syslog(LOG_INFO, "QTIMediaPlayer : handleGetSpeakerSettings: volume=%d and mute=%d", settings->volume, settings->mute);
  promise->set_value(true);
}

SpeakerInterface::Type QTIMediaPlayer::getSpeakerType() {
  syslog(LOG_INFO, "QTIMediaPlayer : getSpeakerTypeCalled");
  return m_speakerType;
}

QTIMediaPlayer::QTIMediaPlayer(
    std::shared_ptr<avsCommon::sdkInterfaces::HTTPContentFetcherInterfaceFactoryInterface> contentFetcherFactory,
    SpeakerInterface::Type type,
    std::string name)
    : RequiresShutdown{name}, m_contentFetcherFactory{contentFetcherFactory}, m_speakerType{type}, m_playbackStartedSent{false}, m_playbackFinishedSent{false}, m_isPaused{false}, m_isBufferUnderrun{false}, m_playerObserver{nullptr}, m_currentId{ERROR}, m_playPending{false}, m_pausePending{false}, m_resumePending{false}, m_pauseImmediately{false}, player{nullptr}, m_oldstateisplay{false}, m_stopcalled{false}, m_sourceRetryCount{0} {
}

void QTIMediaPlayer::tearDownTransientPipelineElements() {
  ACSDK_DEBUG9(LX("tearDownTransientPipelineElements"));
  saveOffsetBeforeTeardown();
  if (m_currentId != ERROR_SOURCE_ID) {
    sendPlaybackStopped();
  }
  m_currentId = ERROR_SOURCE_ID;
  //ToDo need to check how to call stop()
  cleanUpSource();
  m_offsetManager.clear();
  m_playPending = false;
  m_pausePending = false;
  m_resumePending = false;
  m_pauseImmediately = false;
  m_playbackStartedSent = false;
  m_playbackFinishedSent = false;
  m_isPaused = false;
  m_isBufferUnderrun = false;
  m_oldstateisplay = false;
  m_stopcalled = false;
  //IsoffsetGreaterThanZero = false;
}

void QTIMediaPlayer::saveOffsetBeforeTeardown() {
  syslog(LOG_INFO, "QTIMediaPlayer : saveOffsetBeforeTeardown ");
  if (player) {
    syslog(LOG_INFO, "QTIMediaPlayer : saveOffsetBeforeTeardown : ADK-MP - GetPositionCalled");
    std::chrono::nanoseconds res = player->GetPosition();

    if (res != std::chrono::nanoseconds(0)) {
      std::chrono::milliseconds startStreamingPoint = std::chrono::milliseconds::zero();

      if (m_urlConverter) {
        startStreamingPoint = m_urlConverter->getStartStreamingPoint();
      }
      m_offsetBeforeTeardown =
          (startStreamingPoint + std::chrono::duration_cast<std::chrono::milliseconds>(res));

      return;
    } else {
      syslog(LOG_INFO, "QTIMediaPlayer : saveOffsetBeforeTeardown : ADK-MP - GetPosition failed");
      m_offsetBeforeTeardown = MEDIA_PLAYER_INVALID_OFFSET;
      return;
    }
  } else {
    syslog(LOG_INFO, "QTIMediaPlayer : saveOffsetBeforeTeardown : ADK-MP - error nullptr");
    m_offsetBeforeTeardown = MEDIA_PLAYER_INVALID_OFFSET;
  }
}

bool QTIMediaPlayer::init(std::string type) {
  syslog(LOG_INFO, "QTIMediaPlayer : init ");

  //To-do need to check which StreamType to choose at the time creation
  std::unique_ptr<adk::MediaPlayer> temp_player;
  if (type == "SpeakMediaPlayer") {
    temp_player = adk::MediaPlayer::Create("VoiceUI-QTI-SpeakMediaPlayer", adk::MediaPlayer::StreamType::VoiceUI);
  } else if (type == "AudioMediaPlayer") {
    temp_player = adk::MediaPlayer::Create("VoiceUI-QTI-AudioMediaPlayer", adk::MediaPlayer::StreamType::Music);
  } else if (type == "NotificationsMediaPlayer") {
    temp_player = adk::MediaPlayer::Create("VoiceUI-QTI-NotificationsMediaPlayer", adk::MediaPlayer::StreamType::Cue);
  } else if (type == "BluetoothMediaPlayer") {
    temp_player = adk::MediaPlayer::Create("VoiceUI-QTI-BluetoothMediaPlayer", adk::MediaPlayer::StreamType::Music);
  } else if (type == "RingtoneMediaPlayer") {
    temp_player = adk::MediaPlayer::Create("VoiceUI-QTI-RingtoneMediaPlayer", adk::MediaPlayer::StreamType::Tone);
  } else if (type == "AlertsMediaPlayer") {
    temp_player = adk::MediaPlayer::Create("VoiceUI-QTI-AlertsMediaPlayer", adk::MediaPlayer::StreamType::Alarm);
  } else if (type == "UnitTestMediaPlayer") {
    temp_player = adk::MediaPlayer::Create("VoiceUI-QTI-UnitTestMediaPlayer", adk::MediaPlayer::StreamType::Cue);
  } else {
    syslog(LOG_INFO, "QTIMediaPlayer : init : ADK-MP no match found to create");
  }

  if (temp_player != nullptr) {
    player = std::move(temp_player);
    syslog(LOG_INFO, "QTIMediaPlayer : init :  ADK-MP =%s - created successfully", type.c_str());
  } else {
    syslog(LOG_INFO, "QTIMediaPlayer : init:  ADK-MP=%s - error to create", type.c_str());
    return false;
  }

  //register callbacks for Adk-Mediaplayer
  syslog(LOG_INFO, "QTIMediaPlayer : init: register callbacks for ADK-MP=%s", type.c_str());
  auto OnEndOfStream = std::bind(std::mem_fn(&QTIMediaPlayer::OnEndOfStream), this);
  auto OnError_Adk = std::bind(std::mem_fn(&QTIMediaPlayer::OnError_Adk), this, std::placeholders::_1, std::placeholders::_2, std::placeholders::_3);
  auto OnStateChanged = std::bind(std::mem_fn(&QTIMediaPlayer::OnStateChanged), this, std::placeholders::_1);
  auto OnBuffering = std::bind(std::mem_fn(&QTIMediaPlayer::OnBuffering), this, std::placeholders::_1);
  auto OnMetadataChanged = std::bind(std::mem_fn(&QTIMediaPlayer::OnMetadataChanged), this);

  player->SetOnEndOfStreamCb(OnEndOfStream);
  player->SetOnErrorCb(OnError_Adk);
  player->SetOnStateChangedCb(OnStateChanged);
  player->SetBufferingCb(OnBuffering);
  player->SetOnMetadataChangedCb(OnMetadataChanged);

  return true;
}

bool QTIMediaPlayer::queryIsSeekable(bool* isSeekable) {
  syslog(LOG_INFO, "QTIMediaPlayer : queryIsSeekable ");
  if (player) {
    bool res = player->IsSeekable();
    if (res) {
      *isSeekable = true;
      return true;
    } else {
      syslog(LOG_INFO, "QTIMediaPlayer : queryIsSeekable : ADK-MP - isseekableFail");
      return false;
    }
  } else {
    syslog(LOG_INFO, "QTIMediaPlayer : queryIsSeekable : ADK-MP - error nullptr");
    return false;
  }
  //ToDo check if it can be removed
  return true;
}

bool QTIMediaPlayer::seek() {
  bool seekSuccessful = true;
  syslog(LOG_INFO, "QTIMediaPlayer : seek ");
  if (!m_offsetManager.isSeekable() || !m_offsetManager.isSeekPointSet()) {
    syslog(LOG_INFO, "QTIMediaPlayer : seekFailed reason isSeekable and seekPointSet is not set ");
    seekSuccessful = false;
  } else {
    if (player) {
      syslog(LOG_INFO, "QTIMediaPlayer : seek : ADK-MP - seek Called");
      auto res = player->Seek(std::chrono::milliseconds(m_offsetManager.getSeekPoint()));
      if (res == adk::MediaPlayer::Failure) {
        syslog(LOG_INFO, "QTIMediaPlayer : seek : ADK-MP - seek failed");
        seekSuccessful = false;
      }
    } else {
      syslog(LOG_INFO, "QTIMediaPlayer : seek : ADK-MP - error nullptr");
      seekSuccessful = false;
    }
  }
  m_offsetManager.clear();
  return seekSuccessful;
}

void QTIMediaPlayer::onError() {
  syslog(LOG_INFO, "QTIMediaPlayer : onError");
  sendPlaybackError(ErrorType::MEDIA_ERROR_INTERNAL_DEVICE_ERROR, "streamingError");
}

void QTIMediaPlayer::doShutdown() {
  syslog(LOG_INFO, "QTIMediaPlayer : doShutdown");

  if (player) {
    m_stopcalled = true;
    auto res = player->Stop();

    if (res == adk::MediaPlayer::Failure) {
      syslog(LOG_INFO, "QTIMediaPlayer : doShutdown() : ADK-MP - stopFail");
    }
  } else {
    syslog(LOG_INFO, "QTIMediaPlayer : doShutdown() :- ADK-MP player is nullptr");
  }

  if (m_urlConverter) {
    m_urlConverter->shutdown();
  }
  m_urlConverter.reset();
  m_playerObserver.reset();
}

void QTIMediaPlayer::tryread_AttachementReader(size_t size_needed) {
  syslog(LOG_INFO, "QTIMediaPlayer : tryread_AR size_needed=%d", size_needed);

  if (Attachment_Reader == nullptr) {
    syslog(LOG_INFO, "QTIMediaPlayer : tryread_AR failed reason AR Is NullPtr ");
    return;
  }
  std::vector<uint8_t> result(size_needed);

  auto status = AttachmentReader::ReadStatus::OK;
  syslog(LOG_INFO, "QTIMediaPlayer :: tryread_AR Reading to local buffer from AR");
  auto size_filled = Attachment_Reader->read(result.data(), result.size(), &status, std::chrono::milliseconds(1));
  syslog(LOG_INFO, "QTIMediaPlayer :: tryread_AR Reading DONE size_filled=%d", size_filled);

  if (size_filled > 0 && size_filled < size_needed) {
    result.resize(size_filled);
  }

  switch (status) {
    case AttachmentReader::ReadStatus::CLOSED:
      if (0 == size_filled) {
        break;
      }
    // Fall through if some data was read.
    case AttachmentReader::ReadStatus::OK:
    case AttachmentReader::ReadStatus::OK_WOULDBLOCK:
    // Fall through to retry reading later.
    case AttachmentReader::ReadStatus::OK_TIMEDOUT:
      if (size_filled > 0) {
        syslog(LOG_INFO, "QTIMediaPlayer : tryread_AR - PushBuffer called ");
        m_sourceRetryCount = 0;
        auto res = player->PushBuffer(result.data(), size_filled);

        if (!res) {
          syslog(LOG_INFO, "QTIMediaPlayer : tryread_AR - PushBuffer failed");
          break;
        }
      } else {
        syslog(LOG_INFO, "QTIMediaPlayer : tryread_AR - size_filled<0 so retrying ");
        //ToDo delete vector array
        //	std::vector<uint8_t>().swap(result);
        if (m_sourceRetryCount < (sizeof(RETRY_INTERVALS_MILLISECONDS) / sizeof(RETRY_INTERVALS_MILLISECONDS[0]))) {
          auto interval = RETRY_INTERVALS_MILLISECONDS[m_sourceRetryCount];
          m_sourceRetryCount++;

          auto len = (sizeof(RETRY_INTERVALS_MILLISECONDS) / sizeof(RETRY_INTERVALS_MILLISECONDS[0]));
          syslog(LOG_INFO, "QTIMediaPlayer : tryread_AR - size_filled<0 :: totalelements=%d and m_sourceRetryCount=%d", len, m_sourceRetryCount);

          std::this_thread::sleep_for(std::chrono::milliseconds(interval));
          syslog(LOG_INFO, "QTIMediaPlayer : tryread_AR- size_filled<0 :: Recursivecall tryread_AR");
          tryread_AttachementReader(size_needed);
        }
      }
      return;
    case AttachmentReader::ReadStatus::ERROR_OVERRUN:
    case AttachmentReader::ReadStatus::ERROR_BYTES_LESS_THAN_WORD_SIZE:
    case AttachmentReader::ReadStatus::ERROR_INTERNAL:
      auto error = static_cast<int>(status);
      syslog(LOG_INFO, "QTIMediaPlayer : tryread_AR - handleReadDataFailed");
      break;
  }

  syslog(LOG_INFO, "QTIMediaPlayer : tryread_AR - PushEndOfStream called ");
  m_sourceRetryCount = 0;
  //ToDo delete vector array
  //std::vector<uint8_t>().swap(result);

  auto res2 = player->PushEndOfStream();
  if (!res2) {
    syslog(LOG_INFO, "QTIMediaPlayer : tryread_AR - PushEndOfStream failed ");
  }
  return;
}

void QTIMediaPlayer::tryread_IstreamReader(size_t size_needed, bool repeat) {
  if (Istream_Reader == nullptr) {
    syslog(LOG_INFO, "QTIMediaPlayer ::  tryread_IR handleReadDataFailed reason : IR Is NullPtr ");
    return;
  }

  if (repeat && Istream_Reader->eof()) {
    Istream_Reader->clear();
    Istream_Reader->seekg(0);
  }

  std::vector<uint8_t> result(size_needed);

  syslog(LOG_INFO, "QTIMediaPlayer ::  tryread_IR Reading to local buffer from IStream");
  Istream_Reader->read(reinterpret_cast<std::istream::char_type*>(result.data()), result.size());

  unsigned long size_filled;

  if (Istream_Reader->bad()) {
    size_filled = 0;
    syslog(LOG_INFO, "QTIMediaPlayer :  tryread_IR read failed");
  } else {
    size_filled = Istream_Reader->gcount();
    syslog(LOG_INFO, "QTIMediaPlayer :  tryread_IR read success size_filled=%d", size_filled);
  }

  if (size_filled > 0) {
    if (size_filled < size_needed) {
      result.resize(size_filled);
    }

    syslog(LOG_INFO, "QTIMediaPlayer : tryread_IR  - PushBuffer called ");
    m_sourceRetryCount = 0;
    auto res = player->PushBuffer(result.data(), size_filled);

    if (!res) {
      syslog(LOG_INFO, "QTIMediaPlayer : tryread_IR  - PushBuffer failed");
      return;
    }
  }

  if (Istream_Reader->bad() || (!repeat && Istream_Reader->eof())) {
    syslog(LOG_INFO, "QTIMediaPlayer : tryread_IR  - PushEndOfStream called ");
    m_sourceRetryCount = 0;
    //ToDo delete vector array
    auto res2 = player->PushEndOfStream();
    if (!res2) {
      syslog(LOG_INFO, "QTIMediaPlayer : tryread_IR  - PushEndOfStream fail ");
    }
    return;
  }

  syslog(LOG_INFO, "QTIMediaPlayer : tryread_IR - size_filled<0 so retrying ");
  //ToDo delete vector array
  if (m_sourceRetryCount < sizeof(RETRY_INTERVALS_MILLISECONDS) / sizeof(RETRY_INTERVALS_MILLISECONDS[0])) {
    auto interval = RETRY_INTERVALS_MILLISECONDS[m_sourceRetryCount];
    m_sourceRetryCount++;

    auto len = (sizeof(RETRY_INTERVALS_MILLISECONDS) / sizeof(RETRY_INTERVALS_MILLISECONDS[0]));
    syslog(LOG_INFO, "QTIMediaPlayer : tryread_IR - size_filled<0 :: totalelements=%d and m_sourceRetryCount=%d", len, m_sourceRetryCount);

    std::this_thread::sleep_for(std::chrono::milliseconds(interval));
    syslog(LOG_INFO, "QTIMediaPlayer : tryread_IR- size_filled<0 :: Recursivecall tryread_IR");
    tryread_IstreamReader(size_needed, repeat);
  }
}
void QTIMediaPlayer::handleSetAttachmentReaderSource(
    std::shared_ptr<AttachmentReader> reader,
    std::promise<QTIMediaPlayer::SourceId>* promise,
    const avsCommon::utils::AudioFormat* audioFormat) {
  syslog(LOG_INFO, "QTIMediaPlayer : handleSetARSource");

  tearDownTransientPipelineElements();

  Attachment_Reader = std::move(reader);
  adk::MediaPlayer::MediaInfo info;

  if (audioFormat) {
    syslog(LOG_INFO, "QTIMediaPlayer : handleSetARSource :audioFormat Present - getCapsStringcalled ");
    std::string caps = getCapsString(*audioFormat);
    info = {
        .format = caps};

    if (player) {
      syslog(LOG_INFO, "QTIMediaPlayer : handleSetARSource(audioFormat) :ADK-MP SetSource(info) called ");
      auto setsource_res = player->SetSource(info, [&](size_t size_needed) {
        syslog(LOG_INFO, "QTIMediaPlayer : handleSetARSource(audioFormat) : ADK-MP onNeedDatacb ");
        tryread_AttachementReader(size_needed);
        return; }, [&](uint16_t offset) {
    	  	  	  if (Attachment_Reader) {
    	syslog(LOG_INFO, "QTIMediaPlayer : handleSetARSource(audioFormat is nullptr) : -  ADK-MP onSeekDatacb offset=%d",offset);
    	  	  		Attachment_Reader->seek(offset);
    	  	  	  } else {

    	  	  syslog(LOG_INFO, "QTIMediaPlayer : handleSetARSource(audioFormat) : - ADK-MP onSeekDatacb failed reason nullReader");
    	  	  	  } });

      if (setsource_res) {
        syslog(LOG_INFO, "QTIMediaPlayer :handleSetARSource(audioFormat): SetSource(info) success ");
        m_currentId = ++g_id;
        m_offsetManager.setIsSeekable(true);
        promise->set_value(m_currentId);
      } else {
        syslog(LOG_INFO, "QTIMediaPlayer :handleSetARSource(audioFormat): SetSource(info) Failed ");
        promise->set_value(ERROR_SOURCE_ID);
      }
    } else {
      syslog(LOG_INFO, "QTIMediaPlayer :handleSetARSource(audioFormat): Adk-MediaPlayer is null");
      promise->set_value(ERROR_SOURCE_ID);
    }
  } else {
    if (player) {
      syslog(LOG_INFO, "QTIMediaPlayer : handleSetARSource(audioFormat is nullptr) : - SetSource(no info) called ");

      auto setsource_res = player->SetSource([&](size_t size_needed) {
      syslog(LOG_INFO, "QTIMediaPlayer : handleSetARSource(audioFormat is nullptr) : ADK-MP onNeedDatacb ");
        tryread_AttachementReader(size_needed);
        return; }, [&](uint16_t offset) {
	  syslog(LOG_INFO, "QTIMediaPlayer : handleSetARSource(audioFormat is nullptr) : - ADK-MP onSeekDatacb  offset=%d",offset);
	  	  if (Attachment_Reader) {
	  		Attachment_Reader->seek(offset);
	  	  } else {

	  syslog(LOG_INFO, "QTIMediaPlayer : handleSetARSource(audioFormat is nullptr): - ADK-MP onSeekDatacb failed reason nullReader");
	  	  } });
      if (setsource_res) {
        syslog(LOG_INFO, "QTIMediaPlayer :handleSetARSource(audioFormat is nullptr): SetSource(no info)success ");
        m_currentId = ++g_id;
        m_offsetManager.setIsSeekable(true);

        if (m_urlConverter) {
          if (m_urlConverter->getDesiredStreamingPoint() == std::chrono::milliseconds::zero()) {
            syslog(LOG_INFO, "QTIMediaPlayer : handleSetARSource(audioFormat is nullptr) : getDesiredStreamingPoint is zero");
          } else {
            syslog(LOG_INFO, "QTIMediaPlayer : handleSetARSource(audioFormat is nullptr) : setSeekPoint : ");
            m_offsetManager.setSeekPoint(
                m_urlConverter->getDesiredStreamingPoint() - m_urlConverter->getStartStreamingPoint());

            if (m_offsetManager.isSeekable() && m_offsetManager.isSeekPointSet()) {
              syslog(LOG_INFO, "QTIMediaPlayer : handleSetARSource(audioFormat is nullptr) : ISseekable & seekpointset is true : call seek ");
              if (!seek()) {
                std::string error = "seekFailed";
                syslog(LOG_INFO, "QTIMediaPlayer :handleSetARSource(audioFormat is nullptr)  : seekFailed");
                sendPlaybackError(ErrorType::MEDIA_ERROR_INTERNAL_DEVICE_ERROR, error);
              };
            }
#if 0
                syslog(LOG_INFO, "QTIMediaPlayer : handleSetARSource(not info) - set IsoffsetGreaterThanZero=true");
                IsoffsetGreaterThanZero = true;
                syslog(LOG_INFO, "QTIMediaPlayer : handleSetARSource(not info) - PauseCalled");
                auto res = player->Pause();

                if (res == adk::MediaPlayer::Failure) {
                  syslog(LOG_INFO, "QTIMediaPlayer : handleSetARSource(not info) - PauseFail");
                  IsoffsetGreaterThanZero = false;
                } else {
                	syslog(LOG_INFO, "QTIMediaPlayer : handleSetARSource(not info) - Pause success");
                }
#endif
          }
        }

        promise->set_value(m_currentId);
      } else {
        syslog(LOG_INFO, "QTIMediaPlayer :handleSetARSource: setsource_res Failed ");
        promise->set_value(ERROR_SOURCE_ID);
      }
    } else {
      syslog(LOG_INFO, "QTIMediaPlayer :handleSetARSource: ADK-MP is null");
      promise->set_value(ERROR_SOURCE_ID);
    }
  }
}

void QTIMediaPlayer::handleSetIStreamSource(
    std::shared_ptr<std::istream> stream,
    bool repeat,
    std::promise<QTIMediaPlayer::SourceId>* promise) {
  tearDownTransientPipelineElements();

  syslog(LOG_INFO, "QTIMediaPlayer : handleSetIStreamSource");
  Istream_Reader = std::move(stream);

  syslog(LOG_INFO, "QTIMediaPlayer : SetIStreamSource :audioFormat NotPreset");

  if (player) {
    syslog(LOG_INFO, "QTIMediaPlayer : SetIStreamSource : - SetSource called ");

    auto setsource_res = player->SetSource([&](size_t size_needed) {
      tryread_IstreamReader(size_needed, repeat);
      return; }, [&](uint16_t offset) {
	  syslog(LOG_INFO, "QTIMediaPlayer : SetIStreamSource: - ADK-MP onNeedDatacboffset=%d",offset);
	  Istream_Reader->clear();
	  Istream_Reader->seekg(offset);
	    syslog(LOG_INFO, "QTIMediaPlayer : SetIStreamSource : - ADK-MP onNeedDatacb  done"); });

    if (setsource_res) {
      syslog(LOG_INFO, "QTIMediaPlayer :SetIStreamSource: SetSource success ");
      m_currentId = ++g_id;
      promise->set_value(m_currentId);
    } else {
      syslog(LOG_INFO, "QTIMediaPlayer :SetIStreamSource: SetSource Failed ");
      promise->set_value(ERROR_SOURCE_ID);
    }
  } else {
    syslog(LOG_INFO, "QTIMediaPlayer :SetIStreamSource: ADK-MP is null");
    promise->set_value(ERROR_SOURCE_ID);
  }
}

void QTIMediaPlayer::handleSetUrlSource(
    const std::string& url,
    std::chrono::milliseconds offset,
    std::promise<SourceId>* promise) {
  syslog(LOG_INFO, "QTIMediaPlayer : handleSetUrlSource");

  tearDownTransientPipelineElements();

  m_urlConverter = alexaClientSDK::playlistParser::UrlContentToAttachmentConverter::create(
      m_contentFetcherFactory, url, shared_from_this(), offset);
  if (!m_urlConverter) {
    syslog(LOG_INFO, "QTIMediaPlayer : SetUrlSource : setSourceUrlFailed reason badUrlConverter");
    promise->set_value(ERROR_SOURCE_ID);
    return;
  } else {
    syslog(LOG_INFO, "QTIMediaPlayer : SetUrlSource : UrlContentToAttachmentConverter::create success");
  }

  auto attachment = m_urlConverter->getAttachment();
  if (!attachment) {
    syslog(LOG_INFO, "QTIMediaPlayer : SetUrlSource : setSourceUrlFailed reason badAttachmentReceived");
    promise->set_value(ERROR_SOURCE_ID);
    return;
  } else {
    syslog(LOG_INFO, "QTIMediaPlayer : SetUrlSource : m_urlConverter->getAttachment() success");
  }
  std::shared_ptr<avsCommon::avs::attachment::AttachmentReader> reader =
      attachment->createReader(sds::ReaderPolicy::NONBLOCKING);
  if (!reader) {
    syslog(LOG_INFO, "QTIMediaPlayer : SetUrlSource : setSourceUrlFailed reason failedToCreateAttachmentReader");
    promise->set_value(ERROR_SOURCE_ID);
    return;
  } else {
    syslog(LOG_INFO, "QTIMediaPlayer : SetUrlSource : attachment->createReader success");
  }
  syslog(LOG_INFO, "QTIMediaPlayer : SetUrlSource : calling handleSetAttachmentReaderSource");

  handleSetAttachmentReaderSource(reader, promise);
}

void QTIMediaPlayer::handlePlay(SourceId id, std::promise<bool>* promise) {
  syslog(LOG_INFO, "QTIMediaPlayer : handlePlayCalled  idPassed=%d and currentId=%d", id, m_currentId);
  if (!validateSourceAndId(id)) {
    syslog(LOG_INFO, "QTIMediaPlayer : handlePlay : validateSourceAndId failed ");
    promise->set_value(false);
    return;
  }

  if (player) {
    syslog(LOG_INFO, "QTIMediaPlayer : handlePlay : ADK-MP - GetStateCalled");
    adk::MediaPlayer::State current_state = player->GetState();
    //ToDo need to handle
    // Getting the Getstate failed return value.   (GST_STATE_CHANGE_FAILURE)

    if (current_state == adk::MediaPlayer::State::Playing) {
      syslog(LOG_INFO, "QTIMediaPlayer : handlePlayfailed reason alreadyPlaying");
      promise->set_value(false);
      return;
    }

    if (m_playPending) {
      syslog(LOG_INFO, "QTIMediaPlayer : handlePlayfailed reason playCurrentlyPending");
      promise->set_value(false);
      return;
    }

    m_playbackFinishedSent = false;
    m_playbackStartedSent = false;
    m_playPending = true;
    m_pauseImmediately = false;
    promise->set_value(true);

    syslog(LOG_INFO, "QTIMediaPlayer : handlePlay : ADK-MP - playCalled");
    auto res = player->Play();

    switch (res) {
      case adk::MediaPlayer::Failure: {
        const std::string errorMessage{"reason=gstElementSetStateFailure"};
        syslog(LOG_INFO, "QTIMediaPlayer : handlePlayFailed : reason=gstElementSetStateFailure");
        sendPlaybackError(ErrorType::MEDIA_ERROR_INTERNAL_DEVICE_ERROR, errorMessage);
      }
        return;
      default:
        syslog(LOG_INFO, "QTIMediaPlayer : handlePlay :ADK-MP - playsuccess");
        if (m_urlConverter) {
          if (m_urlConverter->getDesiredStreamingPoint() == std::chrono::milliseconds::zero()) {
            syslog(LOG_INFO, "QTIMediaPlayer : handlePlay :ADK-MP - playsuccess : getDesiredStreamingPoint is zero return");
            return;
          }
          syslog(LOG_INFO, "QTIMediaPlayer : handlePlay :ADK-MP - playsuccess : setSeekPoint ");
          m_offsetManager.setSeekPoint(
              m_urlConverter->getDesiredStreamingPoint() - m_urlConverter->getStartStreamingPoint());
        }
        // Allow sending callbacks to be handled on the bus message
        return;
    }
  } else {
    syslog(LOG_INFO, "QTIMediaPlayer : handlePlay : ADK-MP - error nullptr");
    promise->set_value(false);
    return;
  }
}

void QTIMediaPlayer::handleStop(QTIMediaPlayer::SourceId id, std::promise<bool>* promise) {
  syslog(LOG_INFO, "QTIMediaPlayer : handleStopCalled  idPassed=%d and currentId=%d", id, m_currentId);
  if (!validateSourceAndId(id)) {
    syslog(LOG_INFO, "QTIMediaPlayer : handleStop : validateSourceAndId failed ");
    promise->set_value(false);
    return;
  }

  if (player) {
    syslog(LOG_INFO, "QTIMediaPlayer : handleStop : ADK-MP - GetStateCalled");
    adk::MediaPlayer::State current_state = player->GetState();
    //ToDo need to handle
    // Getting the Getstate failed return value.   (GST_STATE_CHANGE_FAILURE)

    if (current_state == adk::MediaPlayer::State::Stopped) {
      syslog(LOG_INFO, "QTIMediaPlayer : handleStopfailed reason alreadyStopped");
      promise->set_value(false);
      return;
    }

    //ToDo check later
    //if the pending state is STOP, then current STOP action will not be performed.
    // adk medi player will handle this case
#if 0
    if (pending == adk::MediaPlayer::State::Stopped) {
    	        ACSDK_ERROR(LX("handleStopFailed").d("reason", "alreadyStopping"));
    	        promise->set_value(false);
    	        return;
    }
#endif
    syslog(LOG_INFO, "QTIMediaPlayer : handleStop : ADK-MP - stopCalled");
    m_stopcalled = true;
    auto res = player->Stop();

    if (res == adk::MediaPlayer::Failure) {
      syslog(LOG_INFO, "QTIMediaPlayer : handleStop : ADK-MP - stopFail");
      promise->set_value(false);
    } else {
      syslog(LOG_INFO, "QTIMediaPlayer : handleStop :ADK-MP - stopsuccess");
      /*
               * Based on GStreamer docs, a gst_element_set_state call to change the state to GST_STATE_NULL will never
               * return GST_STATE_CHANGE_ASYNC.
               */
      promise->set_value(true);
      if (m_playPending) {
        sendPlaybackStarted();
      } else if (m_resumePending) {
        sendPlaybackResumed();
      }
      sendPlaybackStopped();
    }
  } else {
    syslog(LOG_INFO, "QTIMediaPlayer : handleStop : ADK-MP - error nullptr");
    promise->set_value(false);
  }
}

void QTIMediaPlayer::handlePause(QTIMediaPlayer::SourceId id, std::promise<bool>* promise) {
  syslog(LOG_INFO, "QTIMediaPlayer : handlePauseCalled  idPassed=%d and currentId=%d", id, m_currentId);
  if (!validateSourceAndId(id)) {
    syslog(LOG_INFO, "QTIMediaPlayer : handlePause : validateSourceAndId failed ");
    promise->set_value(false);
    return;
  }
  if (player) {
    syslog(LOG_INFO, "QTIMediaPlayer : handlePause : ADK-MP - GetStateCalled");
    adk::MediaPlayer::State current_state = player->GetState();
    //ToDo need to handle
    // Getting the Getstate failed return value.   (GST_STATE_CHANGE_FAILURE)

    /*
         * If a play() or resume() call is pending, we want to try pausing immediately to avoid blips in audio.
         */
    if (m_playPending || m_resumePending) {
      syslog(LOG_INFO, "QTIMediaPlayer : handlePause : playOrResumePending ");
      if (m_pausePending) {
        syslog(LOG_INFO, "QTIMediaPlayer : handlePauseFailed : reason pauseCurrentlyPending");
        promise->set_value(false);
        return;
      }

      syslog(LOG_INFO, "QTIMediaPlayer : handlePause : ADK-MP - PauseCalled");
      auto res = player->Pause();

      if (res == adk::MediaPlayer::Failure) {
        syslog(LOG_INFO, "QTIMediaPlayer : handlePause : ADK-MP - PauseFail");
        promise->set_value(false);
      } else {
        syslog(LOG_INFO, "QTIMediaPlayer : handlePause :ADK-MP -Pausesuccess ");
        m_pauseImmediately = true;
        promise->set_value(true);
      }
      return;
    }

    if (current_state != adk::MediaPlayer::State::Playing) {
      syslog(LOG_INFO, "QTIMediaPlayer : handlePausefailed reason noAudioPlaying");
      promise->set_value(false);
      return;
    }

    if (m_pausePending) {
      syslog(LOG_INFO, "QTIMediaPlayer : handlePausefailed reason pauseCurrentlyPending");
      promise->set_value(false);
      return;
    }

    syslog(LOG_INFO, "QTIMediaPlayer : handlePause : ADK-MP - PauseCalled");
    auto res = player->Pause();

    if (res == adk::MediaPlayer::Failure) {
      syslog(LOG_INFO, "QTIMediaPlayer : handlePause : ADK-MP - PauseFail");
      promise->set_value(false);

    } else {
      m_pausePending = true;
      promise->set_value(true);
    }
  } else {
    syslog(LOG_INFO, "QTIMediaPlayer : handlePause : ADK-MP - error nullptr");
    promise->set_value(false);
  }
}

void QTIMediaPlayer::handleResume(QTIMediaPlayer::SourceId id, std::promise<bool>* promise) {
  syslog(LOG_INFO, "QTIMediaPlayer : handleResumeCalled  idPassed=%d and currentId=%d", id, m_currentId);
  if (!validateSourceAndId(id)) {
    syslog(LOG_INFO, "QTIMediaPlayer : handleResume : validateSourceAndId failed ");
    promise->set_value(false);
    return;
  }
  if (player) {
    syslog(LOG_INFO, "QTIMediaPlayer : handleResumeCalled : AdkMediaplyer - GetStateCalled");
    adk::MediaPlayer::State current_state = player->GetState();
    //ToDo need to handle
    // Getting the Getstate failed return value.   (GST_STATE_CHANGE_FAILURE)

    if (current_state == adk::MediaPlayer::State::Playing) {
      syslog(LOG_INFO, "QTIMediaPlayer : handleResumeFailed reason alreadyPlaying");
      promise->set_value(false);
      return;
    }

    // Only unpause if currently paused.
    if (current_state != adk::MediaPlayer::State::Paused) {
      syslog(LOG_INFO, "QTIMediaPlayer : handleResumeFailed reason notCurrentlyPaused");
      promise->set_value(false);
      return;
    }

    if (m_resumePending) {
      syslog(LOG_INFO, "QTIMediaPlayer : handleResumeFailed reason resumeCurrentlyPending");
      promise->set_value(false);
      return;
    }

    syslog(LOG_INFO, "QTIMediaPlayer : handleResume :ADK-MP - playCalled(ResumeCalled)");
    auto res = player->Play();

    if (res == adk::MediaPlayer::Failure) {
      syslog(LOG_INFO, "QTIMediaPlayer : handleResume :ADK-MP - playFail(ResumeFail)");
      promise->set_value(false);

    } else {
      syslog(LOG_INFO, "QTIMediaPlayer : handleResume :ADK-MP - playsuccess(Resumesuccess)");
      // if state change from pause to play success(RESUME)
      m_resumePending = true;
      m_pauseImmediately = false;
      promise->set_value(true);
    }
  } else {
    syslog(LOG_INFO, "QTIMediaPlayer : handleResume : ADK-MP - error nullptr");
    promise->set_value(false);
  }
}

void QTIMediaPlayer::handleGetOffset(SourceId id, std::promise<std::chrono::milliseconds>* promise) {
  syslog(LOG_INFO, "QTIMediaPlayer : handleGetOffsetCalled  idPassed=%d and currentId=%d", id, m_currentId);

  if (!validateSourceAndId(id)) {
    syslog(LOG_INFO, "QTIMediaPlayer : handleGetOffset : validateSourceAndId fail ");
    promise->set_value(m_offsetBeforeTeardown);
    return;
  }

  if (player) {
    syslog(LOG_INFO, "QTIMediaPlayer : handleGetOffset : ADK-MP - GetStateCalled");
    adk::MediaPlayer::State current_state = player->GetState();
    //ToDo need to handle
    // Getting the state was not successful (GST_STATE_CHANGE_ASYNC or GST_STATE_CHANGE_NO_PREROLL).
    // Getting the state failed.   (GST_STATE_CHANGE_FAILURE)

    if (current_state != adk::MediaPlayer::State::Playing && current_state != adk::MediaPlayer::State::Paused) {
      syslog(LOG_INFO, "QTIMediaPlayer : handleGetOffsetFailed reason invalidPipelineState");
    } else {
      syslog(LOG_INFO, "QTIMediaPlayer : handleGetOffset : ADK-MP - GetOffsetCalled");
      std::chrono::nanoseconds res = player->GetPosition();

      if (res != std::chrono::nanoseconds(0)) {
        syslog(LOG_INFO, "QTIMediaPlayer : handleGetOffset :ADK-MP - GetPositionsuccess");
        std::chrono::milliseconds startStreamingPoint = std::chrono::milliseconds::zero();
        if (m_urlConverter) {
          startStreamingPoint = m_urlConverter->getStartStreamingPoint();
        }

        promise->set_value(
            startStreamingPoint + std::chrono::duration_cast<std::chrono::milliseconds>(res));
        return;
      } else {
        syslog(LOG_INFO, "QTIMediaPlayer : handleGetOffset : ADK-MP - GetPositionFail(zero)");
        promise->set_value(MEDIA_PLAYER_INVALID_OFFSET);
      }
    }
  } else {
    syslog(LOG_INFO, "QTIMediaPlayer : handleGetOffset : ADK-MP - error nullptr");
    promise->set_value(MEDIA_PLAYER_INVALID_OFFSET);
  }
}

void QTIMediaPlayer::handleSetObserver(
    std::promise<void>* promise,
    std::shared_ptr<avsCommon::utils::mediaPlayer::MediaPlayerObserverInterface> observer) {
  syslog(LOG_INFO, "QTIMediaPlayer::handleSetObserverCalled");
  m_playerObserver = observer;
  promise->set_value();
}

void QTIMediaPlayer::sendPlaybackStarted() {
  if (!m_playbackStartedSent) {
    syslog(LOG_INFO, "QTIMediaPlayer::callingOnPlaybackStarted : currentId=%d", m_currentId);
    m_playbackStartedSent = true;
    m_playPending = false;
    if (m_playerObserver) {
      m_playerObserver->onPlaybackStarted(m_currentId);
    }
  }
}

void QTIMediaPlayer::sendPlaybackFinished() {
  if (m_currentId == ERROR_SOURCE_ID) {
    syslog(LOG_INFO, "QTIMediaPlayer::sendPlaybackFinished : invalidsourceifd");
    return;
  }
  //ToDo should be checked to comment or uncomment
  // cleanUpSource();
  m_isPaused = false;
  m_playbackStartedSent = false;
  if (!m_playbackFinishedSent) {
    m_playbackFinishedSent = true;
    syslog(LOG_INFO, "QTIMediaPlayer::callingOnPlaybackFinished : currentId=%d", m_currentId);
    if (m_playerObserver) {
      syslog(LOG_INFO, "QTIMediaPlayer::callingOnPlaybackFinished m_playerObserver : valid");
      m_playerObserver->onPlaybackFinished(m_currentId);
    }
  }
  m_currentId = ERROR_SOURCE_ID;
  tearDownTransientPipelineElements();
  if (m_urlConverter) {
    m_urlConverter->shutdown();
  }
  m_urlConverter.reset();
}

void QTIMediaPlayer::sendPlaybackPaused() {
  syslog(LOG_INFO, "QTIMediaPlayer::callingOnPlaybackPaused : currentId=%d", m_currentId);
  m_pausePending = false;
  m_isPaused = true;
  if (m_playerObserver) {
    m_playerObserver->onPlaybackPaused(m_currentId);
  }
}

void QTIMediaPlayer::sendPlaybackResumed() {
  syslog(LOG_INFO, "QTIMediaPlayer::callingOnPlaybackResumed : currentId=%d", m_currentId);
  m_resumePending = false;
  m_isPaused = false;
  if (m_playerObserver) {
    m_playerObserver->onPlaybackResumed(m_currentId);
  }
}

void QTIMediaPlayer::sendPlaybackStopped() {
  if (m_currentId == ERROR_SOURCE_ID) {
    return;
  }
  syslog(LOG_INFO, "QTIMediaPlayer::callingOnPlaybackStopped : currentId=%d", m_currentId);
  if (m_playerObserver && ERROR_SOURCE_ID != m_currentId) {
    m_playerObserver->onPlaybackStopped(m_currentId);
  }
  m_currentId = ERROR_SOURCE_ID;
  tearDownTransientPipelineElements();
  if (m_urlConverter) {
    m_urlConverter->shutdown();
  }
  m_urlConverter.reset();
}

void QTIMediaPlayer::sendPlaybackError(const ErrorType& type, const std::string& error) {
  if (m_currentId == ERROR_SOURCE_ID) {
    return;
  }
  syslog(LOG_INFO, "QTIMediaPlayer::callingOnPlaybackError : currentId=%d", m_currentId);
  m_playPending = false;
  m_pausePending = false;
  m_resumePending = false;
  m_pauseImmediately = false;

  m_oldstateisplay = false;
  m_stopcalled = false;
  //IsoffsetGreaterThanZero = false;

  if (m_playerObserver) {
    m_playerObserver->onPlaybackError(m_currentId, type, error);
  }
  m_currentId = ERROR_SOURCE_ID;
  tearDownTransientPipelineElements();
  if (m_urlConverter) {
    m_urlConverter->shutdown();
  }
  m_urlConverter.reset();
}

void QTIMediaPlayer::sendBufferUnderrun() {
  syslog(LOG_INFO, "QTIMediaPlayer::callingsendBufferUnderrun : currentId=%d", m_currentId);
  if (m_playerObserver) {
    m_playerObserver->onBufferUnderrun(m_currentId);
  }
}

void QTIMediaPlayer::sendBufferRefilled() {
  syslog(LOG_INFO, "QTIMediaPlayer::callingsendBufferRefilled : currentId=%d", m_currentId);
  if (m_playerObserver) {
    m_playerObserver->onBufferRefilled(m_currentId);
  }
}

bool QTIMediaPlayer::validateSourceAndId(SourceId id) {
  syslog(LOG_INFO, "QTIMediaPlayer : validateSourceAndId");
  if (id != m_currentId) {
    syslog(LOG_INFO, "QTIMediaPlayer : validateSourceAndIdFailed and reason : sourceIdMismatch");
    return false;
  }
  return true;
}

void QTIMediaPlayer::cleanUpSource() {
  syslog(LOG_INFO, "QTIMediaPlayer : cleanUpSource() ");

  if (player) {
    m_stopcalled = true;
    auto res = player->Stop();
    if (res == adk::MediaPlayer::Failure) {
      syslog(LOG_INFO, "QTIMediaPlayer : cleanUpSource() : ADK-MP - stopFail");
    }
  } else {
    syslog(LOG_INFO, "QTIMediaPlayer : cleanUpSource() :- ADK-MP player is nullptr");
  }
}

//Extra adk-mediaplayer functions

std::string QTIMediaPlayer::getCapsString(const avsCommon::utils::AudioFormat& audioFormat) {
  syslog(LOG_INFO, "QTIMediaPlayer : getCapsString");

  std::stringstream caps;
  switch (audioFormat.encoding) {
    case AudioFormat::Encoding::LPCM:
      caps << "audio/x-raw";
      break;
    case AudioFormat::Encoding::OPUS:
      syslog(LOG_INFO, "QTIMediaPlayer does not handle OPUS data");
      caps << " ";
      break;
  }

  switch (audioFormat.endianness) {
    case AudioFormat::Endianness::LITTLE:
      audioFormat.dataSigned ? caps << ",format=S" << audioFormat.sampleSizeInBits << "LE"
                             : caps << ",format=U" << audioFormat.sampleSizeInBits << "LE";
      break;
    case AudioFormat::Endianness::BIG:
      audioFormat.dataSigned ? caps << ",format=S" << audioFormat.sampleSizeInBits << "BE"
                             : caps << ",format=U" << audioFormat.sampleSizeInBits << "BE";
      break;
  }

  switch (audioFormat.layout) {
    case AudioFormat::Layout::INTERLEAVED:
      caps << ",layout=interleaved";
      break;
    case AudioFormat::Layout::NON_INTERLEAVED:
      caps << ",layout=non-interleaved";
      break;
  }

  caps << ",channels=" << audioFormat.numChannels;
  caps << ",rate=" << audioFormat.sampleRateHz;

  return caps.str();
}

void QTIMediaPlayer::OnEndOfStream(void) {
  syslog(LOG_INFO, "QTIMediaPlayer : ADK-MP::OnEndOfStream");

  //ToDo handle later
#if 0
  if (!m_source->handleEndOfStream()) {
      const std::string errorMessage{"reason=sourceHandleEndOfStreamFailed"};
      ACSDK_ERROR(LX("handleBusMessageFailed").m(errorMessage));
      sendPlaybackError(ErrorType::MEDIA_ERROR_INTERNAL_DEVICE_ERROR, errorMessage);
      break;
  }

  // Continue playback if there is additional data.
  if (m_source->hasAdditionalData()) {
      if (GST_STATE_CHANGE_FAILURE == gst_element_set_state(m_pipeline.pipeline, GST_STATE_NULL)) {
          const std::string errorMessage{"reason=setPipelineToNullFailed"};
          ACSDK_ERROR(LX("continuingPlaybackFailed").m(errorMessage));
          sendPlaybackError(ErrorType::MEDIA_ERROR_INTERNAL_DEVICE_ERROR, errorMessage);
          break;
      }

      if (GST_STATE_CHANGE_FAILURE == gst_element_set_state(m_pipeline.pipeline, GST_STATE_PLAYING)) {
          const std::string errorMessage{"reason=setPipelineToPlayingFailed"};
          ACSDK_ERROR(LX("continuingPlaybackFailed").m(errorMessage));
          sendPlaybackError(ErrorType::MEDIA_ERROR_INTERNAL_DEVICE_ERROR, errorMessage);
          break;
      }
  }
#endif
  sendPlaybackFinished();
}

void QTIMediaPlayer::OnError_Adk(adk::MediaPlayer::ErrorType error_type,
    std::string error_msg, std::string debug_msg) {
  syslog(LOG_INFO, "QTIMediaPlayer :ADK-MP::OnError_Adk");
  syslog(LOG_INFO, "QTIMediaPlayer :ADK-MP::OnError_Adk error_msg=%s", error_msg.c_str());
  syslog(LOG_INFO, "QTIMediaPlayer :ADK-MPr::OnError_Adk debug_msg=%s", debug_msg.c_str());

#if 0
  bool isPlaybackRemote = m_source ? m_source->isPlaybackRemote() : false;
  sendPlaybackError(gerrorToErrorType(error, isPlaybackRemote), error->message);
#endif

  sendPlaybackError(ErrorType::MEDIA_ERROR_INTERNAL_DEVICE_ERROR, error_msg);
}

// original
void QTIMediaPlayer::OnStateChanged(adk::MediaPlayer::State new_state) {
  adk::MediaPlayer::State current_state = new_state;

  syslog(LOG_INFO, "QTIMediaPlayer :ADK-MP::OnStateChanged");

  if (current_state == adk::MediaPlayer::State::Playing) {
    m_oldstateisplay = true;
    syslog(LOG_INFO, "QTIMediaPlayer :ADK-MP::OnStateChanged : State::Playing");

    if (!m_playbackStartedSent) {
      sendPlaybackStarted();
    } else {
      if (m_isBufferUnderrun) {
        sendBufferRefilled();
        m_isBufferUnderrun = false;
      } else if (m_isPaused) {
        sendPlaybackResumed();
      }
    }

  } else if (current_state == adk::MediaPlayer::State::Paused) {
    syslog(LOG_INFO, "QTIMediaPlayer :ADK-MP::OnStateChanged : State::Paused");
    /*
         * Pause occurred immediately after a play/resume, so it's possible that the play/resume
         * was never enacted by MediaPlayer. If there are pending play/resume at the time of the pause,
         * notify the observers that the calls were still received.
         */
    if (m_pauseImmediately) {
      if (m_playPending) {
        sendPlaybackStarted();
      } else if (m_resumePending) {
        sendPlaybackResumed();
      }
      sendPlaybackPaused();
    }
    //Handled in ADK-MP
#if 0
     else if (IsoffsetGreaterThanZero) {
    	  syslog(LOG_INFO, "QTIMediaPlayer :Adk-MediaPlayer::OnStateChanged : State::Paused IsoffsetGreaterThanZero is true");
    	  IsoffsetGreaterThanZero = false;
            // GStreamer seeks should be performed when the pipeline is in the PAUSED or PLAYING state only,
            // so just before we make our first upwards state change from PAUSED to PLAYING, we perform the
            // seek.
            if (m_offsetManager.isSeekable() && m_offsetManager.isSeekPointSet()) {
                if (!seek()) {
                    std::string error = "seekFailed";
                    syslog(LOG_INFO, "QTIMediaPlayer :Adk-MediaPlayer::OnStateChanged : State::Paused : seekFailed");
                    sendPlaybackError(ErrorType::MEDIA_ERROR_INTERNAL_DEVICE_ERROR, error);
                };
            }
        }
#endif
    else if (m_oldstateisplay) {
      // State change from PLAYING -> PAUSED.
      if (m_isBufferUnderrun) {
        sendBufferUnderrun();
      } else if (!m_isPaused) {
        sendPlaybackPaused();
      }
    }
    m_oldstateisplay = false;

  } else if (current_state == adk::MediaPlayer::State::Stopped) {
    syslog(LOG_INFO, "QTIMediaPlayer :ADK-MP::OnStateChanged : State::Stopped");
    if (m_stopcalled) {
      syslog(LOG_INFO, "QTIMediaPlayer :ADK-MP::OnStateChanged : State::Stopped stop operation is called");
      m_oldstateisplay = false;
      sendPlaybackStopped();
      m_stopcalled = false;
    } else {
      syslog(LOG_INFO, "QTIMediaPlayer :ADK-MP::OnStateChanged : State::Stopped stopcallback is from pushEOS - so do nothing");
    }
  }
}

void QTIMediaPlayer::OnBuffering(unsigned int buffering_percent) {
  syslog(LOG_INFO, "QTIMediaPlayer :ADK-MP::OnBuffering");
  if (buffering_percent < 100) {
    if (player) {
      syslog(LOG_INFO, "QTIMediaPlayer : OnBufferunderrun : ADK-MP - PauseCalled");
      auto res = player->Pause();

      if (res == adk::MediaPlayer::Failure) {
        syslog(LOG_INFO, "QTIMediaPlayer : OnBufferunderrun : ADK-MP - pausingOnBufferUnderrunFailed");
        std::string error = "pausingOnBufferUnderrunFailed";
        sendPlaybackError(ErrorType::MEDIA_ERROR_INTERNAL_DEVICE_ERROR, error);
        return;
      }
    } else {
      syslog(LOG_INFO, "QTIMediaPlayer : OnBufferunderrun : ADK-MP - error nullptr");
      return;
    }

    // Only enter bufferUnderrun after playback has started.
    if (m_playbackStartedSent) {
      m_isBufferUnderrun = true;
    }
  } else {
    syslog(LOG_INFO, "QTIMediaPlayer :ADK-MP::OnBufferRefilled");
    if (m_pauseImmediately) {
      // To avoid starting to play if a pause() was called immediately after calling a play()
      return;
    }

    bool isSeekable = false;
    syslog(LOG_INFO, "QTIMediaPlayer :ADK-MP::OnBufferRefilled : queryIsSeekablecalled");

    if (queryIsSeekable(&isSeekable)) {
      m_offsetManager.setIsSeekable(isSeekable);
      syslog(LOG_INFO, "QTIMediaPlayer :ADK-MP::OnBufferRefilled : queryIsSeekable success,m_offsetManager setseekable ");
    }

    if (m_offsetManager.isSeekable() && m_offsetManager.isSeekPointSet()) {
      syslog(LOG_INFO, "QTIMediaPlayer :ADK-MP::OnBufferRefilled : seek called");
      seek();
    } else {
      if (player) {
        syslog(LOG_INFO, "QTIMediaPlayer : OnBufferRefilled : ADK-MP - PlayCalled");
        auto res = player->Play();

        if (res == adk::MediaPlayer::Failure) {
          syslog(LOG_INFO, "QTIMediaPlayer : OnBufferRefilled : ADK-MP - resumingOnBufferRefilledFailed");
          std::string error = "resumingOnBufferRefilledFailed";
          sendPlaybackError(ErrorType::MEDIA_ERROR_INTERNAL_DEVICE_ERROR, error);
        }
      } else {
        syslog(LOG_INFO, "QTIMediaPlayer : OnBufferRefilled : ADK-MP - error nullptr");
      }
    }
  }
}

void QTIMediaPlayer::OnMetadataChanged(void) {
  if (player) {
    std::map<adk::MediaPlayer::Tag, std::string> metadata = player->GetMetadata();

    auto vectorOfTags = collectTags(metadata);

    sendStreamTagsToObserver(std::move(vectorOfTags));

  } else {
    syslog(LOG_INFO, "QTIMediaPlayer : OnMetadataChanged : ADK-MP - error nullptr");
  }
}

void QTIMediaPlayer::SetNextCb(std::function<void(void)> onNextCb) {
    if(player) {
        player->SetNextCb(onNextCb);
    }
}


void QTIMediaPlayer::SetPreviousCb(std::function<void(void)> onPreviousCb) {
    if(player) {
        player->SetPreviousCb(onPreviousCb);
    }
}

void QTIMediaPlayer::sendStreamTagsToObserver(std::unique_ptr<const VectorOfTags> vectorOfTags) {
  syslog(LOG_INFO, "QTIMediaPlayer :ADK-MP::sendStreamTagsToObserver : callingontags");
  if (m_playerObserver) {
    m_playerObserver->onTags(m_currentId, std::move(vectorOfTags));
  }
}

std::unique_ptr<const VectorOfTags> QTIMediaPlayer::collectTags(std::map<adk::MediaPlayer::Tag, std::string>& metadata) {
  VectorOfTags vectorOfTags;

  for (auto it : metadata) {
    MediaPlayerObserverInterface::TagKeyValueType tagKeyValueType;

    if (it.first == adk::MediaPlayer::Tag::Album) {
      tagKeyValueType.key = "album";
      tagKeyValueType.value = it.second;
      tagKeyValueType.type = MediaPlayerObserverInterface::TagType::STRING;
    } else if (it.first == adk::MediaPlayer::Tag::Artist) {
      tagKeyValueType.key = "artist";
      tagKeyValueType.value = it.second;
      tagKeyValueType.type = MediaPlayerObserverInterface::TagType::STRING;
    } else if (it.first == adk::MediaPlayer::Tag::AudioBitrate) {
      tagKeyValueType.key = "bitrate";
      tagKeyValueType.value = it.second;
      tagKeyValueType.type = MediaPlayerObserverInterface::TagType::UINT;
    } else if (it.first == adk::MediaPlayer::Tag::Genre) {
      tagKeyValueType.key = "genre";
      tagKeyValueType.value = it.second;
      tagKeyValueType.type = MediaPlayerObserverInterface::TagType::STRING;
    } else if (it.first == adk::MediaPlayer::Tag::Title) {
      tagKeyValueType.key = "title";
      tagKeyValueType.value = it.second;
      tagKeyValueType.type = MediaPlayerObserverInterface::TagType::STRING;
    } else if (it.first == adk::MediaPlayer::Tag::Url) {
      tagKeyValueType.key = "location";
      tagKeyValueType.value = it.second;
      tagKeyValueType.type = MediaPlayerObserverInterface::TagType::STRING;
    } else {
      /* Ignore Unknown tag, Ignore GST_VALUE_HOLDS_BUFFER and other types*/
      continue;
    }

    vectorOfTags.push_back(tagKeyValueType);
  }
  return make_unique<const VectorOfTags>(vectorOfTags);
}

}  // namespace mediaPlayer
}  // namespace alexaClientSDK
