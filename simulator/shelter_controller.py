from __future__ import annotations

from dataclasses import dataclass
from enum import Enum


class State(str, Enum):
    IDLE = "IDLE"
    DEPLOYING = "DEPLOYING"
    DEPLOYED = "DEPLOYED"
    RETRACTING = "RETRACTING"
    FAULT = "FAULT"
    EMERGENCY_STOP = "EMERGENCY_STOP"


@dataclass
class ShelterController:
    motion_timeout_ms: int = 30_000
    state: State = State.IDLE
    fault: str = "NONE"
    now_ms: int = 0
    motion_started_ms: int | None = None
    extended_limit: bool = False
    retracted_limit: bool = True
    local_deploy: bool = False
    fire_alarm: bool = False
    quake_alarm: bool = False
    emergency_stop: bool = False
    motor: str = "STOPPED"

    def status(self) -> str:
        return f"STATE {self.state.value} FAULT {self.fault}"

    def _stop_motor(self) -> None:
        self.motor = "STOPPED"

    def _fault(self, reason: str) -> str:
        self._stop_motor()
        self.fault = reason
        self.state = State.FAULT
        return self.status()

    def deploy(self) -> str:
        if self.state is not State.IDLE:
            return "ERR DEPLOY_NOT_ALLOWED"
        if self.extended_limit and self.retracted_limit:
            return self._fault("LIMIT_CONFLICT")
        if self.extended_limit:
            self.state = State.DEPLOYED
            return self.status()
        self.motor = "EXTEND"
        self.motion_started_ms = self.now_ms
        self.state = State.DEPLOYING
        return "OK DEPLOYING"

    def retract(self) -> str:
        if self.state is not State.DEPLOYED:
            return "ERR RETRACT_NOT_ALLOWED"
        if self.extended_limit and self.retracted_limit:
            return self._fault("LIMIT_CONFLICT")
        self.motor = "RETRACT"
        self.motion_started_ms = self.now_ms
        self.state = State.RETRACTING
        return "OK RETRACTING"

    def stop(self) -> str:
        self._stop_motor()
        self.fault = "ESTOP"
        self.state = State.EMERGENCY_STOP
        return self.status()

    def reset(self) -> str:
        self._stop_motor()
        if self.extended_limit and self.retracted_limit:
            return self._fault("LIMIT_CONFLICT")
        self.fault = "NONE"
        self.state = State.IDLE if self.retracted_limit else State.DEPLOYED
        return self.status()

    def tick(self, elapsed_ms: int) -> str:
        self.now_ms += elapsed_ms
        if self.emergency_stop:
            return self.stop()
        if self.extended_limit and self.retracted_limit:
            return self._fault("LIMIT_CONFLICT")
        if self.state is State.IDLE and (self.local_deploy or self.fire_alarm or self.quake_alarm):
            return self.deploy()
        if self.state is State.DEPLOYING and self.extended_limit:
            self._stop_motor()
            self.state = State.DEPLOYED
            return self.status()
        if self.state is State.RETRACTING and self.retracted_limit:
            self._stop_motor()
            self.state = State.IDLE
            return self.status()
        if self.motion_started_ms is not None and self.state in (State.DEPLOYING, State.RETRACTING):
            if self.now_ms - self.motion_started_ms > self.motion_timeout_ms:
                return self._fault("MOTION_TIMEOUT")
        return self.status()


def main() -> None:
    controller = ShelterController()
    print("智能可伸缩应急避险舱控制器模拟器，输入 help 查看命令。")
    while True:
        try:
            command = input("> ").strip().lower()
        except (EOFError, KeyboardInterrupt):
            print()
            return
        if command in {"quit", "exit"}:
            return
        if command == "help":
            print("deploy retract stop reset extend-limit retract-limit fire quake tick status quit")
        elif command == "deploy":
            print(controller.deploy())
        elif command == "retract":
            print(controller.retract())
        elif command == "stop":
            print(controller.stop())
        elif command == "reset":
            print(controller.reset())
        elif command == "extend-limit":
            controller.retracted_limit = False
            controller.extended_limit = True
            print(controller.tick(0))
        elif command == "retract-limit":
            controller.extended_limit = False
            controller.retracted_limit = True
            print(controller.tick(0))
        elif command == "fire":
            controller.fire_alarm = True
            print(controller.tick(0))
        elif command == "quake":
            controller.quake_alarm = True
            print(controller.tick(0))
        elif command.startswith("tick"):
            parts = command.split()
            print(controller.tick(int(parts[1]) if len(parts) > 1 else 100))
        elif command == "status":
            print(controller.status())
        else:
            print("ERR UNKNOWN_COMMAND")


if __name__ == "__main__":
    main()
