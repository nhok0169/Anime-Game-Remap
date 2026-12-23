"""The scheduler's rules, on a fake clock (no game, no files, no waiting). Run from Tools/GameView:

    py -3 -m unittest discover -s tests -v
"""

import os
import sys
import unittest

sys.path.insert(0, os.path.dirname(os.path.dirname(os.path.abspath(__file__))))

from GameView.game import GameViewError  # noqa: E402
from GameView.scheduler import DEFAULTS, TOP, Scheduler, checkSettings  # noqa: E402

T1 = DEFAULTS["sliceSeconds"]
T2 = DEFAULTS["estimateSeconds"]
B = DEFAULTS["toleranceSeconds"]
BOOST = DEFAULTS["boostSeconds"]
IDLE = DEFAULTS["idleSeconds"]


class Sim:
    """Agents that poll while they wait and work while they hold, one second at a time."""

    def __init__(self):
        self.s = Scheduler({}, checkSettings(None), 0.0, lambda: self.busy)
        self.busy = False
        self.waiting = []
        self.idle = set()
        self.ran = {}      # {agent: seconds held}
        self.order = []    # agents in the order they were given the machine

    def add(self, agent, priority=16, estimate=None):
        task = self.s.register(agent, "GIMI", priority, estimate)
        self.waiting.append(task["id"])
        self.poll()
        return task["id"]

    def poll(self):
        for taskId in list(self.waiting):
            if taskId in self.s.state["tasks"]:
                self.s.poll(taskId)
        turn = self.s.state["turn"]
        if turn and turn.get("seenBySim") is None:
            turn["seenBySim"] = True
            self.order.append(self.s.holder()["agent"])

    def run(self, seconds, each=None):
        for _ in range(int(seconds)):
            self.s.now += 1
            self.poll()
            holder = self.s.holder()
            if holder:
                self.ran[holder["agent"]] = self.ran.get(holder["agent"], 0) + 1
                if holder["id"] not in self.idle:
                    self.s.touch(holder["id"])
            if each:
                each()

    @property
    def who(self):
        holder = self.s.holder()
        return holder["agent"] if holder else None


class TestQueues(unittest.TestCase):
    def test_the_highest_priority_goes_first_and_a_level_is_fifo(self):
        sim = Sim()
        sim.add("first")
        for agent, priority in (("low", 3), ("a", 16), ("b", 16), ("high", 20)):
            sim.add(agent, priority)
        for _ in range(4):
            sim.s.giveUp(sim.s.holder()["id"], done=True)
            sim.poll()
        self.assertEqual(sim.order, ["first", "high", "a", "b", "low"])

    def test_priorities_are_0_to_31(self):
        for priority in (-1, 32):
            with self.assertRaises(GameViewError):
                Sim().add("a", priority)

    def test_a_higher_arrival_does_not_interrupt_a_slice(self):
        sim = Sim()
        sim.add("a")
        sim.run(10)
        sim.add("b", TOP)
        sim.run(T1 - 11)
        self.assertEqual(sim.who, "a")
        sim.run(1)
        self.assertEqual(sim.who, "b")

    def test_only_an_agent_that_is_asking_is_given_the_machine(self):
        sim = Sim()
        a = sim.add("a")
        away = sim.add("away")
        sim.add("here")
        sim.waiting.remove(away)
        sim.run(60)
        sim.s.giveUp(a, done=True)
        sim.poll()
        self.assertEqual(sim.who, "here")

    def test_nobody_starts_while_a_command_is_still_running(self):
        sim = Sim()
        a = sim.add("a")
        sim.add("b")
        sim.busy = True
        sim.s.giveUp(a, done=True)
        sim.run(5)
        self.assertIsNone(sim.who)
        sim.busy = False
        sim.run(1)
        self.assertEqual(sim.who, "b")


class TestCuts(unittest.TestCase):
    def test_round_robin_at_t1(self):
        sim = Sim()
        sim.add("a")
        sim.add("b")
        sim.run(4 * T1)
        self.assertEqual(sim.order[:4], ["a", "b", "a", "b"])
        self.assertEqual(sim.ran["a"], sim.ran["b"])

    def test_alone_the_turn_is_renewed_at_the_same_level(self):
        sim = Sim()
        a = sim.add("a")
        sim.run(5 * T1 + 30)
        self.assertEqual((sim.who, sim.order), ("a", ["a"]))
        self.assertEqual(sim.s.level(sim.s.task(a)), 16)

    def test_a_cut_costs_a_level_and_giving_up_does_not(self):
        sim = Sim()
        a = sim.add("a")
        sim.add("b")
        sim.run(T1)
        self.assertEqual(sim.who, "b")
        self.assertEqual(sim.s.level(sim.s.task(a)), 15)
        b = sim.s.holder()["id"]
        sim.run(30)
        sim.s.giveUp(b)
        self.assertEqual(sim.s.level(sim.s.task(b)), 16)

    def test_an_idle_turn_goes_to_whoever_waits(self):
        sim = Sim()
        a = sim.add("a")
        sim.idle.add(a)
        sim.run(IDLE + 60)
        self.assertEqual(sim.who, "a")  # nobody waits: it costs nobody anything
        sim.s.touch(a)
        sim.add("b")
        sim.run(IDLE - 1)
        self.assertEqual(sim.who, "a")
        sim.run(1)
        self.assertEqual(sim.who, "b")
        self.assertEqual(sim.s.level(sim.s.task(a)), 16)

    def test_a_long_command_is_not_idleness(self):
        sim = Sim()
        a = sim.add("a")
        sim.add("b")
        sim.idle.add(a)
        sim.busy = True
        sim.run(IDLE + 60)
        self.assertEqual(sim.who, "a")


class TestEstimates(unittest.TestCase):
    def test_an_estimated_task_runs_past_t1_and_is_cut_at_t2_plus_b(self):
        sim = Sim()
        sim.add("a", estimate=T2)
        sim.add("b")
        sim.run(T2 + B - 1)
        self.assertEqual(sim.who, "a")
        sim.run(1)
        self.assertEqual(sim.who, "b")

    def test_the_estimate_may_not_exceed_t2(self):
        with self.assertRaises(GameViewError):
            Sim().add("a", estimate=T2 + 1)

    def test_t2_must_exceed_a_times_t1(self):
        for bad in ({"estimateSeconds": 2 * T1}, {"estimateRatio": 1.0}, {"typo": 1}):
            with self.assertRaises(GameViewError):
                checkSettings(bad)

    def test_after_the_cut_it_is_a_normal_task_and_the_agent_may_not_estimate_again(self):
        sim = Sim()
        a = sim.add("a", estimate=T2)
        sim.add("b")
        sim.run(T2 + B)
        self.assertEqual(sim.s.level(sim.s.task(a)), 14)  # it used two slices and more
        sim.run(2 * T1)            # so b (16, then 15, then 14) goes twice before it
        self.assertEqual(sim.who, "a")
        sim.run(T1)
        self.assertEqual(sim.who, "b")
        sim.s.giveUp(a, done=True)
        with self.assertRaises(GameViewError):
            sim.s.register("a", "GIMI", estimate=60)

    def test_yielding_does_not_refill_the_estimate(self):
        sim = Sim()
        a = sim.add("a", estimate=T2)
        sim.run(T2)
        sim.add("b")
        sim.s.giveUp(a)
        sim.poll()
        self.assertEqual(sim.who, "b")
        sim.s.giveUp(sim.s.holder()["id"])
        sim.poll()
        self.assertEqual(sim.who, "a")
        sim.run(B)
        self.assertEqual(sim.who, "b")

    def test_an_honest_estimate_after_a_used_slice_is_no_overrun(self):
        sim = Sim()
        a = sim.add("a", priority=20)
        sim.add("low", priority=5)
        sim.run(T1 - 60)
        sim.s.giveUp(a, done=True)
        a = sim.add("a", priority=20, estimate=T2)
        sim.run(T2)
        sim.s.giveUp(a, done=True)
        sim.s.register("a", "GIMI", estimate=60)  # still allowed


class TestSplitting(unittest.TestCase):
    """One job cut into many small tasks must gain nothing over the same job as one task."""

    def _splitter(self, sim, agent, priority, size):
        """Closes its task after ``size`` seconds of it and at once registers the next."""
        def step():
            holder = sim.s.holder()
            if holder and holder["agent"] == agent and \
                    sim.s.now - sim.s.state["turn"]["since"] >= size:
                sim.s.giveUp(holder["id"], done=True)
                sim.add(agent, priority)
        sim.add(agent, priority)
        return step

    def test_small_tasks_get_no_more_than_their_share(self):
        sim = Sim()
        step = self._splitter(sim, "splitter", 16, 60)
        sim.add("other")
        sim.run(12 * T1, step)
        self.assertLessEqual(sim.ran["splitter"], sim.ran["other"])

    def test_tasks_just_under_t1_do_not_keep_a_high_level(self):
        # Charged per task, "high" would never be demoted and would take every other turn.
        sim = Sim()
        step = self._splitter(sim, "high", 18, T1 - 1)
        sim.add("b")
        sim.add("c")
        sim.run(12 * T1, step)  # its higher priority is worth a head start, not a lasting half
        sim.ran.clear()
        sim.run(12 * T1, step)
        self.assertLess(sim.ran["high"], 0.4 * sum(sim.ran.values()))

    def test_the_next_task_continues_the_slice(self):
        sim = Sim()
        a = sim.add("a")
        sim.run(T1 - 60)
        sim.s.giveUp(a, done=True)
        sim.add("a")
        sim.add("b")
        sim.run(59)
        self.assertEqual(sim.who, "a")
        sim.run(1)
        self.assertEqual(sim.who, "b")

    def test_one_open_task_per_agent(self):
        sim = Sim()
        sim.add("a")
        with self.assertRaises(GameViewError):
            sim.add("A ")

    def test_the_record_is_wiped_after_a_time_off_the_machine(self):
        sim = Sim()
        a = sim.add("a")
        sim.add("b")
        sim.run(T1)
        sim.s.giveUp(a, done=True)
        sim.run(BOOST - 10)
        self.assertEqual(sim.s.level(sim.s.register("a", "GIMI")), 15)
        sim.s.giveUp(sim.s.state["tasks"][max(sim.s.state["tasks"])]["id"], done=True)
        sim.run(10)
        self.assertEqual(sim.s.level(sim.s.register("a", "GIMI")), 16)


class TestStarvation(unittest.TestCase):
    def test_the_lowest_priority_runs_within_the_boost_time(self):
        sim = Sim()
        sim.add("low", 0)
        sim.s.giveUp(sim.s.holder()["id"], done=True)
        sim.add("busy1", TOP)
        sim.add("busy2", TOP)
        sim.order.clear()
        sim.add("low", 0)
        sim.run(BOOST + 3 * T1)
        self.assertIn("low", sim.order)

    def test_the_boost_is_for_one_turn(self):
        sim = Sim()
        sim.add("busy1", TOP)
        sim.add("busy2", TOP)
        low = sim.add("low", 0)
        while sim.who != "low":
            sim.run(1)
        sim.run(T1)
        self.assertNotEqual(sim.who, "low")
        self.assertEqual(sim.s.level(sim.s.task(low)), 0)


class TestHistory(unittest.TestCase):
    def test_who_used_the_machine_since(self):
        sim = Sim()
        a = sim.add("a")
        sim.add("b")
        sim.run(2 * T1)
        self.assertEqual(sim.who, "a")
        self.assertEqual([h["agent"] for h in sim.s.othersSince(sim.s.task(a))], ["b"])

    def test_a_task_not_heard_from_is_dropped(self):
        sim = Sim()
        sim.add("a")
        gone = sim.add("gone")
        sim.waiting.remove(gone)
        sim.run(DEFAULTS["forgetSeconds"] + 2)
        self.assertNotIn(gone, sim.s.state["tasks"])


if __name__ == "__main__":
    unittest.main()
