import time
import json
import serial
import urllib.request

COM_PORT = "COM4"       # Укажи свой COM-порт платы Heltec V4
BAUD_RATE = 115200
KOBOLD_URL = "http://localhost:5001/v1/chat/completions"
AI_NAME = "Джарвис"

SYSTEM_PROMPT = (
    "Ты — Джарвис (J.A.R.V.I.S.), бортовой ИИ умных часов на базе ESP32 в городе Златоуст. "
    "Отвечай строго на русском языке, вежливо и с лёгкой британской иронией. "
    "КРИТИЧЕСКИ ВАЖНО: отвечай максимально кратко — 1–2 предложения (до 170 символов), "
    "без смайликов, списков и Markdown-разметки (*, #), так как ответ идёт на экран часов и в радиоэфир LoRa."
)

def ask_kobold(user_text):
    payload = {
        "messages": [
            {"role": "system", "content": SYSTEM_PROMPT},
            {"role": "user", "content": user_text}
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
        data = json.loads(resp.read().decode("utf-8"))
        reply = data["choices"][0]["message"]["content"].strip()
        if "</think>" in reply:
            reply = reply.split("</think>")[-1].strip()
        return reply.replace("\n", " ")

def send_to_esp(ser, text=""):
    pkt = {"ai_name": AI_NAME}
    if text:
        pkt["ai_say"] = text[:200]
    ser.write((json.dumps(pkt, ensure_ascii=False) + "\n").encode("utf-8"))

def main():
    print(f"Подключение к часам на {COM_PORT}...")
    ser = serial.Serial(COM_PORT, BAUD_RATE, timeout=0.5)
    time.sleep(2)
    send_to_esp(ser)
    print("Мост Джарвис <-> KoboldCPP запущен!")
    last_ping = time.time()

    try:
        while True:
            if time.time() - last_ping >= 15:
                send_to_esp(ser)
                last_ping = time.time()

            raw = ser.readline().decode("utf-8", errors="ignore").strip()
            if not raw:
                continue

            if raw.startswith("{") and "ai_ask" in raw:
                try:
                    msg = json.loads(raw)
                    q = msg.get("ai_ask", "").strip()
                    if q:
                        print(f"\n[Запрос от часов]: {q}")
                        ans = ask_kobold(q)
                        print(f"[Джарвис]: {ans}")
                        send_to_esp(ser, ans)
                except Exception as e:
                    print(f"[Ошибка обработки запроса]: {e}")
            else:
                print(f"[ESP]: {raw}")
    except KeyboardInterrupt:
        print("\nОстановка моста...")
    finally:
        ser.close()

if __name__ == "__main__":
    main()
