import unittest

from simulator.shelter_controller import ShelterController, State


class ShelterControllerTest(unittest.TestCase):
    def test_deploy_stops_at_extended_limit(self):
        controller = ShelterController()

        self.assertEqual(controller.deploy(), "OK DEPLOYING")
        self.assertEqual(controller.motor, "EXTEND")

        controller.retracted_limit = False
        controller.extended_limit = True
        controller.tick(20)

        self.assertEqual(controller.state, State.DEPLOYED)
        self.assertEqual(controller.motor, "STOPPED")

    def test_retract_stops_at_retracted_limit(self):
        controller = ShelterController(state=State.DEPLOYED, retracted_limit=False)

        self.assertEqual(controller.retract(), "OK RETRACTING")
        controller.retracted_limit = True
        controller.tick(20)

        self.assertEqual(controller.state, State.IDLE)
        self.assertEqual(controller.motor, "STOPPED")

    def test_emergency_stop_has_priority(self):
        controller = ShelterController()
        controller.deploy()

        self.assertEqual(controller.stop(), "STATE EMERGENCY_STOP FAULT ESTOP")
        self.assertEqual(controller.motor, "STOPPED")
        self.assertEqual(controller.reset(), "STATE IDLE FAULT NONE")

    def test_limit_conflict_enters_fault(self):
        controller = ShelterController(extended_limit=True, retracted_limit=True)

        self.assertIn("LIMIT_CONFLICT", controller.tick(0))
        self.assertEqual(controller.state, State.FAULT)
        self.assertEqual(controller.motor, "STOPPED")

    def test_motion_timeout_enters_fault(self):
        controller = ShelterController(motion_timeout_ms=100)
        controller.deploy()

        controller.tick(101)

        self.assertEqual(controller.state, State.FAULT)
        self.assertEqual(controller.fault, "MOTION_TIMEOUT")

    def test_sensor_can_trigger_deployment(self):
        controller = ShelterController(fire_alarm=True)

        controller.tick(0)

        self.assertEqual(controller.state, State.DEPLOYING)
        self.assertEqual(controller.motor, "EXTEND")


if __name__ == "__main__":
    unittest.main()
