/*
 * Copyright 2017-2018 Amazon.com, Inc. or its affiliates. All Rights Reserved.
 *
 * Licensed under the Apache License, Version 2.0 (the "License").
 * You may not use this file except in compliance with the License.
 * A copy of the License is located at
 *
 *     http://aws.amazon.com/apache2.0/
 *
 * or in the "license" file accompanying this file. This file is distributed
 * on an "AS IS" BASIS, WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either
 * express or implied. See the License for the specific language governing
 * permissions and limitations under the License.
 */

//#include <rapidjson/document.h>
//#include <rapidjson/error/en.h>

#include <AVSClientIntegration/SampleApp/GuiRenderer.h>

namespace voiceUIFramework {
namespace avsManager {

using namespace alexaClientSDK;

/// Tag for find the AudioItemId in the payload of the RenderPlayerInfo directive
static const std::string AUDIO_ITEM_ID_TAG("audioItemId");

/// Tag for find the template type in the payload of the RenderTemplate directive
static const std::string TEMPLATE_TYPE_TAG("type");

/// Tag for find the title node in the payload of the RenderTemplate directive
static const std::string TITLE_NODE("title");

/// Tag for find the maintitle in the title node of the RenderTemplate directive
static const std::string MAIN_TITLE_TAG("mainTitle");

static const std::string RENDER_TEMPLATE_HEADER =
    "##############################################################################\n"
    "#     RenderTemplateCard                                                      \n"
    "#-----------------------------------------------------------------------------\n";

static const std::string RENDER_TEMPLATE_CLEARED =
    "##############################################################################\n"
    "#     RenderTemplateCard - Cleared                                            \n"
    "##############################################################################\n";

static const std::string RENDER_FOOTER =
    "##############################################################################\n";

static const std::string RENDER_PLAYER_INFO_HEADER =
    "##############################################################################\n"
    "#     RenderPlayerInfoCard                                                    \n"
    "#-----------------------------------------------------------------------------\n";

static const std::string RENDER_PLAYER_INFO_CLEARED =
    "##############################################################################\n"
    "#     RenderPlayerInfoCard - Cleared                                          \n"
    "##############################################################################\n";

void GuiRenderer::renderTemplateCard(const std::string& jsonPayload, avsCommon::avs::FocusState focusState) {
  Json::Value root;
  Json::Reader reader;

  syslog(LOG_INFO, "GuiRenderer::renderTemplateCard - JSON: %s", jsonPayload.c_str());

  bool parsingSuccessful = reader.parse(jsonPayload.c_str(), root);  // parse process
  if (!parsingSuccessful) {
    std::string error_str = reader.getFormattedErrorMessages();
    syslog(LOG_ERR, "GuiRenderer::renderTemplateCard - Failed to parse JSON: %s", error_str.c_str());
    return;
  }

  std::string templateType;
  templateType = root.get(TEMPLATE_TYPE_TAG, "").asString();
  if (templateType.compare("") == 0)
    return;

  std::string mainTitle;
  mainTitle = root[TITLE_NODE].get(MAIN_TITLE_TAG, "").asString();
  if (templateType.compare("") == 0)
    return;

  // Storing the output in a single buffer so that the display is continuous.
  std::string buffer;
  buffer += RENDER_TEMPLATE_HEADER;
  buffer += "# Focus State         : " + focusStateToString(focusState) + "\n";
  buffer += "# Template Type       : " + templateType + "\n";
  buffer += "# Main Title          : " + mainTitle + "\n";
  buffer += RENDER_FOOTER;
#ifdef ACSDK_EMIT_SENSITIVE_LOGS
  buffer += jsonPayload + "\n";
  buffer += RENDER_FOOTER;
#endif
  ConsolePrinter::simplePrint(buffer);
}

void GuiRenderer::clearTemplateCard() {
  ConsolePrinter::simplePrint(RENDER_TEMPLATE_CLEARED);
}

void GuiRenderer::renderPlayerInfoCard(
    const std::string& jsonPayload,
    TemplateRuntimeObserverInterface::AudioPlayerInfo info,
    avsCommon::avs::FocusState focusState) {
  Json::Value root;
  Json::Reader reader;

  syslog(LOG_INFO, "GuiRenderer::renderPlayerInfoCard - JSON: %s", jsonPayload.c_str());

  bool parsingSuccessful = reader.parse(jsonPayload.c_str(), root);  // parse process
  if (!parsingSuccessful) {
    std::string error_str = reader.getFormattedErrorMessages();
    syslog(LOG_ERR, "GuiRenderer::renderPlayerInfoCard - Failed to parse JSON: %s", error_str.c_str());
    return;
  }

  std::string audioItemId;
  audioItemId = root.get(AUDIO_ITEM_ID_TAG, "").asString();
  if (audioItemId.compare("") == 0)
    return;

  // Storing the output in a single buffer so that the display is continuous.
  std::string buffer;
  buffer += RENDER_PLAYER_INFO_HEADER;
  buffer += "# Focus State         : " + focusStateToString(focusState) + "\n";
  buffer += "# AudioItemId         : " + audioItemId + "\n";
  buffer += "# Audio state         : " + playerActivityToString(info.audioPlayerState) + "\n";
  buffer += "# Offset milliseconds : " + std::to_string(info.offset.count()) + "\n";
  buffer += RENDER_FOOTER;
  buffer += jsonPayload + "\n";
  buffer += RENDER_FOOTER;
  ConsolePrinter::simplePrint(buffer);
}

void GuiRenderer::clearPlayerInfoCard() {
  ConsolePrinter::simplePrint(RENDER_PLAYER_INFO_CLEARED);
}

}  // namespace avsManager
}  // namespace voiceUIFramework
