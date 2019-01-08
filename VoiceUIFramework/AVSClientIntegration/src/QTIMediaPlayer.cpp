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
#include <Wakeword/WakeWordUtils.h>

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

/// Mimimum level for equalizer bands
static const int MIN_EQUALIZER_LEVEL = -24;

/// Maximum level for equalizer bands
static const int MAX_EQUALIZER_LEVEL = 12;

/// Represents the zero volume to avoid the actual 0.0 value. Used as a fix for GStreamer crashing on 0 volume for PCM.
//static const gdouble VOLUME_ZERO = 0.0000001;
static const double VOLUME_ZERO = 0.0;

std::shared_ptr<QTIMediaPlayer> QTIMediaPlayer::create(
    std::shared_ptr<avsCommon::sdkInterfaces::HTTPContentFetcherInterfaceFactoryInterface> contentFetcherFactory,
    bool enableEqualizer,
    SpeakerInterface::Type type,
    std::string name) {
  syslog(LOG_DEBUG, "QTIMediaPlayer: createCalled ");

  std::shared_ptr<QTIMediaPlayer> mediaPlayer(new QTIMediaPlayer(contentFetcherFactory, enableEqualizer, type, name));
  if (mediaPlayer->init(name)) {
    return mediaPlayer;
  } else {
    return nullptr;
  }
};

QTIMediaPlayer::~QTIMediaPlayer() {
  syslog(LOG_DEBUG, "~QTIMediaPlayerCalled");
  cleanUpSource();
}

//ToDo need to remove promise and future if there is no blocking call (big change)

QTIMediaPlayer::SourceId QTIMediaPlayer::setSource(
    std::shared_ptr<avsCommon::avs::attachment::AttachmentReader> reader,
    const avsCommon::utils::AudioFormat* audioFormat) {
  syslog(LOG_DEBUG, "QTIMediaPlayer : setSourceCalled and sourceType = AttachmentReader");
  std::promise<QTIMediaPlayer::SourceId> promise;
  auto future = promise.get_future();

  handleSetAttachmentReaderSource(std::move(reader), &promise, audioFormat);

  return future.get();
}

QTIMediaPlayer::SourceId QTIMediaPlayer::setSource(std::shared_ptr<std::istream> stream, bool repeat) {
  syslog(LOG_DEBUG, "QTIMediaPlayer : setSourceCalled and sourceType = istream");
  std::promise<QTIMediaPlayer::SourceId> promise;
  auto future = promise.get_future();

  handleSetIStreamSource(stream, repeat, &promise);

  return future.get();
}

QTIMediaPlayer::SourceId QTIMediaPlayer::setSource(const std::string& url, std::chrono::milliseconds offset) {
  syslog(LOG_DEBUG, "QTIMediaPlayer : setSourceForUrlCalled and url = %s ", url.c_str());
  std::promise<QTIMediaPlayer::SourceId> promise;
  auto future = promise.get_future();

  handleSetUrlSource(url, offset, &promise);

  return future.get();
}

uint64_t QTIMediaPlayer::getNumBytesBuffered() {
  syslog(LOG_DEBUG, "QTIMediaPlayer : getNumBytesBuffered ");
  if (player) {
    return player->GetBufferLevel();
  } else {
    syslog(LOG_ERR, "QTIMediaPlayer : getNumBytesBuffered : ADK-MP error nullptr");
  }
  return 0;
}

bool QTIMediaPlayer::play(QTIMediaPlayer::SourceId id) {
  syslog(LOG_DEBUG, "QTIMediaPlayer : playCalled");
  std::promise<bool> promise;
  auto future = promise.get_future();

  handlePlay(id, &promise);

  return future.get();
}

bool QTIMediaPlayer::stop(QTIMediaPlayer::SourceId id) {
  syslog(LOG_DEBUG, "QTIMediaPlayer : stopCalled");
  std::promise<bool> promise;
  auto future = promise.get_future();

  handleStop(id, &promise);

  return future.get();
}

bool QTIMediaPlayer::pause(QTIMediaPlayer::SourceId id) {
  syslog(LOG_DEBUG, "QTIMediaPlayer : pausedCalled");
  std::promise<bool> promise;
  auto future = promise.get_future();

  handlePause(id, &promise);

  return future.get();
}

bool QTIMediaPlayer::resume(QTIMediaPlayer::SourceId id) {
  syslog(LOG_DEBUG, "QTIMediaPlayer : resumeCalled");

  std::promise<bool> promise;
  auto future = promise.get_future();

  handleResume(id, &promise);

  return future.get();
}

std::chrono::milliseconds QTIMediaPlayer::getOffset(QTIMediaPlayer::SourceId id) {
  syslog(LOG_DEBUG, "QTIMediaPlayer : getOffsetCalled");

  std::promise<std::chrono::milliseconds> promise;
  auto future = promise.get_future();

  handleGetOffset(id, &promise);

  return future.get();
}

void QTIMediaPlayer::setObserver(std::shared_ptr<MediaPlayerObserverInterface> observer) {
  syslog(LOG_DEBUG, "QTIMediaPlayer : setObserverCalled");
  std::promise<void> promise;
  auto future = promise.get_future();

  handleSetObserver(&promise, observer);

  future.wait();
}

bool QTIMediaPlayer::setVolume(int8_t volume) {
  syslog(LOG_DEBUG, "QTIMediaPlayer : setVolumeCalled=%d", volume);

  std::promise<bool> promise;
  auto future = promise.get_future();

  handleSetVolume(&promise, volume);

  return future.get();
}

void QTIMediaPlayer::handleSetVolumeInternal(double gstVolume) {
  syslog(LOG_DEBUG, "QTIMediaPlayer : handleSetVolumeInternal: and gstVolume=%f", gstVolume);
  if (gstVolume == 0) {
    //g_object_set(m_pipeline.volume, "volume", VOLUME_ZERO, NULL);

    auto res = player->SetVolume(VOLUME_ZERO);
    if (!res) {
      syslog(LOG_ERR, "QTIMediaPlayer : handleSetVolumeInternal SetVolume(VOLUME_ZERO) Fail");
    }
  } else {
    // g_object_set(m_pipeline.volume, "volume", gstVolume, NULL);
    auto res = player->SetVolume(gstVolume);
    if (!res) {
      syslog(LOG_ERR, "QTIMediaPlayer : handleSetVolumeInternal SetVolume(gstVolume) Fail");
    }
  }
}

void QTIMediaPlayer::handleSetVolume(std::promise<bool>* promise, int8_t volume) {
  syslog(LOG_INFO, "QTIMediaPlayer : handleSetVolumeCalled new_volume=%d", volume);

  //*************** do not call setvolume if current volume is same as new volume************************
  auto toAVSVolume =
      Normalizer::create(GST_SET_VOLUME_MIN, GST_SET_VOLUME_MAX, AVS_SET_VOLUME_MIN, AVS_SET_VOLUME_MAX);
  if (!toAVSVolume) {
    syslog(LOG_ERR, "QTIMediaPlayer :handleSetVolumeCalledFailed reason : createNormalizerFailed");
    promise->set_value(false);
    return;
  }

  double avsVolume;
  double gstVolume1;

  gstVolume1 = player->GetVolume();

  if (!toAVSVolume->normalize(gstVolume1, &avsVolume)) {
    syslog(LOG_ERR, "QTIMediaPlayer : handleSetVolumeCalledFailed reason : normalizeVolumeFailed");
    promise->set_value(false);
    return;
  }

  // AVS Volume will be between 0 and 100.
  int8_t cur_volume = static_cast<int8_t>(std::round(avsVolume));
  syslog(LOG_DEBUG, "QTIMediaPlayer : handleSetVolumeCalled cur_volume=%d", cur_volume);

  if (volume == cur_volume) {
    syslog(LOG_INFO, "QTIMediaPlayer : handleSetVolumeCalled: new_volume is same as cur_volume so return");
    promise->set_value(true);
    return;
  }
  //*************** do not call setvolume if current volume is same as new volume************************

  syslog(LOG_INFO, "QTIMediaPlayer : handleSetVolumeCalled: new_volume!= cur_volume ");

  auto toGstVolume =
      Normalizer::create(AVS_SET_VOLUME_MIN, AVS_SET_VOLUME_MAX, GST_SET_VOLUME_MIN, GST_SET_VOLUME_MAX);
  if (!toGstVolume) {
    syslog(LOG_ERR, "QTIMediaPlayer : handleSetVolumeFailed  reason: createNormalizerFailed");
    promise->set_value(false);
    return;
  }
  double gstVolume;

  if (!toGstVolume->normalize(volume, &gstVolume)) {
    syslog(LOG_ERR, "QTIMediaPlayer : handleSetVolumeFailed  reason: normalizeVolumeFailed");
    promise->set_value(false);
    return;
  }
  handleSetVolumeInternal(gstVolume);
  promise->set_value(true);
}

bool QTIMediaPlayer::adjustVolume(int8_t delta) {
  syslog(LOG_DEBUG, "QTIMediaPlayer : adjustVolumeCalled=%d", delta);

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
    syslog(LOG_ERR, "QTIMediaPlayer : handleAdjustVolumeFailed  reason: createNormalizerFailed");
    promise->set_value(false);
    return;
  }

  double gstVolume;
  //g_object_get(m_pipeline.volume, "volume", &gstVolume, NULL);
  gstVolume = player->GetVolume();

  double gstDelta;
  if (!toGstDeltaVolume->normalize(delta, &gstDelta)) {
    syslog(LOG_ERR, "QTIMediaPlayer : adjustVolumeFailed  reason: normalizeVolumeFailed");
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
  syslog(LOG_DEBUG, "QTIMediaPlayer : setMuteCalled=%d", mute);

  std::promise<bool> promise;
  auto future = promise.get_future();

  handleSetMute(&promise, mute);

  return future.get();
}

void QTIMediaPlayer::handleSetMute(std::promise<bool>* promise, bool mute) {
  syslog(LOG_INFO, "QTIMediaPlayer : handleSetMuteCalled new_mute=%d", mute);

  //*************** do not call setmute if current_mute value is same as new_mute value***********************
  bool cur_mute = player->GetMute();

  syslog(LOG_DEBUG, "QTIMediaPlayer : handleSetMuteCalled cur_mute=%d", cur_mute);

  if (mute == cur_mute) {
    syslog(LOG_INFO, "QTIMediaPlayer : handleSetMuteCalled: new_mute is same as cur_mute so return");
    promise->set_value(true);
    return;
  }
  //*************** do not call setmute if current_mute value is same as new_mute value***********************
  syslog(LOG_INFO, "QTIMediaPlayer : handleSetMuteCalled: new_mute!= cur_mute ");

  player->SetMute(mute);

  promise->set_value(true);
}

bool QTIMediaPlayer::getSpeakerSettings(SpeakerInterface::SpeakerSettings* settings) {
  syslog(LOG_DEBUG, "QTIMediaPlayer : getSpeakerSettingsCalled");

  std::promise<bool> promise;
  auto future = promise.get_future();

  handleGetSpeakerSettings(&promise, settings);

  return future.get();
}
void QTIMediaPlayer::handleGetSpeakerSettings(
    std::promise<bool>* promise,
    avsCommon::sdkInterfaces::SpeakerInterface::SpeakerSettings* settings) {
  syslog(LOG_DEBUG, "QTIMediaPlayer : handleGetSpeakerSettingsCalled");
  if (!settings) {
    syslog(LOG_ERR, "QTIMediaPlayer : getSpeakerSettingsFailed reason : nullSettings");
    promise->set_value(false);
    return;
  }

  auto toAVSVolume =
      Normalizer::create(GST_SET_VOLUME_MIN, GST_SET_VOLUME_MAX, AVS_SET_VOLUME_MIN, AVS_SET_VOLUME_MAX);
  if (!toAVSVolume) {
    syslog(LOG_ERR, "QTIMediaPlayer : handleGetSpeakerSettingsFailed reason : createNormalizerFailed");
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
    syslog(LOG_ERR, "QTIMediaPlayer : handleGetSpeakerSettingsFailed reason : normalizeVolumeFailed");
    promise->set_value(false);
    return;
  }

  // AVS Volume will be between 0 and 100.
  settings->volume = static_cast<int8_t>(std::round(avsVolume));
  settings->mute = mute;

  syslog(LOG_DEBUG, "QTIMediaPlayer : handleGetSpeakerSettings: volume=%d and mute=%d", settings->volume, settings->mute);
  promise->set_value(true);
}

SpeakerInterface::Type QTIMediaPlayer::getSpeakerType() {
  syslog(LOG_DEBUG, "QTIMediaPlayer : getSpeakerTypeCalled");
  return m_speakerType;
}

QTIMediaPlayer::QTIMediaPlayer(
    std::shared_ptr<avsCommon::sdkInterfaces::HTTPContentFetcherInterfaceFactoryInterface> contentFetcherFactory,
    bool enableEqualizer,
    SpeakerInterface::Type type,
    std::string name)
    : RequiresShutdown{name}, m_contentFetcherFactory{contentFetcherFactory}, m_equalizerEnabled{enableEqualizer}, m_speakerType{type}, m_playbackStartedSent{false}, m_playbackFinishedSent{false}, m_isPaused{false}, m_isBufferUnderrun{false}, m_playerObserver{nullptr}, m_currentId{ERROR}, m_playPending{false}, m_pausePending{false}, m_resumePending{false}, m_pauseImmediately{false}, player{nullptr}, m_oldstateisplay{false}, m_stop_to_stop{false}, m_sourceRetryCount{0}, Istream_repeat{false}, player_name{name} {
}

void QTIMediaPlayer::tearDownTransientPipelineElements(bool notifyStop) {
  syslog(LOG_DEBUG, "QTIMediaPlayer : tearDownTransientPipelineElements ");
  saveOffsetBeforeTeardown();
  if (notifyStop) {
    sendPlaybackStopped();
  }
  // HACK! Need to revisit this
  //system_wake_lock_toggle(notifyStop,(char*)player_name.c_str());
  
  m_currentId = ERROR_SOURCE_ID;
  //ToDo need to check how to call stop()
  cleanUpSource();
  m_offsetManager.clear();
  m_playPending = false;
  m_pausePending = false;
  m_resumePending = false;
  m_pauseImmediately = false;
  m_playbackStartedSent = false;
  //m_playbackFinishedSent = false;
  m_isPaused = false;
  m_isBufferUnderrun = false;
  m_oldstateisplay = false;
  Istream_repeat = false;
  //IsoffsetGreaterThanZero = false;

  if (Attachment_Reader != nullptr) {
    Attachment_Reader = nullptr;
  }
  if (Istream_Reader != nullptr) {
    Istream_Reader = nullptr;
  }
}

void QTIMediaPlayer::saveOffsetBeforeTeardown() {
  syslog(LOG_DEBUG, "QTIMediaPlayer : saveOffsetBeforeTeardown ");
  if (player) {
    syslog(LOG_DEBUG, "QTIMediaPlayer : saveOffsetBeforeTeardown : ADK-MP - GetPositionCalled");
    std::chrono::nanoseconds res = player->GetPosition();

    if (res != std::chrono::nanoseconds(0)) {
      std::chrono::milliseconds startStreamingPoint = std::chrono::milliseconds::zero();

      if (m_urlConverter) {
        startStreamingPoint = m_urlConverter->getStartStreamingPoint();
      }
      m_offsetBeforeTeardown =
          (startStreamingPoint + std::chrono::duration_cast<std::chrono::milliseconds>(res));
      syslog(LOG_INFO, "QTIMediaPlayer : saveOffsetBeforeTeardown : success");
      std::cout << "m_offsetBeforeTeardown = " << m_offsetBeforeTeardown.count() << std::endl;
      return;
    } else {
      syslog(LOG_ERR, "QTIMediaPlayer : saveOffsetBeforeTeardown : ADK-MP - GetPosition failed");
      m_offsetBeforeTeardown = MEDIA_PLAYER_INVALID_OFFSET;
      return;
    }
  } else {
    syslog(LOG_ERR, "QTIMediaPlayer : saveOffsetBeforeTeardown : ADK-MP - error nullptr");
    m_offsetBeforeTeardown = MEDIA_PLAYER_INVALID_OFFSET;
  }
}

bool QTIMediaPlayer::init(std::string type) {
  syslog(LOG_DEBUG, "QTIMediaPlayer : init ");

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
  } else if (type == "") {
    temp_player = adk::MediaPlayer::Create("VoiceUI-QTI-UnitTestMediaPlayer", adk::MediaPlayer::StreamType::Cue);
  } else {
    syslog(LOG_DEBUG, "QTIMediaPlayer : init : ADK-MP no match found to create");
  }

  if (temp_player != nullptr) {
    player = std::move(temp_player);
    syslog(LOG_INFO, "QTIMediaPlayer : init :  ADK-MP =%s - created successfully", type.c_str());
  } else {
    syslog(LOG_ERR, "QTIMediaPlayer : init:  ADK-MP=%s - error to create", type.c_str());
    return false;
  }

  //register callbacks for Adk-Mediaplayer
  syslog(LOG_DEBUG, "QTIMediaPlayer : init: register callbacks for ADK-MP=%s", type.c_str());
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
  syslog(LOG_DEBUG, "QTIMediaPlayer : queryIsSeekable ");
  if (player) {
    bool res = player->IsSeekable();
    if (res) {
      *isSeekable = true;
      syslog(LOG_INFO, "QTIMediaPlayer : queryIsSeekable : ADK-MP - isseekable(): it is seekable()");
      return true;
    } else {
      syslog(LOG_ERR, "QTIMediaPlayer : queryIsSeekable : ADK-MP - isseekableFail res: it is not seekable()");
      return false;
    }
  } else {
    syslog(LOG_ERR, "QTIMediaPlayer : queryIsSeekable : ADK-MP - error nullptr");
    return false;
  }
  //ToDo check if it can be removed
  return true;
}

bool QTIMediaPlayer::seek() {
  bool seekSuccessful = true;
  syslog(LOG_INFO, "QTIMediaPlayer : seek ");
  if (!m_offsetManager.isSeekable() || !m_offsetManager.isSeekPointSet()) {
    syslog(LOG_DEBUG, "QTIMediaPlayer : seekFailed reason isSeekable and seekPointSet is not set ");
    seekSuccessful = false;
  } else {
    if (player) {
      syslog(LOG_INFO, "QTIMediaPlayer : seek : ADK-MP - seek Called");
      auto res = player->Seek(std::chrono::milliseconds(m_offsetManager.getSeekPoint()));
      if (res == adk::MediaPlayer::Failure) {
        syslog(LOG_INFO, "QTIMediaPlayer : seek : ADK-MP - seek failed");
        seekSuccessful = false;
      } else {
        syslog(LOG_INFO, "QTIMediaPlayer : seek : ADK-MP - seek successful");
        std::cout << "Seek point = "
                  << std::chrono::duration_cast<std::chrono::nanoseconds>(m_offsetManager.getSeekPoint()).count()
                  << std::endl;
      }
    } else {
      syslog(LOG_ERR, "QTIMediaPlayer : seek : ADK-MP - error nullptr");
      seekSuccessful = false;
    }
  }
  m_offsetManager.clear();
  return seekSuccessful;
}

void QTIMediaPlayer::onError() {
  syslog(LOG_INFO, "QTIMediaPlayer : onError");
  std::cout << "onError() : streamingError " << std::endl;

  std::thread t([&] {
    std::cout << "QTIMediaPlayer : onError :: thread called with detach" << std::endl;
    sendPlaybackError(ErrorType::MEDIA_ERROR_INTERNAL_DEVICE_ERROR, "streamingError");
  });
  t.detach();
}

void QTIMediaPlayer::doShutdown() {
  syslog(LOG_DEBUG, "QTIMediaPlayer : doShutdown");

  if (m_urlConverter) {
    m_urlConverter->shutdown();
  }
  m_urlConverter.reset();
  m_playerObserver.reset();
}

void QTIMediaPlayer::tryread_AttachementReader(size_t size_needed) {
  syslog(LOG_DEBUG, "QTIMediaPlayer : tryread_AR size_needed=%lu", size_needed);

  if (Attachment_Reader == nullptr) {
    syslog(LOG_ERR, "QTIMediaPlayer : tryread_AR failed reason AR Is NullPtr : call PushEndOfStream");
    auto res2 = player->PushEndOfStream();
    if (!res2) {
      syslog(LOG_INFO, "QTIMediaPlayer : tryread_AR AR Is NullPt - PushEndOfStream failed ");
    }
    return;
  }
  std::vector<uint8_t> bufferAttachementReader(size_needed);

  auto status = AttachmentReader::ReadStatus::OK;
  auto size_filled = Attachment_Reader->read(bufferAttachementReader.data(), bufferAttachementReader.size(), &status, std::chrono::milliseconds(1));
  syslog(LOG_DEBUG, "QTIMediaPlayer :: tryread_AR Reading DONE size_filled=%lu", size_filled);

  if (size_filled > 0 && size_filled < size_needed) {
    bufferAttachementReader.resize(size_filled);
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
        auto res = player->PushBuffer(bufferAttachementReader.data(), size_filled);

        if (!res) {
          syslog(LOG_INFO, "QTIMediaPlayer : tryread_AR - PushBuffer failed");
          break;
        }
      } else {
        //free vector memory
        bufferAttachementReader.clear();
        bufferAttachementReader.shrink_to_fit();

        if (m_sourceRetryCount < (sizeof(RETRY_INTERVALS_MILLISECONDS) / sizeof(RETRY_INTERVALS_MILLISECONDS[0]))) {
          auto interval = RETRY_INTERVALS_MILLISECONDS[m_sourceRetryCount];
          m_sourceRetryCount++;

          auto len = (sizeof(RETRY_INTERVALS_MILLISECONDS) / sizeof(RETRY_INTERVALS_MILLISECONDS[0]));
          syslog(LOG_INFO, "QTIMediaPlayer : tryread_AR - size_filled<0 retrying :: total=%lu and m_sourceRetryCount=%u", len, m_sourceRetryCount);

          std::this_thread::sleep_for(std::chrono::milliseconds(interval));
          syslog(LOG_INFO, "QTIMediaPlayer : tryread_AR- size_filled<0 :: Recursivecall to tryread_AR");
          tryread_AttachementReader(size_needed);
        }
      }
      return;
    case AttachmentReader::ReadStatus::OK_OVERRUN_RESET:  // gstreamer requires stable stream.
    case AttachmentReader::ReadStatus::ERROR_OVERRUN:
    case AttachmentReader::ReadStatus::ERROR_BYTES_LESS_THAN_WORD_SIZE:
    case AttachmentReader::ReadStatus::ERROR_INTERNAL:
      auto error = static_cast<int>(status);
      //TODO: add log to print error
      syslog(LOG_ERR, "QTIMediaPlayer : tryread_AR - handleReadDataFailed");
      break;
  }

  syslog(LOG_INFO, "QTIMediaPlayer : tryread_AR - PushEndOfStream called ");
  m_sourceRetryCount = 0;
  //free vector memory
  bufferAttachementReader.clear();
  bufferAttachementReader.shrink_to_fit();

  auto res2 = player->PushEndOfStream();
  if (!res2) {
    syslog(LOG_INFO, "QTIMediaPlayer : tryread_AR - PushEndOfStream failed ");
  }
  return;
}

void QTIMediaPlayer::tryread_IstreamReader(size_t size_needed) {
  if (Istream_Reader == nullptr) {
    syslog(LOG_ERR, "QTIMediaPlayer ::  tryread_IR handleReadDataFailed reason : IR Is NullPtr: call PushEndOfStream");
    auto res2 = player->PushEndOfStream();
    if (!res2) {
      syslog(LOG_INFO, "QTIMediaPlayer : tryread_IR  IR Is NullPtr - PushEndOfStream fail ");
    }
    return;
  }

  if (Istream_repeat && Istream_Reader->eof()) {
    Istream_Reader->clear();
    Istream_Reader->seekg(0);
  }

  std::vector<uint8_t> bufferIstreamReader(size_needed);

  syslog(LOG_DEBUG, "QTIMediaPlayer ::  tryread_IR Reading to local buffer from IStream");
  Istream_Reader->read(reinterpret_cast<std::istream::char_type*>(bufferIstreamReader.data()), bufferIstreamReader.size());

  unsigned long size_filled;

  if (Istream_Reader->bad()) {
    size_filled = 0;
    syslog(LOG_WARNING, "QTIMediaPlayer :  tryread_IR read failed");
  } else {
    size_filled = Istream_Reader->gcount();
    //TODO: add log for pos and eof
    syslog(LOG_DEBUG, "QTIMediaPlayer :  tryread_IR read success size_filled=%lud", size_filled);
  }

  if (size_filled > 0) {
    if (size_filled < size_needed) {
      bufferIstreamReader.resize(size_filled);
    }

    syslog(LOG_INFO, "QTIMediaPlayer : tryread_IR  - PushBuffer called ");
    m_sourceRetryCount = 0;
    auto res = player->PushBuffer(bufferIstreamReader.data(), size_filled);

    if (!res) {
      syslog(LOG_INFO, "QTIMediaPlayer : tryread_IR  - PushBuffer failed");
      return;
    } else {
      return;
    }
  }

  if (Istream_Reader->bad() || (!Istream_repeat && Istream_Reader->eof())) {
    syslog(LOG_INFO, "QTIMediaPlayer : tryread_IR  - PushEndOfStream called ");
    m_sourceRetryCount = 0;
    //free vector memory
    bufferIstreamReader.clear();
    bufferIstreamReader.shrink_to_fit();
    auto res2 = player->PushEndOfStream();
    if (!res2) {
      syslog(LOG_INFO, "QTIMediaPlayer : tryread_IR  - PushEndOfStream fail ");
    }
    return;
  }

  //free vector memory
  bufferIstreamReader.clear();
  bufferIstreamReader.shrink_to_fit();

  if (m_sourceRetryCount < sizeof(RETRY_INTERVALS_MILLISECONDS) / sizeof(RETRY_INTERVALS_MILLISECONDS[0])) {
    auto interval = RETRY_INTERVALS_MILLISECONDS[m_sourceRetryCount];
    m_sourceRetryCount++;

    auto len = (sizeof(RETRY_INTERVALS_MILLISECONDS) / sizeof(RETRY_INTERVALS_MILLISECONDS[0]));
    syslog(LOG_INFO, "QTIMediaPlayer : tryread_IR - size_filled<0 retrying :: total=%lu and m_sourceRetryCount=%u", len, m_sourceRetryCount);

    std::this_thread::sleep_for(std::chrono::milliseconds(interval));
    syslog(LOG_INFO, "QTIMediaPlayer : tryread_IR- size_filled<0 :: Recursivecall to tryread_IR");
    tryread_IstreamReader(size_needed);
  }
  return;
}
void QTIMediaPlayer::handleSetAttachmentReaderSource(
    std::shared_ptr<AttachmentReader> reader,
    std::promise<QTIMediaPlayer::SourceId>* promise,
    const avsCommon::utils::AudioFormat* audioFormat) {
  syslog(LOG_INFO, "QTIMediaPlayer : handleSetARSource");

  tearDownTransientPipelineElements(true);

  Attachment_Reader = std::move(reader);
  adk::MediaPlayer::MediaInfo info;

  if (audioFormat) {
    syslog(LOG_DEBUG, "QTIMediaPlayer : handleSetARSource :audioFormat Present - getCapsStringcalled ");
    std::string caps = getCapsString(*audioFormat);
    info = {
        .format = caps};

    if (player) {
      syslog(LOG_DEBUG, "QTIMediaPlayer : handleSetARSource(audioFormat) :ADK-MP SetSource(info) called ");
      auto setsource_res = player->SetSource(info, [&](size_t size_needed) {
        syslog(LOG_DEBUG, "QTIMediaPlayer : handleSetARSource(audioFormat) : ADK-MP onNeedDatacb ");
        m_sourceRetryCount = 0;
        tryread_AttachementReader(size_needed);
        return; }, [&](uint16_t offset) {
    	  	  	  if (Attachment_Reader) {
    	syslog(LOG_DEBUG, "QTIMediaPlayer : handleSetARSource(audioFormat) : -  ADK-MP onSeekDatacb offset=%d",offset);
    	  	  		Attachment_Reader->seek(offset);
    	  	  	  } else {
    	  	  syslog(LOG_ERR, "QTIMediaPlayer : handleSetARSource(audioFormat) : - ADK-MP onSeekDatacb failed reason nullReader");
    	  	  	  } }, [&]() {
    	  	  		syslog(LOG_DEBUG, "QTIMediaPlayer : handleSetARSource(audioFormat) : -  ADK-MP onEnoughdatacb");
    	  	  		m_sourceRetryCount = 0; });

      if (setsource_res) {
        syslog(LOG_DEBUG, "QTIMediaPlayer :handleSetARSource(audioFormat): SetSource(info) success ");
        m_currentId = ++g_id;
        m_offsetManager.setIsSeekable(true);
        promise->set_value(m_currentId);
      } else {
        syslog(LOG_ERR, "QTIMediaPlayer :handleSetARSource(audioFormat): SetSource(info) Failed ");
        promise->set_value(ERROR_SOURCE_ID);
      }
    } else {
      syslog(LOG_ERR, "QTIMediaPlayer :handleSetARSource(audioFormat): Adk-MediaPlayer is null");
      promise->set_value(ERROR_SOURCE_ID);
    }
  } else {
    if (player) {
      syslog(LOG_DEBUG, "QTIMediaPlayer : handleSetARSource : - SetSource called ");

      auto setsource_res = player->SetSource([&](size_t size_needed) {
      syslog(LOG_DEBUG, "QTIMediaPlayer : handleSetARSource : ADK-MP onNeedDatacb ");
      m_sourceRetryCount = 0;
        tryread_AttachementReader(size_needed);
        return; }, [&](uint16_t offset) {
	  syslog(LOG_DEBUG, "QTIMediaPlayer : handleSetARSource : - ADK-MP onSeekDatacb  offset=%d",offset);
	  	  if (Attachment_Reader) {
	  		Attachment_Reader->seek(offset);
	  	  } else {

	  syslog(LOG_ERR, "QTIMediaPlayer : handleSetARSource: - ADK-MP onSeekDatacb failed reason nullReader");
	  	  } }, [&]() {
	  	  		syslog(LOG_DEBUG, "QTIMediaPlayer : handleSetARSource(audioFormat) : -  ADK-MP onEnoughdatacb");
	  	  		m_sourceRetryCount = 0; });

      if (setsource_res) {
        syslog(LOG_DEBUG, "QTIMediaPlayer :handleSetARSource: SetSource(no info)success ");
        m_currentId = ++g_id;
        m_offsetManager.setIsSeekable(true);

        if (m_urlConverter) {
          if (m_urlConverter->getDesiredStreamingPoint() == std::chrono::milliseconds::zero()) {
            syslog(LOG_DEBUG, "QTIMediaPlayer : handleSetARSource : getDesiredStreamingPoint is zero");
          } else {
            syslog(LOG_DEBUG, "QTIMediaPlayer : handleSetARSource : setSeekPoint : ");
            m_offsetManager.setSeekPoint(
                m_urlConverter->getDesiredStreamingPoint() - m_urlConverter->getStartStreamingPoint());

            if (m_offsetManager.isSeekable() && m_offsetManager.isSeekPointSet()) {
              syslog(LOG_INFO, "QTIMediaPlayer : handleSetARSource : ISseekable & seekpointset is true : call seek ");
              if (!seek()) {
                std::string error = "seekFailed";
                syslog(LOG_ERR, "QTIMediaPlayer :handleSetARSource  : seekFailed");
                sendPlaybackError(ErrorType::MEDIA_ERROR_INTERNAL_DEVICE_ERROR, error);
              };
            }
          }
        }

        promise->set_value(m_currentId);
      } else {
        syslog(LOG_ERR, "QTIMediaPlayer :handleSetARSource: setsource_res Failed ");
        promise->set_value(ERROR_SOURCE_ID);
      }
    } else {
      syslog(LOG_ERR, "QTIMediaPlayer :handleSetARSource: ADK-MP is null");
      promise->set_value(ERROR_SOURCE_ID);
    }
  }
}

void QTIMediaPlayer::handleSetIStreamSource(
    std::shared_ptr<std::istream> stream,
    bool repeat,
    std::promise<QTIMediaPlayer::SourceId>* promise) {
  tearDownTransientPipelineElements(true);

  syslog(LOG_INFO, "QTIMediaPlayer : handleSetIStreamSource");
  Istream_Reader = std::move(stream);
  Istream_repeat = repeat;

  syslog(LOG_DEBUG, "QTIMediaPlayer : SetIStreamSource :audioFormat NotPreset");

  if (player) {
    syslog(LOG_DEBUG, "QTIMediaPlayer : SetIStreamSource : - SetSource called ");

    auto setsource_res = player->SetSource([&](size_t size_needed) {
    	m_sourceRetryCount = 0;
      tryread_IstreamReader(size_needed);
      return; }, [&](uint16_t offset) {
	  syslog(LOG_DEBUG, "QTIMediaPlayer : SetIStreamSource: - ADK-MP onSeekDatacb offset=%d",offset);
	  Istream_Reader->clear();
	  Istream_Reader->seekg(offset);
	    syslog(LOG_DEBUG, "QTIMediaPlayer : SetIStreamSource : - ADK-MP onSeekDatacb  done"); }, [&]() {
	  		syslog(LOG_DEBUG, "QTIMediaPlayer : handleSetARSource(audioFormat) : -  ADK-MP onEnoughdatacb");
	  		m_sourceRetryCount = 0; });

    if (setsource_res) {
      syslog(LOG_DEBUG, "QTIMediaPlayer :SetIStreamSource: SetSource success ");
      m_currentId = ++g_id;
      promise->set_value(m_currentId);
    } else {
      syslog(LOG_ERR, "QTIMediaPlayer :SetIStreamSource: SetSource Failed ");
      promise->set_value(ERROR_SOURCE_ID);
    }
  } else {
    syslog(LOG_ERR, "QTIMediaPlayer :SetIStreamSource: ADK-MP is null");
    promise->set_value(ERROR_SOURCE_ID);
  }
}

void QTIMediaPlayer::handleSetUrlSource(
    const std::string& url,
    std::chrono::milliseconds offset,
    std::promise<SourceId>* promise) {
  syslog(LOG_INFO, "QTIMediaPlayer : handleSetUrlSource");

  tearDownTransientPipelineElements(true);

  m_urlConverter = alexaClientSDK::playlistParser::UrlContentToAttachmentConverter::create(
      m_contentFetcherFactory, url, shared_from_this(), offset);
  if (!m_urlConverter) {
    syslog(LOG_ERR, "QTIMediaPlayer : SetUrlSource : setSourceUrlFailed reason badUrlConverter");
    promise->set_value(ERROR_SOURCE_ID);
    return;
  }

  auto attachment = m_urlConverter->getAttachment();
  if (!attachment) {
    syslog(LOG_ERR, "QTIMediaPlayer : SetUrlSource : setSourceUrlFailed reason badAttachmentReceived");
    promise->set_value(ERROR_SOURCE_ID);
    return;
  }

  std::shared_ptr<avsCommon::avs::attachment::AttachmentReader> reader =
      attachment->createReader(sds::ReaderPolicy::NONBLOCKING);
  if (!reader) {
    syslog(LOG_ERR, "QTIMediaPlayer : SetUrlSource : setSourceUrlFailed reason failedToCreateAttachmentReader");
    promise->set_value(ERROR_SOURCE_ID);
    return;
  }

  syslog(LOG_DEBUG, "QTIMediaPlayer : SetUrlSource : calling handleSetAttachmentReaderSource");

  handleSetAttachmentReaderSource(reader, promise);
}

void QTIMediaPlayer::handlePlay(SourceId id, std::promise<bool>* promise) {
  syslog(LOG_INFO, "QTIMediaPlayer : handlePlayCalled  idPassed=%lu and currentId=%lu", id, m_currentId);
  if (!validateSourceAndId(id)) {
    syslog(LOG_ERR, "QTIMediaPlayer : handlePlay : validateSourceAndId failed ");
    promise->set_value(false);
    return;
  }

  if (player) {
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
#if 0
    GstState startingState = GST_STATE_PAUSED;
    gint percent = 0;
    if ((GST_STATE_PAUSED == curState) && (queryBufferPercent(&percent))) {
        if (100 == percent) {
            startingState = GST_STATE_PLAYING;
        }
    }
#endif

    syslog(LOG_DEBUG, "QTIMediaPlayer : handlePlay : ADK-MP - playCalled");
    auto res = player->Play();

    switch (res) {
      case adk::MediaPlayer::Failure: {
        const std::string errorMessage{"reason=gstElementSetStateFailure"};
        syslog(LOG_ERR, "QTIMediaPlayer : handlePlayFailed : reason=gstElementSetStateFailure");
        sendPlaybackError(ErrorType::MEDIA_ERROR_INTERNAL_DEVICE_ERROR, errorMessage);
      }
        return;
      default:
        syslog(LOG_DEBUG, "QTIMediaPlayer : handlePlay :ADK-MP - playsuccess");
        if (m_urlConverter) {
          if (m_urlConverter->getDesiredStreamingPoint() == std::chrono::milliseconds::zero()) {
            syslog(LOG_DEBUG, "QTIMediaPlayer : handlePlay :ADK-MP - playsuccess : getDesiredStreamingPoint is zero return");
            return;
          }
          syslog(LOG_DEBUG, "QTIMediaPlayer : handlePlay :ADK-MP - playsuccess : setSeekPoint ");
          m_offsetManager.setSeekPoint(
              m_urlConverter->getDesiredStreamingPoint() - m_urlConverter->getStartStreamingPoint());
        }
        // Allow sending callbacks to be handled on the bus message
        return;
    }
  } else {
    syslog(LOG_ERR, "QTIMediaPlayer : handlePlay : ADK-MP - error nullptr");
    promise->set_value(false);
    return;
  }
}

void QTIMediaPlayer::handleStop(QTIMediaPlayer::SourceId id, std::promise<bool>* promise) {
  syslog(LOG_INFO, "QTIMediaPlayer : handleStopCalled  idPassed=%lu and currentId=%lu", id, m_currentId);
  if (!validateSourceAndId(id)) {
    syslog(LOG_ERR, "QTIMediaPlayer : handleStop : validateSourceAndId failed ");
    promise->set_value(false);
    return;
  }

  if (player) {
    adk::MediaPlayer::State current_state = player->GetState();
    //ToDo need to handle
    // Getting the Getstate failed return value.   (GST_STATE_CHANGE_FAILURE)

    if (current_state == adk::MediaPlayer::State::Stopped) {
      syslog(LOG_WARNING, "QTIMediaPlayer : handleStopfailed reason alreadyStopped");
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
    m_stop_to_stop = false;
    syslog(LOG_DEBUG, "QTIMediaPlayer : handleStop : ADK-MP - stopCalled");
    auto res = player->Stop();

    if (res == adk::MediaPlayer::Failure) {
      syslog(LOG_ERR, "QTIMediaPlayer : handleStop : ADK-MP - stopFail");
      promise->set_value(false);
    } else {
      syslog(LOG_DEBUG, "QTIMediaPlayer : handleStop :ADK-MP - stopsuccess");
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
    syslog(LOG_ERR, "QTIMediaPlayer : handleStop : ADK-MP - error nullptr");
    promise->set_value(false);
  }
}

void QTIMediaPlayer::handlePause(QTIMediaPlayer::SourceId id, std::promise<bool>* promise) {
  syslog(LOG_INFO, "QTIMediaPlayer : handlePauseCalled  idPassed=%lu and currentId=%lu", id, m_currentId);
  if (!validateSourceAndId(id)) {
    syslog(LOG_ERR, "QTIMediaPlayer : handlePause : validateSourceAndId failed ");
    promise->set_value(false);
    return;
  }
  if (player) {
    adk::MediaPlayer::State current_state = player->GetState();
    //ToDo need to handle
    // Getting the Getstate failed return value.   (GST_STATE_CHANGE_FAILURE)

    /*
         * If a play() or resume() call is pending, we want to try pausing immediately to avoid blips in audio.
         */
    if (m_playPending || m_resumePending) {
      syslog(LOG_DEBUG, "QTIMediaPlayer : handlePause : playOrResumePending ");
      if (m_pausePending) {
        syslog(LOG_INFO, "QTIMediaPlayer : handlePauseFailed : reason pauseCurrentlyPending");
        promise->set_value(false);
        return;
      }

      syslog(LOG_DEBUG, "QTIMediaPlayer : handlePause : ADK-MP - PauseCalled");
      auto res = player->Pause();

      if (res == adk::MediaPlayer::Failure) {
        syslog(LOG_ERR, "QTIMediaPlayer : handlePause : ADK-MP - PauseFail");
        promise->set_value(false);
      } else {
        syslog(LOG_DEBUG, "QTIMediaPlayer : handlePause :ADK-MP -Pausesuccess ");
        m_pauseImmediately = true;
        syslog(LOG_INFO, "QTIMediaPlayer : handlePause : ADK-MP - m_pauseImmediately = true");
        promise->set_value(true);
      }
      return;
    }

    if (current_state != adk::MediaPlayer::State::Playing) {
      syslog(LOG_WARNING, "QTIMediaPlayer : handlePausefailed reason noAudioPlaying");
      promise->set_value(false);
      return;
    }

    if (m_pausePending) {
      syslog(LOG_INFO, "QTIMediaPlayer : handlePausefailed reason pauseCurrentlyPending");
      promise->set_value(false);
      return;
    }

    syslog(LOG_DEBUG, "QTIMediaPlayer : handlePause : ADK-MP - PauseCalled");
    auto res = player->Pause();

    if (res == adk::MediaPlayer::Failure) {
      syslog(LOG_ERR, "QTIMediaPlayer : handlePause : ADK-MP - PauseFail");
      promise->set_value(false);

    } else {
      m_pausePending = true;
      promise->set_value(true);
    }
  } else {
    syslog(LOG_ERR, "QTIMediaPlayer : handlePause : ADK-MP - error nullptr");
    promise->set_value(false);
  }
}

void QTIMediaPlayer::handleResume(QTIMediaPlayer::SourceId id, std::promise<bool>* promise) {
  syslog(LOG_INFO, "QTIMediaPlayer : handleResumeCalled  idPassed=%lu and currentId=%lu", id, m_currentId);
  if (!validateSourceAndId(id)) {
    syslog(LOG_ERR, "QTIMediaPlayer : handleResume : validateSourceAndId failed ");
    promise->set_value(false);
    return;
  }
  if (player) {
    adk::MediaPlayer::State current_state = player->GetState();
    //ToDo need to handle
    // Getting the Getstate failed return value.   (GST_STATE_CHANGE_FAILURE)

    if (current_state == adk::MediaPlayer::State::Playing) {
      syslog(LOG_WARNING, "QTIMediaPlayer : handleResumeFailed reason alreadyPlaying");
      promise->set_value(false);
      return;
    }

    // Only unpause if currently paused.
    if (current_state != adk::MediaPlayer::State::Paused) {
      syslog(LOG_WARNING, "QTIMediaPlayer : handleResumeFailed reason notCurrentlyPaused");
      promise->set_value(false);
      return;
    }

    if (m_resumePending) {
      syslog(LOG_INFO, "QTIMediaPlayer : handleResumeFailed reason resumeCurrentlyPending");
      promise->set_value(false);
      return;
    }

    syslog(LOG_DEBUG, "QTIMediaPlayer : handleResume :ADK-MP - playCalled(ResumeCalled)");
    auto res = player->Play();

    if (res == adk::MediaPlayer::Failure) {
      syslog(LOG_ERR, "QTIMediaPlayer : handleResume :ADK-MP - playFail(ResumeFail)");
      promise->set_value(false);

    } else {
      syslog(LOG_DEBUG, "QTIMediaPlayer : handleResume :ADK-MP - playsuccess(Resumesuccess)");
      // if state change from pause to play success(RESUME)
      m_resumePending = true;
      m_pauseImmediately = false;
      promise->set_value(true);
    }
  } else {
    syslog(LOG_ERR, "QTIMediaPlayer : handleResume : ADK-MP - error nullptr");
    promise->set_value(false);
  }
}

void QTIMediaPlayer::handleGetOffset(SourceId id, std::promise<std::chrono::milliseconds>* promise) {
  syslog(LOG_INFO, "QTIMediaPlayer : handleGetOffsetCalled  idPassed=%lu and currentId=%lu", id, m_currentId);

  if (!validateSourceAndId(id)) {
    syslog(LOG_ERR, "QTIMediaPlayer : handleGetOffset : validateSourceAndId fail ");
    promise->set_value(m_offsetBeforeTeardown);
    return;
  }

  if (player) {
    adk::MediaPlayer::State current_state = player->GetState();
    //ToDo need to handle
    // Getting the state was not successful (GST_STATE_CHANGE_ASYNC or GST_STATE_CHANGE_NO_PREROLL).
    // Getting the state failed.   (GST_STATE_CHANGE_FAILURE)

    if (current_state != adk::MediaPlayer::State::Playing && current_state != adk::MediaPlayer::State::Paused) {
      syslog(LOG_ERR, "QTIMediaPlayer : handleGetOffsetFailed reason invalidPipelineState");
    } else {
      syslog(LOG_DEBUG, "QTIMediaPlayer : handleGetOffset : ADK-MP - GetPositionCalled");
      std::chrono::nanoseconds res = player->GetPosition();

      if (res != std::chrono::nanoseconds(0)) {
        //GetPosition() Query succeeded
        syslog(LOG_DEBUG, "QTIMediaPlayer : handleGetOffset :ADK-MP - GetPositionsuccess");
        std::chrono::milliseconds startStreamingPoint = std::chrono::milliseconds::zero();
        if (m_urlConverter) {
          startStreamingPoint = m_urlConverter->getStartStreamingPoint();
        }

        promise->set_value(
            startStreamingPoint + std::chrono::duration_cast<std::chrono::milliseconds>(res));
        return;
      } else {
        syslog(LOG_ERR, "QTIMediaPlayer : handleGetOffset : ADK-MP - GetPositionFail(zero)");
      }
    }
    promise->set_value(MEDIA_PLAYER_INVALID_OFFSET);
  } else {
    syslog(LOG_ERR, "QTIMediaPlayer : handleGetOffset : ADK-MP - error nullptr");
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
    syslog(LOG_INFO, "QTIMediaPlayer::callingOnPlaybackStarted : currentId=%lu", m_currentId);
    m_playbackStartedSent = true;
    m_playPending = false;
    if (m_playerObserver) {
      m_playerObserver->onPlaybackStarted(m_currentId);
    }
  }
}

void QTIMediaPlayer::sendPlaybackFinished() {

  if (m_currentId == ERROR_SOURCE_ID) {
    syslog(LOG_ERR, "QTIMediaPlayer::sendPlaybackFinished : invalidsourceifd");
    return;
  }
  m_isPaused = false;
  m_playbackStartedSent = false;

  uint64_t temp_id = m_currentId;

  tearDownTransientPipelineElements(false);
  if (m_urlConverter) {
    m_urlConverter->shutdown();
  }
  m_urlConverter.reset();
  if (!m_playbackFinishedSent) {
    m_playbackFinishedSent = true;
    if (m_playerObserver) {
      syslog(LOG_INFO, "QTIMediaPlayer::callingOnPlaybackFinished : currentId=%lu", temp_id);
      m_playerObserver->onPlaybackFinished(temp_id);
    }
  }
  m_playbackStartedSent = false;
}

void QTIMediaPlayer::sendPlaybackPaused() {
  syslog(LOG_INFO, "QTIMediaPlayer::callingOnPlaybackPaused : currentId=%lu", m_currentId);
  m_pausePending = false;
  m_isPaused = true;
  if (m_playerObserver) {
    m_playerObserver->onPlaybackPaused(m_currentId);
  }
}

void QTIMediaPlayer::sendPlaybackResumed() {
  syslog(LOG_INFO, "QTIMediaPlayer::callingOnPlaybackResumed : currentId=%lu", m_currentId);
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
  uint64_t temp_id = m_currentId;
  tearDownTransientPipelineElements(false);
  if (m_urlConverter) {
    m_urlConverter->shutdown();
  }
  m_urlConverter.reset();
  if (m_playerObserver) {
    syslog(LOG_INFO, "QTIMediaPlayer::callingOnPlaybackStopped : currentId=%lu", temp_id);
    m_playerObserver->onPlaybackStopped(temp_id);
  }
}

void QTIMediaPlayer::sendPlaybackError(const ErrorType& type, const std::string& error) {
  if (m_currentId == ERROR_SOURCE_ID) {
    return;
  }

  m_playPending = false;
  m_pausePending = false;
  m_resumePending = false;
  m_pauseImmediately = false;

  m_oldstateisplay = false;

  uint64_t temp_id = m_currentId;

  tearDownTransientPipelineElements(false);
  if (m_urlConverter) {
    m_urlConverter->shutdown();
  }
  m_urlConverter.reset();
  if (m_playerObserver) {
    syslog(LOG_INFO, "QTIMediaPlayer::callingOnPlaybackError : currentId=%lu", temp_id);
    m_playerObserver->onPlaybackError(temp_id, type, error);
  }
}

void QTIMediaPlayer::sendBufferUnderrun() {
  syslog(LOG_INFO, "QTIMediaPlayer::callingsendBufferUnderrun : currentId=%lu", m_currentId);
  if (m_playerObserver) {
    m_playerObserver->onBufferUnderrun(m_currentId);
  }
}

void QTIMediaPlayer::sendBufferRefilled() {
  syslog(LOG_INFO, "QTIMediaPlayer::callingsendBufferRefilled : currentId=%lu", m_currentId);
  if (m_playerObserver) {
    m_playerObserver->onBufferRefilled(m_currentId);
  }
}

bool QTIMediaPlayer::validateSourceAndId(SourceId id) {
  syslog(LOG_DEBUG, "QTIMediaPlayer : validateSourceAndId");
  if (id != m_currentId) {
    syslog(LOG_ERR, "QTIMediaPlayer : validateSourceAndIdFailed and reason : sourceIdMismatch");
    return false;
  }
  return true;
}

void QTIMediaPlayer::cleanUpSource() {
  syslog(LOG_DEBUG, "QTIMediaPlayer : cleanUpSource() ");

  if (player) {
    m_stop_to_stop = true;
    syslog(LOG_ERR, "QTIMediaPlayer : cleanUpSource() : ADK-MP - stop called");
    auto res = player->Stop();
    if (res == adk::MediaPlayer::Failure) {
      syslog(LOG_ERR, "QTIMediaPlayer : cleanUpSource() : ADK-MP - stopFail");
    }
  } else {
    syslog(LOG_ERR, "QTIMediaPlayer : cleanUpSource() :- ADK-MP player is nullptr");
  }
}

//Extra adk-mediaplayer functions

std::string QTIMediaPlayer::getCapsString(const avsCommon::utils::AudioFormat& audioFormat) {
  syslog(LOG_DEBUG, "QTIMediaPlayer : getCapsString");

  std::stringstream caps;
  switch (audioFormat.encoding) {
    case AudioFormat::Encoding::LPCM:
      caps << "audio/x-raw";
      break;
    case AudioFormat::Encoding::OPUS:
      syslog(LOG_ERR, "QTIMediaPlayer does not handle OPUS data");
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
  syslog(LOG_DEBUG, "QTIMediaPlayer : ADK-MP::OnEndOfStream");

  //ToDo handle later
#if 0
  if (!m_source->handleEndOfStream()) {
      const std::string errorMessage{"reason=sourceHandleEndOfStreamFailed"};
      ACSDK_ERROR(LX("handleBusMessageFailed").m(errorMessage));
      sendPlaybackError(ErrorType::MEDIA_ERROR_INTERNAL_DEVICE_ERROR, errorMessage);
      break;
  }
#endif
  // Continue playback if there is additional data.
  if (Istream_repeat) {
    Istream_Reader->clear();
    Istream_Reader->seekg(0);

    m_stop_to_stop = true;
    syslog(LOG_DEBUG, "QTIMediaPlayer : ADK-MP::Has additional_data stop called");
    auto res = player->Stop();
    if (res == adk::MediaPlayer::Failure) {
      syslog(LOG_ERR, "QTIMediaPlayer : Has additional_data : ADK-MP - stopFail");
      const std::string errorMessage{"reason=setPipelineToNullFailed"};
      syslog(LOG_ERR, "QTIMediaPlayer : Has additional_data continuingPlaybackFailed : reason=setPipelineToNullFailed");
      sendPlaybackError(ErrorType::MEDIA_ERROR_INTERNAL_DEVICE_ERROR, errorMessage);
      return;
    } else {
      syslog(LOG_DEBUG, "QTIMediaPlayer : Has additional_data :ADK-MP - stopsuccess");
    }

    syslog(LOG_DEBUG, "QTIMediaPlayer : Has additional_data  : ADK-MP - playCalled");
    auto res1 = player->Play();
    if (res1 == adk::MediaPlayer::Failure) {
      const std::string errorMessage{"reason=setPipelineToPlayingFailed"};
      syslog(LOG_ERR, "QTIMediaPlayer : Has additional_data continuingPlaybackFailed : reason=gstElementSetStateFailure");
      sendPlaybackError(ErrorType::MEDIA_ERROR_INTERNAL_DEVICE_ERROR, errorMessage);
      return;
    } else {
      syslog(LOG_DEBUG, "QTIMediaPlayer : Has additional_data :ADK-MP - playsuccess");
    }
  }
  sendPlaybackFinished();
}

void QTIMediaPlayer::OnError_Adk(adk::MediaPlayer::ErrorType error_type,
    std::string error_msg, std::string debug_msg) {
  std::cout << "OnError_Adk error_msg= " << error_msg << std::endl;

  syslog(LOG_INFO, "QTIMediaPlayer :ADK-MP::OnError_Adk error_type=%d", error_type);
  syslog(LOG_INFO, "QTIMediaPlayer :ADK-MP::OnError_Adk error_msg=%s", error_msg.c_str());
  syslog(LOG_INFO, "QTIMediaPlayer :ADK-MP::OnError_Adk debug_msg=%s", debug_msg.c_str());

  if (Attachment_Reader == nullptr || Istream_Reader == nullptr) {
    syslog(LOG_DEBUG, "QTIMediaPlayer :ADK-MP::OnError_Adk : Reader is null, so do not send sendPlaybackError");
    return;
  }
#if 0
  bool isPlaybackRemote = m_source ? m_source->isPlaybackRemote() : false;
  sendPlaybackError(gerrorToErrorType(error, isPlaybackRemote), error->message);
#endif
  if (error_type == adk::MediaPlayer::ErrorType::GENERAL) {
    sendPlaybackError(ErrorType::MEDIA_ERROR_INTERNAL_DEVICE_ERROR, error_msg);
  }
}

// original
void QTIMediaPlayer::OnStateChanged(adk::MediaPlayer::State new_state) {
  adk::MediaPlayer::State current_state = new_state;

  syslog(LOG_DEBUG, "QTIMediaPlayer :ADK-MP::OnStateChanged");

  if (current_state == adk::MediaPlayer::State::Playing) {
    m_oldstateisplay = true;
    syslog(LOG_INFO, "QTIMediaPlayer :ADK-MP::OnStateChanged : State::Playing");

    if (!m_playbackStartedSent) {
      sendPlaybackStarted();
    } else {
      if (m_isBufferUnderrun) {
        sendBufferRefilled();
        m_isBufferUnderrun = false;
      }
      if (m_isPaused) {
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
    else if (GST_STATE_PLAYING == pendingState) {
        // GStreamer seeks should be performed when the pipeline is in the PAUSED or PLAYING state only,
        // so just before we make our first upwards state change from PAUSED to PLAYING, we perform the
        // seek.
        if (m_offsetManager.isSeekable() && m_offsetManager.isSeekPointSet()) {
            if (!seek()) {
                std::string error = "seekFailed";
                ACSDK_ERROR(LX(error));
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
    if (m_stop_to_stop) {
      syslog(LOG_DEBUG, "QTIMediaPlayer : OnStateChanged() : State=Stopped : (GST_STATE_CHANGE_NULL_TO_NULL), so do not sendPlaybackStopped()");
      m_stop_to_stop = false;
    } else {
      syslog(LOG_DEBUG, "QTIMediaPlayer : OnStateChanged() : State=Stopped : (GST_STATE_CHANGE_READY_TO_NULL), so send sendPlaybackStopped()");
      sendPlaybackStopped();
    }
  }
}

void QTIMediaPlayer::OnBuffering(unsigned int buffering_percent) {
  syslog(LOG_DEBUG, "QTIMediaPlayer :ADK-MP::OnBuffering");
  if (buffering_percent < 100) {
    if (player) {
      syslog(LOG_DEBUG, "QTIMediaPlayer : OnBufferunderrun : ADK-MP - PauseCalled");
      auto res = player->Pause();

      if (res == adk::MediaPlayer::Failure) {
        syslog(LOG_ERR, "QTIMediaPlayer : OnBufferunderrun : ADK-MP - pausingOnBufferUnderrunFailed");
        std::string error = "pausingOnBufferUnderrunFailed";
        sendPlaybackError(ErrorType::MEDIA_ERROR_INTERNAL_DEVICE_ERROR, error);
        return;
      }
    } else {
      syslog(LOG_ERR, "QTIMediaPlayer : OnBufferunderrun : ADK-MP - error nullptr");
      return;
    }

    // Only enter bufferUnderrun after playback has started.
    if (m_playbackStartedSent) {
      m_isBufferUnderrun = true;
    }
  } else {
    syslog(LOG_DEBUG, "QTIMediaPlayer :ADK-MP::OnBufferRefilled");
    if (m_pauseImmediately) {
      // To avoid starting to play if a pause() was called immediately after calling a play()
      return;
    }

    bool isSeekable = false;
    syslog(LOG_DEBUG, "QTIMediaPlayer :ADK-MP::OnBufferRefilled : queryIsSeekablecalled");

    if (queryIsSeekable(&isSeekable)) {
      m_offsetManager.setIsSeekable(isSeekable);
      syslog(LOG_DEBUG, "QTIMediaPlayer :ADK-MP::OnBufferRefilled : queryIsSeekable success,m_offsetManager setseekable ");
    }

    if (m_offsetManager.isSeekable() && m_offsetManager.isSeekPointSet()) {
      syslog(LOG_DEBUG, "QTIMediaPlayer :ADK-MP::OnBufferRefilled : seek called");
      seek();
    } else {
      if (player) {
        syslog(LOG_DEBUG, "QTIMediaPlayer : OnBufferRefilled : ADK-MP - PlayCalled");
        auto res = player->Play();

        if (res == adk::MediaPlayer::Failure) {
          syslog(LOG_ERR, "QTIMediaPlayer : OnBufferRefilled : ADK-MP - resumingOnBufferRefilledFailed");
          std::string error = "resumingOnBufferRefilledFailed";
          sendPlaybackError(ErrorType::MEDIA_ERROR_INTERNAL_DEVICE_ERROR, error);
        }
      } else {
        syslog(LOG_ERR, "QTIMediaPlayer : OnBufferRefilled : ADK-MP - error nullptr");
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
    syslog(LOG_ERR, "QTIMediaPlayer : OnMetadataChanged : ADK-MP - error nullptr");
  }
}

void QTIMediaPlayer::SetNextCb(std::function<void(void)> onNextCb) {
  if (player) {
    player->SetNextCb(onNextCb);
  }
}

void QTIMediaPlayer::SetPreviousCb(std::function<void(void)> onPreviousCb) {
  if (player) {
    player->SetPreviousCb(onPreviousCb);
  }
}

void QTIMediaPlayer::SetPlayCb(std::function<void(void)> onPlayCb) {
  if (player) {
    player->SetPlayCb(onPlayCb);
  }
}

void QTIMediaPlayer::SetPauseCb(std::function<void(void)> onPauseCb) {
  if (player) {
    player->SetPauseCb(onPauseCb);
  }
}

void QTIMediaPlayer::SetOnMuteUpdatedCb(std::function<void(bool mute_state)> onMuteUpdatedCb) {
  if (player) {
    player->SetOnMuteUpdatedCb(onMuteUpdatedCb);
  }
}

void QTIMediaPlayer::SetOnVolumeUpdatedCb(std::function<void(double volume)> onVolumeUpdatedCb) {
  if (player) {
    player->SetOnVolumeUpdatedCb(onVolumeUpdatedCb);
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

void QTIMediaPlayer::setEqualizerBandLevels(audio::EqualizerBandLevelMap bandLevelMap) {
  //    if (!m_equalizerEnabled) {
  //        return;
  //    }
  //    std::promise<void> promise;
  //    auto future = promise.get_future();
  //    std::function<gboolean()> callback = [this, &promise, bandLevelMap]() {
  //        auto it = bandLevelMap.find(audio::EqualizerBand::BASS);
  //        if (bandLevelMap.end() != it) {
  //            g_object_set(
  //                G_OBJECT(m_pipeline.equalizer),
  //                GSTREAMER_BASS_BAND_NAME,
  //                static_cast<gdouble>(clampEqualizerLevel(it->second)),
  //                NULL);
  //        }
  //        it = bandLevelMap.find(audio::EqualizerBand::MIDRANGE);
  //        if (bandLevelMap.end() != it) {
  //            g_object_set(
  //                G_OBJECT(m_pipeline.equalizer),
  //                GSTREAMER_MIDRANGE_BAND_NAME,
  //                static_cast<gdouble>(clampEqualizerLevel(it->second)),
  //                NULL);
  //        }
  //        it = bandLevelMap.find(audio::EqualizerBand::TREBLE);
  //        if (bandLevelMap.end() != it) {
  //            g_object_set(
  //                G_OBJECT(m_pipeline.equalizer),
  //                GSTREAMER_TREBLE_BAND_NAME,
  //                static_cast<gdouble>(clampEqualizerLevel(it->second)),
  //                NULL);
  //        }
  //        promise.set_value();
  //        return false;
  //    };
  //    if (queueCallback(&callback) != UNQUEUED_CALLBACK) {
  //        future.get();
  //    }
}

int QTIMediaPlayer::getMinimumBandLevel() {
  return MIN_EQUALIZER_LEVEL;
}

int QTIMediaPlayer::getMaximumBandLevel() {
  return MAX_EQUALIZER_LEVEL;
}

}  // namespace mediaPlayer
}  // namespace alexaClientSDK
