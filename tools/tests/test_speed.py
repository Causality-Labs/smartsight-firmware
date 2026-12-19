import struct

import mount_spec as spec
import ss_protocol as proto
from helpers import at_position, travel_timeout
from test_malformed import malformed_variants
from testbase import HomedTestCase, motion

FAST_SPEED_PAYLOAD = struct.pack(
    "<ii",
    proto.deg_to_cdeg(spec.STEP_LIMIT_DEG),
    proto.deg_to_cdeg(spec.STEP_LIMIT_DEG),
)

INVALID_STEPS = [
    (0.0, 0.0),
    (-1.0, -1.0),
    (1.0, 0.0),
    (0.0, 1.0),
    (spec.STEP_LIMIT_DEG + 0.01, spec.STEP_LIMIT_DEG + 0.01),
    (1.0, spec.STEP_LIMIT_DEG + 0.01),
]


def step_to_speed(step_deg):
    return step_deg * 1000.0 / spec.STEP_PERIOD_MS


def average_speed(history, axis, start_deg, target_deg):
    values = [getattr(t, axis) for t in history]

    first_moved = next(i for i, v in enumerate(values) if v != start_deg)
    arrived = next(i for i, v in enumerate(values) if v == target_deg)
    started = history[max(first_moved - 1, 0)]

    duration_s = (history[arrived].timestamp_ms - started.timestamp_ms) / 1000.0
    return abs(target_deg - start_deg) / duration_s


@motion
class SpeedTests(HomedTestCase):
    def assertSpeedNear(self, measured, expected):
        self.assertLessEqual(measured, expected * 1.05)
        self.assertGreaterEqual(measured, expected * 0.7)

    def move_pan_and_measure(self, expected_speed):
        target = spec.PAN_MIN_DEG
        distance = spec.PAN_HOME_DEG - target

        self.link.clear_history()
        self.link.send_move(target, spec.TILT_HOME_DEG)
        self.wait(at_position(target, spec.TILT_HOME_DEG),
                  travel_timeout(distance, speed_deg_s=expected_speed))

        return average_speed(self.link.history(), "pan_deg", spec.PAN_HOME_DEG, target)

    def test_speed_command_sets_rate(self):
        for step in [0.5, 1.0, spec.STEP_LIMIT_DEG]:
            with self.subTest(step=step):
                self.reset_speed()
                self.rehome()

                self.link.send_speed(step, step)
                measured = self.move_pan_and_measure(step_to_speed(step))

                self.assertSpeedNear(measured, step_to_speed(step))

    def test_axes_have_independent_speeds(self):
        pan_step = 1.0
        tilt_step = 0.5
        target = (spec.PAN_MIN_DEG, spec.TILT_MIN_DEG)

        self.link.send_speed(pan_step, tilt_step)
        self.link.clear_history()
        self.link.send_move(*target)
        self.wait(at_position(*target),
                  travel_timeout(spec.PAN_HOME_DEG - target[0],
                                 speed_deg_s=step_to_speed(pan_step)))
        history = self.link.history()

        pan_speed = average_speed(history, "pan_deg", spec.PAN_HOME_DEG, target[0])
        tilt_speed = average_speed(history, "tilt_deg", spec.TILT_HOME_DEG, target[1])

        self.assertSpeedNear(pan_speed, step_to_speed(pan_step))
        self.assertSpeedNear(tilt_speed, step_to_speed(tilt_step))

    def test_invalid_speed_keeps_previous_speed(self):
        valid_step = 1.0

        for pan_step, tilt_step in INVALID_STEPS:
            with self.subTest(pan_step=pan_step, tilt_step=tilt_step):
                self.reset_speed()
                self.rehome()

                self.link.send_speed(valid_step, valid_step)
                self.link.send_speed(pan_step, tilt_step)
                measured = self.move_pan_and_measure(step_to_speed(valid_step))

                self.assertSpeedNear(measured, step_to_speed(valid_step))

    def test_speed_change_applies_mid_move(self):
        slow_step = 0.5
        fast_step = spec.STEP_LIMIT_DEG
        target = spec.PAN_MIN_DEG
        switch_at = 75.0

        self.link.send_speed(slow_step, slow_step)
        self.link.clear_history()
        self.link.send_move(target, spec.TILT_HOME_DEG)
        self.wait(lambda t: t.pan_deg <= switch_at,
                  travel_timeout(spec.PAN_HOME_DEG - switch_at,
                                 speed_deg_s=step_to_speed(slow_step)))

        switched = self.link.latest
        self.link.send_speed(fast_step, fast_step)
        self.wait(at_position(target, spec.TILT_HOME_DEG),
                  travel_timeout(switched.pan_deg - target,
                                 speed_deg_s=step_to_speed(fast_step)))

        after_switch = [t for t in self.link.history()
                        if t.timestamp_ms >= switched.timestamp_ms]
        measured = average_speed(after_switch, "pan_deg", switched.pan_deg, target)

        self.assertSpeedNear(measured, step_to_speed(fast_step))

    def test_speed_set_while_disabled_applies_after_enable(self):
        step = 1.0

        self.disable_and_wait()
        self.link.send_speed(step, step)
        self.enable_and_wait()

        measured = self.move_pan_and_measure(step_to_speed(step))

        self.assertSpeedNear(measured, step_to_speed(step))

    def test_malformed_speed_is_ignored(self):
        for _label, data in malformed_variants(proto.OP_SPEED, FAST_SPEED_PAYLOAD):
            self.link.send_raw(data)

        measured = self.move_pan_and_measure(spec.MAX_SPEED_DEG_S)

        self.assertSpeedNear(measured, spec.MAX_SPEED_DEG_S)
