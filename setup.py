"""Настройка QweAI по USB. Требуется pyserial."""
import json
import sys
import time
from getpass import getpass
import serial

secret = getpass("GigaChat AI Studio API key (Enter оставит прежний ключ) > ").strip()
if not secret:
    sys.exit("Нет изменений")
data = {"qwe": 1, "giga": secret}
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
