import threading
import serial
from fastapi import FastAPI, Header, HTTPException
from pydantic import BaseModel, Field

# ===== 基础配置 =====
SERIAL_PORT = "COM7"
BAUD_RATE = 115200
API_KEY = "b84afaa673946b5386848ddc137a8a46184d9ed1241568fcc4fbdeff670dd2ff"  # 务必改成自己的密钥

app = FastAPI(title="STM32 Servo Bridge")
ser_lock = threading.Lock()
ser = serial.Serial(SERIAL_PORT, BAUD_RATE, timeout=0.5)


def crc8_rm(data: bytes) -> int:
    """与 CRCs.c 完全一致的 RoboMaster CRC8 算法"""
    crc = 0xFF
    for b in data:
        crc ^= b
        for _ in range(8):
            crc = ((crc >> 1) ^ 0x8C) if (crc & 1) else (crc >> 1)
    return crc


class ServoReq(BaseModel):
    angle: int = Field(..., ge=0, le=180, description="目标角度，范围 0 到 180")


@app.post("/servo")
def set_servo(req: ServoReq, x_api_key: str = Header(default="")):
    if x_api_key != API_KEY:
        raise HTTPException(status_code=401, detail="Invalid API Key")

    payload = bytes([0xA5, req.angle])
    frame = payload + bytes([crc8_rm(payload)])

    with ser_lock:
        ser.reset_input_buffer()
        ser.write(frame)
        reply = ser.readline().decode("utf-8", errors="ignore").strip()

    return {
        "ok": True,
        "sent_hex": frame.hex(" ").upper(),
        "angle": req.angle,
        "mcu_reply": reply or "no_reply",
    }