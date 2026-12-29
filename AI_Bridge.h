#ifndef AI_BRIDGE_H
#define AI_BRIDGE_H

#include <Arduino.h>
#include <WiFi.h>
#include <HTTPClient.h>
#include "Config.h"
#include "NTP_Clock.h"

void addChatMessage(const String &sender, const String &text, bool isIncomingLora, uint8_t viaBit = 0, const String &peerId = "broadcast", uint32_t customMsgId = 0) {
  if (text.length() == 0) return;
  int br = sender.indexOf(" [!");
  String cleanSender = (br > 0) ? sender.substring(0, br) : sender;
  String pId = (peerId.length() > 0) ? peerId : String("broadcast");
  if (isIncomingLora && viaBit > 0) {
    int startIdx = max(0, (int)state.chatHistory.size() - 15);
    for (int i = (int)state.chatHistory.size() - 1; i >= startIdx; i--) {
      ChatMessage &prev = state.chatHistory.at(i);
      if (prev.isIncomingLora && prev.peerId == pId && prev.sender == cleanSender && prev.text == text) {
        prev.viaMask |= viaBit;
        return;
      }
    }
  }
  ChatMessage m;
  m.msgId = customMsgId ? customMsgId : (uint32_t)esp_random();
  m.peerId = pId;
  m.sender = cleanSender;
  m.text = text;
  m.timeStr = getNowTimeHM();
  time_t loc = getActiveLocalTime();
  m.fullDateStr = (loc > 0) ? (formatDateDMY(loc) + " " + formatTimeHMS(loc)) : m.timeStr;
  m.reactions = "";
  m.isIncomingLora = isIncomingLora;
  m.viaMask = viaBit;
  state.chatHistory.push_back(m);
  if (state.chatHistory.size() > 100) state.chatHistory.erase(state.chatHistory.begin());
  state.newChatAlert = true;
  if (isIncomingLora) state.unreadMeshMsg = true;
}

void addChatReaction(uint32_t targetMsgId, const String &emoji) {
  if (targetMsgId == 0 || emoji.length() == 0) return;
  for (auto &m : state.chatHistory) {
    if (m.msgId == targetMsgId) {
      if (m.reactions.indexOf(emoji) < 0) {
        if (m.reactions.length() > 0) m.reactions += " ";
        m.reactions += emoji;
      }
      break;
    }
  }
}

void forwardTextToPcGateway(const String &sender, const String &text, bool speakAloud) {
  if (!cfg.aiGatewayEnabled || WiFi.status() != WL_CONNECTED || !state.hasInternet) return;
  if (speakAloud) { state.voiceListening = true; state.voiceActiveUntil = millis() + 6000; }
  HTTPClient http;
  String url = "http://" + String(cfg.pcHostIp) + ":" + String(cfg.bridgePort) + "/lora_event";
  http.begin(url);
  http.addHeader("Content-Type", "application/json");
  http.setTimeout(1200);
  String cleanTxt = text; cleanTxt.replace("\"", "'");
  String payload = "{\"sender\":\"" + sender + "\",\"text\":\"" + cleanTxt + "\",\"speak\":" + String(speakAloud ? "true" : "false") + "}";
  int code = http.POST(payload);
  state.pcOnline = (code > 0 && code < 400);
  http.end();
}

void triggerJarvisWake() {
  state.voiceListening = true;
  state.voiceActiveUntil = millis() + 8000;
  state.facePhraseRuntime = "Слушаю...";
  state.pendingAiAsk = "WAKE_JARVIS";
  forwardTextToPcGateway("STATION", "WAKE_JARVIS", true);
}

void handleAiBridgeReply(const String &aiName, const String &aiSay) {
  state.lastAiPollMs = millis();
  state.pcOnline = true;
  if (aiName.length() > 0) state.runtimeAiName = aiName.substring(0, 14);
  if (aiSay.length() > 0) {
    addChatMessage(state.runtimeAiName.length() > 0 ? state.runtimeAiName : "AI", aiSay, false);
    state.facePhraseRuntime = aiSay.substring(0, 60);
    state.voiceListening = false;
  }
}
void updateKoboldAiName() {
  static unsigned long lastChkMs = 0;
  if (millis() - lastChkMs < 60000UL && lastChkMs != 0) return;
  lastChkMs = millis();
  if (!cfg.aiGatewayEnabled || WiFi.status() != WL_CONNECTED || !state.hasInternet) { state.runtimeAiName = ""; return; }
  HTTPClient http;
  http.begin("http://" + String(cfg.pcHostIp) + ":" + String(cfg.koboldPort) + "/api/v1/model");
  http.setTimeout(800);
  if (http.GET() == 200) {
    state.pcOnline = true;
    String resp = http.getString();
    int idx = resp.indexOf("\"result\":");
    if (idx >= 0) {
      int q1 = resp.indexOf("\"", idx + 9), q2 = resp.indexOf("\"", q1 + 1);
      if (q1 >= 0 && q2 > q1) {
        String m = resp.substring(q1 + 1, q2);
        int sl = m.lastIndexOf('/'); if (sl >= 0) m = m.substring(sl + 1);
        int dot = m.indexOf('.'); if (dot > 0) m = m.substring(0, dot);
        m.trim();
        if (m.length() > 0) state.runtimeAiName = m.substring(0, 14);
      }
    }
  } else {
    state.pcOnline = false;
    state.runtimeAiName = "";
  }
  http.end();
}

String askKoboldAi(const String &promptText) {
  if (!cfg.aiGatewayEnabled || WiFi.status() != WL_CONNECTED) return "ПК/Wi-Fi недоступен";
  state.voiceListening = true;
  state.voiceActiveUntil = millis() + 8000;

  HTTPClient http;
  String url = "http://" + String(cfg.pcHostIp) + ":" + String(cfg.koboldPort) + "/api/v1/generate";
  http.begin(url);
  http.addHeader("Content-Type", "application/json");
  http.setTimeout(30000);

  String cleanPrompt = promptText; cleanPrompt.replace("\"", "'"); cleanPrompt.replace("\n", " ");
  String payload = "{\"prompt\":\"Пользователь: " + cleanPrompt + "\\nДжарвис (ответь кратко):\",\"max_length\":45,\"temperature\":0.7}";
  int code = http.POST(payload);
  String reply = "";
  if (code == 200) {
    state.pcOnline = true;
    String resp = http.getString();
    int idx = resp.indexOf("\"text\":");
    if (idx >= 0) {
      int q1 = resp.indexOf("\"", idx + 7), q2 = resp.indexOf("\"", q1 + 1);
      if (q1 >= 0 && q2 > q1) { reply = resp.substring(q1 + 1, q2); reply.replace("\\n", " "); reply.trim(); }
    }
  } else {
    state.pcOnline = false;
    reply = "Ошибка KoboldCpp (" + String(code) + ")";
  }
  http.end();
  if (reply.length() > 0) { addChatMessage("AI", reply, false); state.facePhraseRuntime = reply.substring(0, 60); }
  return reply;
}

#endif
