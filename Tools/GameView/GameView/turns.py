"""An agent's turn on the machine, around one command: refuse it when it is somebody else's turn,
cut it when the turn ends while it runs, and switch an agent's own context back in."""

import os
import sys
import threading
import time

from . import clock
from . import config as cfg
from . import migoto
from .game import GameViewError
from .scheduler import duration, machineLock, transaction

# Exit code of "not your turn" and "cut": try again after `task acquire`.
RC_NOT_YOUR_TURN = 75
TASK_ENV = "AGREMAP_GAMEVIEW_TASK"

# A cut command gets this long to let go of the keys and restore d3dx.ini (which takes a reload)
# before its process is ended.
CLEANUP_SECONDS = 60.0


class NotYourTurn(GameViewError):
    pass


class Cut(Exception):
    """Raised inside a running command when its turn ends. Not a GameViewError, so nothing that
    handles an ordinary failure can swallow it."""


class Turn:
    """``with Turn(taskId):`` around a command that drives the machine."""

    def __init__(self, taskId, arriving=False):
        self.taskId = taskId
        self.arriving = arriving
        self.lock = machineLock()
        self.deadline = None
        self._over = threading.Event()

    def __enter__(self):
        self._begin()
        while not self.lock.tryAcquire():  # a cut command letting go, or this agent's other one
            time.sleep(0.1)
            self._begin()
        try:
            self._begin()
        except BaseException:
            self.lock.release()
            raise
        clock.install(self._check)
        threading.Thread(target=self._watch, daemon=True).start()
        return self

    def __exit__(self, *exc):
        self._over.set()
        clock.uninstall()
        try:
            with transaction() as scheduler:
                scheduler.touch(self.taskId)
                self._report(scheduler)
        finally:
            self.lock.release()
        return False

    def _begin(self):
        with transaction() as scheduler:
            self.deadline = scheduler.begin(self.taskId, self.arriving)
            if self.deadline is None:
                holder = scheduler.holder()
                raise NotYourTurn(
                    "it is not {0}'s turn ({1}). Run `task acquire {0}` and wait for it; the "
                    "screen may have changed since you last looked.".format(
                        self.taskId, "{} ({}) has the machine".format(holder["id"], holder["agent"])
                        if holder and holder["id"] != self.taskId else "it has not been acquired"))

    def _renewed(self):
        with transaction() as scheduler:
            deadline = scheduler.check(self.taskId)
        if deadline is not None:
            self.deadline = deadline
        return deadline is not None

    def _check(self):
        if time.time() >= self.deadline and not self._renewed():
            clock.uninstall()  # what is left is cleanup: let it finish
            raise Cut()

    def _watch(self):
        """For a command stuck in one call, which never reaches a sleep: end the process."""
        while not self._over.wait(1.0):
            if time.time() < self.deadline + CLEANUP_SECONDS:
                continue
            try:
                if self._renewed():
                    continue
            except GameViewError:
                continue
            sys.stderr.write("CUT: {}'s turn ended and the command did not stop; its process was "
                             "ended. A key may still be held.\n".format(self.taskId))
            sys.stdout.flush()
            sys.stderr.flush()
            os._exit(RC_NOT_YOUR_TURN)

    def _report(self, scheduler):
        task = scheduler.holder()
        if task and task["id"] == self.taskId:
            sys.stderr.write("[{}: {} left, {} waiting]\n".format(
                self.taskId, duration(scheduler.deadline() - time.time()),
                len(scheduler.ready())))


# ---------------------------------------------------------------- the context of a task


def rememberMods(taskId, importer, folder):
    """After this task moved mod folders: what it has loaded now, to load again when it is
    switched back in."""
    with transaction() as scheduler:
        state = scheduler.state
        state["movers"][importer] = {"task": taskId, "n": state["turns"]}
        if taskId in state["tasks"]:
            state["tasks"][taskId]["mods"][importer] = migoto.snapshotMods(importer, folder)


def switchIn(taskId, config):
    """Called once per turn, by the agent that has just been given it. Lines for it to read."""
    lines = []
    with Turn(taskId, arriving=True):
        with transaction() as scheduler:
            task = dict(scheduler.task(taskId))
            others = scheduler.othersSince(task)
            movers = dict(scheduler.state["movers"])
        first = task["lastTurn"] is None
        if others:
            names = ", ".join(sorted({"{} on {}".format(h["agent"], h["game"]) for h in others}))
            lines.append("Used the machine {}: {}.".format(
                "just before you" if first else "since your last turn", names))
            lines.append("The game may be on another screen, with another character and other mod "
                         "toggles. Take a screenshot before any input.")
            cfg.staleShot()
        for importer, snapshot in task["mods"].items():
            mover = movers.get(importer)
            if not mover or mover["task"] == taskId:
                continue
            folder = migoto.importerFolder(config, importer)
            try:
                parked, loaded, failed = migoto.applySnapshot(
                    importer, folder, snapshot, config.get("protectedMods", cfg.DEFAULT_PROTECTED))
            finally:
                rememberMover(taskId, importer)
            if parked or loaded:
                lines.append("{} mods put back as you had them (loaded: {}; parked: {}). `reload` "
                             "before you look.".format(importer, ", ".join(loaded) or "none",
                                                       ", ".join(parked) or "none"))
            for problem in failed:
                lines.append("WARNING: {} mods are NOT as you had them: {}".format(importer, problem))
        # Snapshot the task's own game on its first turn, so another agent's swap is undone for a
        # task that never moved a mod itself.
        if first and task["game"] in config.get("importers", {}):
            folder = migoto.importerFolder(config, task["game"])
            with transaction() as scheduler:
                scheduler.task(taskId)["mods"].setdefault(
                    task["game"], migoto.snapshotMods(task["game"], folder))
        with transaction() as scheduler:
            holder = scheduler.holder()
            if holder and holder["id"] == taskId:
                scheduler.state["turn"]["ready"] = True
    return lines


def rememberMover(taskId, importer):
    with transaction() as scheduler:
        scheduler.state["movers"][importer] = {"task": taskId, "n": scheduler.state["turns"]}
