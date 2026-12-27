#====================================================================================================
#ВАРИАНТ А: PYTHON-МОСТ С МЕТЕОДАННЫМИ (mesh_bridge.py)
#Запуск: python mesh_bridge.py
#Адрес для вашей веб-морды: http://IP_вашего_ПК:8080/api/nodes
#====================================================================================================
import json
import time
from http.server import BaseHTTPRequestHandler, HTTPServer
import meshtastic.tcp_interface

NODE_IP = "192.168.88.20"  # IP вашей платы Heltec с Meshtastic
HTTP_PORT = 8085           # Порт моста на ПК

print(f"Подключаемся к {NODE_IP}...")
iface = meshtastic.tcp_interface.TCPInterface(hostname=NODE_IP)
time.sleep(2)  # Ждём выгрузку NodeDB с платы

class MeshHandler(BaseHTTPRequestHandler):
    def do_GET(self):
        if self.path in ("/json/nodes", "/api/nodes"):
            self.send_response(200)
            self.send_header("Content-Type", "application/json; charset=utf-8")
            self.send_header("Access-Control-Allow-Origin", "*")
            self.end_headers()

            nodes_list = []
            for node_id, info in iface.nodes.items():
                user = info.get("user", {})
                pos = info.get("position", {})

                lat = pos.get("latitude")
                if lat is None and pos.get("latitudeI") is not None:
                    lat = pos.get("latitudeI") / 1e7

                lon = pos.get("longitude")
                if lon is None and pos.get("longitudeI") is not None:
                    lon = pos.get("longitudeI") / 1e7

                # Формат ключей 1-в-1 под importNodeDbFile и /api/nodedb_import в WebPortal.h
                nodes_list.append({
                    "id": node_id,
                    "sn": user.get("shortName", node_id[-4:]),
                    "ln": user.get("longName", ""),
                    "via": "LoRa",
                    "lat": float(lat) if lat is not None else 0.0,
                    "lon": float(lon) if lon is not None else 0.0,
                    "rl": user.get("role", 0),
                    "hw": user.get("hwModel", 0),
                    "pk": user.get("publicKey", "")
                })

            self.wfile.write(json.dumps(nodes_list, ensure_ascii=False, indent=2).encode("utf-8"))
        else:
            self.send_response(404)
            self.end_headers()

    def log_message(self, format, *args):
        pass

print(f"Мост запущен! Для кнопки Wi-Fi NodeDB укажите IP_вашего_ПК:{HTTP_PORT}")
print(f"Для ручного скачивания файла откройте: http://localhost:{HTTP_PORT}/json/nodes")
HTTPServer(("0.0.0.0", HTTP_PORT), MeshHandler).serve_forever()
