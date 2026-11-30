import argparse
import asyncio
import json
import random
import time
from abc import ABC, abstractmethod
from dataclasses import dataclass, asdict
from typing import Any, Dict, Optional, Tuple


@dataclass
class CLIConfig:
    device_id: str = "sensor-nord-08"
    interval_sec: int = 5
    host: str = "127.0.0.1"
    port: int = 8080
    token: str = "secret-token-08"


@dataclass
class TelemetryPayload:
    device_id: str
    timestamp: int
    temperature: float
    motion: bool
    status: str

    def to_json(self) -> str:
        return json.dumps(asdict(self), ensure_ascii=False)


class SensorBase(ABC):
    def __init__(self, device_id: str) -> None:
        self._device_id: str = device_id
        self._status: str = "ONLINE"

    def get_device_id(self) -> str:
        return self._device_id

    @abstractmethod
    def read_value(self) -> Any:
        pass


class TemperatureSensor(SensorBase):
    def __init__(self, device_id: str, base_temp: float = 22.0) -> None:
        super().__init__(device_id)
        self.__base_temp: float = base_temp
        self.__temp_offset: float = 0.0

    def set_offset(self, offset: float) -> None:
        self.__temp_offset = float(offset)

    def read_value(self) -> float:
        noise = random.uniform(-0.8, 0.8)
        return round(self.__base_temp + self.__temp_offset + noise, 2)


class MotionSensor(SensorBase):
    def __init__(self, device_id: str, prob: float = 0.25) -> None:
        super().__init__(device_id)
        self.__probability: float = prob
        self.__forced_motion: Optional[bool] = None

    def set_forced(self, state: Optional[bool]) -> None:
        self.__forced_motion = state

    def read_value(self) -> bool:
        if self.__forced_motion is not None:
            return self.__forced_motion
        return random.random() < self.__probability


class DeviceState:
    def __init__(self, interval: int = 5) -> None:
        self.__interval_sec: int = max(1, min(60, interval))
        self.__mode: str = "NORMAL"
        self.__lock = asyncio.Lock()

    def get_interval(self) -> int:
        return self.__interval_sec

    async def update_state(
        self,
        interval: Optional[int] = None,
        mode: Optional[str] = None,
    ) -> None:
        async with self.__lock:
            if interval is not None:
                if not (1 <= int(interval) <= 60):
                    raise ValueError("interval_sec must be between 1 and 60")
                self.__interval_sec = int(interval)
            if mode is not None:
                if mode not in ("NORMAL", "ALERT"):
                    raise ValueError("mode must be NORMAL or ALERT")
                self.__mode = mode

    def get_snapshot(self) -> Dict[str, Any]:
        return {
            "interval_sec": self.__interval_sec,
            "mode": self.__mode,
        }


class AuthMiddleware:
    def __init__(self, token: str) -> None:
        self.__expected_token: str = token

    def validate_bearer(self, auth_header: Optional[str]) -> bool:
        if not auth_header or not auth_header.startswith("Bearer "):
            return False
        provided = auth_header.split(" ", 1)[1].strip()
        return provided == self.__expected_token


class CommandController:
    def __init__(
        self,
        state: DeviceState,
        auth: AuthMiddleware,
        temp_sensor: TemperatureSensor,
        motion_sensor: MotionSensor,
    ) -> None:
        self.__state = state
        self.__auth = auth
        self.__temp_sensor = temp_sensor
        self.__motion_sensor = motion_sensor

    async def handle_post_command(
        self, headers: Dict[str, str], body: Dict[str, Any]
    ) -> Tuple[int, Dict[str, Any]]:
        auth_header = headers.get("Authorization") or headers.get("authorization")
        if not self.__auth.validate_bearer(auth_header):
            return 401, {"error": "Unauthorized"}

        if body.get("command") != "SET_STATE":
            return 400, {"error": "Unsupported command"}

        params = body.get("params", {})
        try:
            await self.__state.update_state(
                interval=params.get("interval_sec"),
                mode=params.get("mode"),
            )
            if "target_temp_offset" in params:
                self.__temp_sensor.set_offset(params["target_temp_offset"])
            if "forced_motion" in params:
                self.__motion_sensor.set_forced(params["forced_motion"])
        except (ValueError, TypeError) as exc:
            return 400, {"error": str(exc)}

        return 200, {"status": "UPDATED", "state": self.__state.get_snapshot()}


class DeviceEmulator:
    def __init__(self, config: CLIConfig) -> None:
        self.__config = config
        self.__running = False
        self.state = DeviceState(config.interval_sec)
        self.temp_sensor = TemperatureSensor(config.device_id)
        self.motion_sensor = MotionSensor(config.device_id)
        self.auth = AuthMiddleware(config.token)
        self.controller = CommandController(
            self.state, self.auth, self.temp_sensor, self.motion_sensor
        )

    def build_telemetry(self) -> TelemetryPayload:
        snapshot = self.state.get_snapshot()
        status = "ALERT" if snapshot["mode"] == "ALERT" else "ONLINE"
        return TelemetryPayload(
            device_id=self.__config.device_id,
            timestamp=int(time.time()),
            temperature=self.temp_sensor.read_value(),
            motion=bool(self.motion_sensor.read_value()),
            status=status,
        )

    async def _handle_http_client(
        self, reader: asyncio.StreamReader, writer: asyncio.StreamWriter
    ) -> None:
        try:
            raw = await reader.read(4096)
            if not raw:
                return
            text = raw.decode("utf-8", errors="replace")
            head, _, body_str = text.partition("\r\n\r\n")
            lines = head.split("\r\n")
            request_line = lines[0].split()
            if len(request_line) < 2:
                return
            method, path = request_line[0], request_line[1]
            headers: Dict[str, str] = {}
            for line in lines[1:]:
                if ":" in line:
                    k, v = line.split(":", 1)
                    headers[k.strip()] = v.strip()

            if method == "POST" and path == "/command":
                payload = json.loads(body_str) if body_str.strip() else {}
                code, resp_obj = await self.controller.handle_post_command(headers, payload)
            else:
                code, resp_obj = 404, {"error": "Not Found"}

            resp_bytes = json.dumps(resp_obj, ensure_ascii=False).encode("utf-8")
            status_text = {200: "OK", 400: "Bad Request", 401: "Unauthorized", 404: "Not Found"}.get(code, "OK")
            response = (
                f"HTTP/1.1 {code} {status_text}\r\n"
                f"Content-Type: application/json\r\n"
                f"Content-Length: {len(resp_bytes)}\r\n\r\n"
            ).encode("utf-8") + resp_bytes
            writer.write(response)
            await writer.drain()
        finally:
            writer.close()
            await writer.wait_closed()

    async def _telemetry_loop(self) -> None:
        while self.__running:
            payload = self.build_telemetry()
            print(f"[TELEMETRY] {payload.to_json()}", flush=True)
            await asyncio.sleep(self.state.get_interval())

    async def start(self) -> None:
        self.__running = True
        server = await asyncio.start_server(
            self._handle_http_client, self.__config.host, self.__config.port
        )
        async with server:
            await self._telemetry_loop()

    def stop(self) -> None:
        self.__running = False


def parse_args() -> CLIConfig:
    parser = argparse.ArgumentParser(description="IoT Device Emulator (Variant 8)")
    parser.add_argument("--device-id", default="sensor-nord-08")
    parser.add_argument("--interval", type=int, default=5)
    parser.add_argument("--port", type=int, default=8080)
    parser.add_argument("--token", default="secret-token-08")
    args = parser.parse_args()
    return CLIConfig(
        device_id=args.device_id,
        interval_sec=args.interval,
        port=args.port,
        token=args.token,
    )


if __name__ == "__main__":
    cfg = parse_args()
    emulator = DeviceEmulator(cfg)
    try:
        asyncio.run(emulator.start())
    except KeyboardInterrupt:
        emulator.stop()
