import time
import json
import urllib.request
import urllib.parse

CLOCK_IP = "192.168.88.10"
CLOCK_URL = f"http://{CLOCK_IP}"
KOBOLD_URL = "http://localhost:5001/v1/chat/completions"
AI_NAME = "Джарвис"

SYSTEM_PROMPT = (
    "Ты — Джарвис (J.A.R.V.I.S.), бортовой ИИ умных часов на базе ESP32 в городе Златоуст. "
    "Отвечай строго на русском языке, вежливо и с лёгкой британской иронией. "
    "КРИТИЧЕСКИ ВАЖНО: отвечай максимально кратко — 1–2 предложения (до 170 символов), "
    "без смайликов, списков и Markdown-разметки (*, #), так как ответ идёт на экран часов и в радиоэфир LoRa."
)

def get_clock_context():
    try:
        req = urllib.request.Request(f"{CLOCK_URL}/api/state", method="GET")
        with urllib.request.urlopen(req, timeout=3) as resp:
            s = json.loads(resp.read().decode("utf-8"))
            nodes = ", ".join([f"{n.get('alias') or n.get('name')}: {n.get('th')}" for n in s.get("nodes", []) if n.get("th")])
            return f" Данные часов: Дом {s.get('homeStr')}, Улица {s.get('netStr')}, Питание {s.get('pwrStr')}. Узлы: {nodes}."
    except Exception:
        return ""

def ask_kobold(user_text):
    ctx = get_clock_context()
    payload = {
        "messages": [
            {"role": "system", "content": SYSTEM_PROMPT + ctx},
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

def post_to_clock(say_text=""):
    data = {"ai_name": AI_NAME}
    if say_text:
        data["ai_say"] = say_text[:200]
    encoded = urllib.parse.urlencode(data).encode("utf-8")
    req = urllib.request.Request(f"{CLOCK_URL}/api/ai_reply", data=encoded, method="POST")
    with urllib.request.urlopen(req, timeout=5) as resp:
        return resp.read().decode("utf-8", errors="ignore")

def poll_clock():
    req = urllib.request.Request(f"{CLOCK_URL}/api/ai_poll", method="GET")
    with urllib.request.urlopen(req, timeout=5) as resp:
        raw = resp.read().decode("utf-8", errors="ignore").strip()
        if raw.startswith("{"):
            return json.loads(raw)
        return {"ask": raw}

def main():
    print(f"Подключение по Wi-Fi к часам {CLOCK_IP}...")
    last_ping = 0
    while True:
        try:
            if time.time() - last_ping >= 15:
                post_to_clock()
                last_ping = time.time()

            res = poll_clock()
                      q = res.get("ai_ask", res.get("ask", "")).strip()
            if q:
                print(f"\n[Запрос от часов {CLOCK_IP}]: {q}")
                if q == "WAKE_JARVIS":
                    ans = "Слушаю вас, сэр. Все системы в штатном режиме."
                else:
                    ans = ask_kobold(q)
                print(f"[Джарвис]: {ans}")
                post_to_clock(ans)
                last_ping = time.time()

        except Exception as e:
            print(f"[Ожидание связи с {CLOCK_IP}]: {e}")
            time.sleep(3)
        time.sleep(1.5)

if __name__ == "__main__":
    main()
