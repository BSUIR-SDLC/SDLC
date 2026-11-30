import asyncio
import unittest
from src.emulator import CLIConfig, DeviceEmulator


class TestDeviceEmulatorStaticModel(unittest.TestCase):
    def setUp(self) -> None:
        self.emulator = DeviceEmulator(CLIConfig(device_id="test-08", interval_sec=5, token="tok123"))

    def test_telemetry_payload_types(self) -> None:
        payload = self.emulator.build_telemetry()
        self.assertEqual(payload.device_id, "test-08")
        self.assertIsInstance(payload.temperature, float)
        self.assertIsInstance(payload.motion, bool)
        self.assertEqual(payload.status, "ONLINE")

    def test_command_controller_auth_and_mutation(self) -> None:
        code_unauth, _ = asyncio.run(
            self.emulator.controller.handle_post_command({}, {"command": "SET_STATE"})
        )
        self.assertEqual(code_unauth, 401)

        code_ok, resp = asyncio.run(
            self.emulator.controller.handle_post_command(
                {"Authorization": "Bearer tok123"},
                {
                    "command": "SET_STATE",
                    "params": {"interval_sec": 2, "mode": "ALERT", "target_temp_offset": 15.0, "forced_motion": True},
                },
            )
        )
        self.assertEqual(code_ok, 200)
        self.assertEqual(resp["state"]["interval_sec"], 2)
        payload = self.emulator.build_telemetry()
        self.assertEqual(payload.status, "ALERT")
        self.assertTrue(payload.motion)
        self.assertGreater(payload.temperature, 35.0)


if __name__ == "__main__":
    unittest.main()
