"""Настройка QweAI по USB. Требуется pyserial."""
import json
import sys
import time
from getpass import getpass
import serial

data = {"qwe": 1}
print("Enter сохраняет прежнее значение. Используйте ключ GigaChat из AI Studio.")
for name, label in [("giga", "GigaPlatform AI Studio API key"),
                    ("city", "Город"), ("coords", "Координаты, например 55.75,37.62")]:
    value = (getpass if name == "giga" else input)(label + " > ").strip()
    if value:
        if name == "coords":
            lat, lon = map(float, value.split(","))
            if not (-90 <= lat <= 90 and -180 <= lon <= 180):
                sys.exit("Проверьте координаты")
            value = f"{lat},{lon}"
        data[name] = value
if len(data) == 1:
    sys.exit("Нет изменений")
with serial.Serial(sys.argv[1] if len(sys.argv)>1 else "/dev/ttyACM0",115200,timeout=1) as dev:
    dev.dtr = dev.rts = False
    time.sleep(3)
    dev.write((json.dumps(data)+"\n").encode())
    for _ in range(50):
        if b"QWE_SAVED" in dev.readline():
            print("Настройки приняты. QweAI перезапускается.")
            break
    else:
        sys.exit("Нет подтверждения от QweAI")
