import time
import json
import urllib.request
import meshtastic
import meshtastic.tcp_interface
from pubsub import pub

NODE_IP = "192.168.88.20"
KOBOLD_URL = "http://localhost:5001/v1/chat/completions"

SYSTEM_PROMPT = (
    "Ты — Д.Ж.А.Р.В.И.С., ИИ-помощник сэра. Стиль: вежливый, спокойный, слегка ироничный британский дворецкий. "
    "Отвечай строго по-русски, ОЧЕНЬ КРАТКО (максимум 1-2 коротких предложения, до 180 символов), "
    "без Markdown-разметки и смайликов, так как ответ идёт по радиосвязи LoRa."
)

telemetry_data = {}

def ask_kobold(prompt_text, context_text):
    payload = {
        "messages": [
            {"role": "system", "content": SYSTEM_PROMPT + context_text},
            {"role": "user", "content": prompt_text}
        ],
        "max_tokens": 90,
        "temperature": 0.55
    }
    req = urllib.request.Request(
        KOBOLD_URL,
        data=json.dumps(payload).encode("utf-8"),
        headers={"Content-Type": "application/json"}
    )
    with urllib.request.urlopen(req, timeout=60) as resp:
        result = json.loads(resp.read().decode("utf-8"))
        reply = result["choices"][0]["message"]["content"].strip()
        if "</think>" in reply:
            reply = reply.split("</think>")[-1].strip()
        return reply.replace("\n", " ")

def on_receive(packet, interface):
    try:
        sender = packet.get("fromId", "Unknown")
        decoded = packet.get("decoded", {})
        portnum = decoded.get("portnum")

        if portnum == "TELEMETRY_APP":
            tel = decoded.get("telemetry", {})
            env = tel.get("environmentMetrics", {})
            dev = tel.get("deviceMetrics", {})
            info = []
            if "temperature" in env:
                info.append(f"температура {env['temperature']:.1f}°C")
            if "relativeHumidity" in env:
                info.append(f"влажность {env['relativeHumidity']:.0f}%")
            if "barometricPressure" in env:
                info.append(f"давление {env['barometricPressure']:.0f} гПа")
            if "batteryLevel" in dev:
                info.append(f"заряд {dev['batteryLevel']}%")
            if info:
                telemetry_data[sender] = ", ".join(info)
                print(f"[Телеметрия от {sender}]: {telemetry_data[sender]}")

        elif portnum == "TEXT_MESSAGE_APP":
            text = decoded.get("text", "").strip()
            to_id = packet.get("toId")
            my_id = interface.getMyNodeInfo().get("user", {}).get("id")

            if to_id == my_id or "джарвис" in text.lower():
                print(f"\n[Запрос от {sender}]: {text}")
                meteo_context = (
                    f" Текущие данные с датчиков сети: {telemetry_data}."
                    if telemetry_data else " Данных с датчиков метеостанции пока не поступало."
                )
                reply = ask_kobold(text, meteo_context)
                print(f"[Ответ Джарвиса]: {reply}")

                dest = sender if to_id == my_id else "^all"
                for i in range(0, len(reply), 200):
                    interface.sendText(reply[i:i+200], destinationId=dest)
                    time.sleep(1.5)
    except Exception as e:
        print(f"[Ошибка обработки]: {e}")

print(f"Подключение по Wi-Fi (TCP) к ноде Meshtastic {NODE_IP}...")
pub.subscribe(on_receive, "meshtastic.receive")
iface = meshtastic.tcp_interface.TCPInterface(hostname=NODE_IP)
print("Связь установлена! Д.Ж.А.Р.В.И.С. вышел в радиоэфир по Wi-Fi...")

try:
    while True:
        time.sleep(1)
except KeyboardInterrupt:
    iface.close()
