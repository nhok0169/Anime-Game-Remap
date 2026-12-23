"""Turns between REAL processes, on a scratch home and a fake importer (no game needed). Run from
Tools/GameView:

    py -3 -m unittest discover -s tests -v
"""

import json
import os
import shutil
import subprocess
import sys
import tempfile
import time
import unittest
from unittest import mock

TOOL = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, TOOL)

import main  # noqa: E402
from GameView import clock, migoto, turns  # noqa: E402
from GameView.game import Session  # noqa: E402

SETTINGS = {"sliceSeconds": 4, "estimateSeconds": 9, "toleranceSeconds": 1, "boostSeconds": 60,
            "idleSeconds": 3}

WORKER = """
import sys, time
sys.path.insert(0, {tool!r})
from GameView import clock, scheduler, turns
agent, out = sys.argv[1:]
for _ in range(3):
    with scheduler.transaction() as s:
        task = s.register(agent, "GIMI")["id"]
    while True:
        with scheduler.transaction() as s:
            if s.poll(task):
                s.state["turn"]["ready"] = True
                break
        time.sleep(0.05)
    with turns.Turn(task):
        start = time.time()
        clock.sleep(0.2)
        end = time.time()
    with open(out, "a") as f:
        f.write("%r %r\\n" % (start, end))
    with scheduler.transaction() as s:
        s.giveUp(task, done=True)
"""


class TestTurns(unittest.TestCase):
    def setUp(self):
        self.home = tempfile.mkdtemp(prefix="gameview-turns-")
        self.importer = os.path.join(self.home, "GIMI")
        for name in ("Mods/Default", "Mods/ORFix", "ModA", "ModB"):
            os.makedirs(os.path.join(self.importer, name))
        with open(os.path.join(self.home, "config.json"), "w") as f:
            json.dump({"importers": {"GIMI": {"folder": self.importer, "processes": []}},
                       "scheduler": SETTINGS}, f)
        self.env = dict(os.environ, AGREMAP_GAMEVIEW_HOME=self.home)
        self.env.pop(turns.TASK_ENV, None)
        self.running = []

    def tearDown(self):
        for process in self.running:
            process.kill()
            process.communicate()
        shutil.rmtree(self.home, ignore_errors=True)

    def start(self, *argv):
        process = subprocess.Popen([sys.executable, os.path.join(TOOL, "main.py")] + list(argv),
                                   env=self.env, stdout=subprocess.PIPE, stderr=subprocess.STDOUT,
                                   text=True)
        self.running.append(process)
        return process

    def run_(self, *argv, rc=0):
        process = self.start(*argv)
        out = process.communicate(timeout=60)[0]
        self.assertEqual(process.returncode, rc, out)
        return out

    def register(self, agent, *more):
        return self.run_("task", "register", "--agent", agent, "--game", "GIMI", *more).split()[1]

    def loaded(self):
        return sorted(os.listdir(os.path.join(self.importer, "Mods")))

    def test_the_game_is_refused_without_a_turn(self):
        self.assertIn("task register", self.run_("do", "wait 0", rc=turns.RC_NOT_YOUR_TURN))
        self.run_("mods", "GIMI", "park", "Default", rc=turns.RC_NOT_YOUR_TURN)
        self.run_("mods", "GIMI", "list")
        a = self.register("a")
        self.run_("--task", a, "do", "wait 0", rc=turns.RC_NOT_YOUR_TURN)  # not acquired
        self.run_("task", "acquire", a)
        self.run_("--task", a, "do", "wait 0")
        self.run_("do", "wait 0", "--task", a)

    def test_a_running_command_is_cut_and_the_next_agent_gets_the_machine(self):
        a, b = self.register("a"), self.register("b")
        self.run_("task", "acquire", a)
        started = time.time()
        command = self.start("--task", a, "do", "wait 1; wait 40")
        waiter = self.start("task", "acquire", b)
        out = command.communicate(timeout=30)[0]
        self.assertEqual(command.returncode, turns.RC_NOT_YOUR_TURN, out)
        self.assertIn("CUT", out)
        self.assertLess(time.time() - started, SETTINGS["sliceSeconds"] + 6)
        self.assertIn("YOUR TURN", waiter.communicate(timeout=30)[0])
        self.assertIn("HAS THE MACHINE", self.run_("task", "list").splitlines()[0])

    def test_alone_a_command_outlives_the_slice(self):
        a = self.register("a")
        self.run_("task", "acquire", a)
        self.run_("--task", a, "do", "wait {}".format(SETTINGS["sliceSeconds"] + 2))

    def test_a_killed_command_does_not_block_the_others(self):
        a, b = self.register("a"), self.register("b")
        self.run_("task", "acquire", a)
        command = self.start("--task", a, "do", "wait 40")
        time.sleep(1.5)
        command.kill()
        self.assertIn("YOUR TURN", self.run_("task", "acquire", b, "--wait", "20"))

    def test_mods_and_the_last_shot_are_switched_with_the_agent(self):
        a, b = self.register("a"), self.register("b")
        self.run_("task", "acquire", a)
        self.run_("--task", a, "mods", "GIMI", "only", "ModA")
        self.assertEqual(self.loaded(), ["ModA", "ORFix"])
        shot = os.path.join(self.home, "state-{}.json".format(a))
        with open(shot, "w") as f:
            json.dump({"lastShot": {"scale": 1}}, f)
        self.run_("task", "yield", a)
        self.assertIn("a on GIMI", self.run_("task", "acquire", b))
        self.run_("--task", b, "mods", "GIMI", "only", "ModB")
        self.assertEqual(self.loaded(), ["ModB", "ORFix"])
        self.run_("task", "yield", b)
        self.assertIn("put back", self.run_("task", "acquire", a))
        self.assertEqual(self.loaded(), ["ModA", "ORFix"])
        with open(shot) as f:
            self.assertTrue(json.load(f)["lastShot"]["stale"])
        self.run_("--task", a, "mods", "GIMI", "restore")
        self.assertEqual(self.loaded(), ["Default", "ORFix"])
        self.run_("task", "done", a)
        self.assertIn("put back", self.run_("task", "acquire", b))
        self.assertEqual(self.loaded(), ["ModB", "ORFix"])

    def test_two_processes_never_drive_at_once(self):
        worker, out = os.path.join(self.home, "worker.py"), os.path.join(self.home, "spans")
        with open(worker, "w") as f:
            f.write(WORKER.format(tool=TOOL))
        workers = [subprocess.Popen([sys.executable, worker, "agent{}".format(i), out],
                                    env=self.env) for i in range(5)]
        self.assertEqual([w.wait(timeout=60) for w in workers], [0] * 5)
        with open(out) as f:
            spans = sorted(tuple(map(float, line.split())) for line in f)
        self.assertEqual(len(spans), 15)
        for (_, end), (start, _) in zip(spans, spans[1:]):
            self.assertLessEqual(end, start)


class TestCleanupAfterACut(unittest.TestCase):
    """A cut lands in a sleep, so what the command was holding must be let go on the way out."""

    def cutAfter(self, sleeps):
        left = [sleeps]

        def check():
            left[0] -= 1
            if left[0] < 0:
                clock.uninstall()
                raise turns.Cut()
        clock.install(check)
        self.addCleanup(clock.uninstall)

    def test_a_held_key_and_button_are_released(self):
        sent = []
        session = Session(mock.Mock())
        with mock.patch("GameView.game.win32") as win32, \
                mock.patch.object(session, "ensureFocus"), \
                mock.patch.object(session, "toScreen", side_effect=lambda x, y, s="": (x, y)):
            for name in ("sendKeyScan", "sendKeyVk", "mouseButton"):
                getattr(win32, name).side_effect = lambda key, down: sent.append((key, down))
            self.cutAfter(1)
            with self.assertRaises(turns.Cut):
                session.holdKeys([0x57], 30)
            self.cutAfter(3)
            with self.assertRaises(turns.Cut):
                session.drag(0, 0, 9, 9)
        self.assertEqual(sent, [(0x57, True), (0x57, False), ("left", True), ("left", False)])

    def test_a_dump_cut_during_its_first_reload_restores_d3dx(self):
        folder = tempfile.mkdtemp(prefix="gameview-dump-")
        self.addCleanup(shutil.rmtree, folder, True)
        path = os.path.join(folder, "d3dx.ini")
        original = b"[Hunting]\r\nanalyse_options = dump_rt dump_tex\r\n"
        with open(path, "wb") as f:
            f.write(original)
        ctx = mock.Mock(folder=folder)
        seen = []

        def reload(ctx):
            with open(path, "rb") as f:
                seen.append(f.read())
            if len(seen) == 1:
                raise turns.Cut()
        args = mock.Mock(options="dump_ib txt")
        with mock.patch.object(main, "_reload", reload), self.assertRaises(turns.Cut):
            main.cmdDump(args, ctx)
        self.assertNotEqual(seen[0], original)
        self.assertEqual(seen[1], original)


if __name__ == "__main__":
    unittest.main()
