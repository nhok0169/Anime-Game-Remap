"""Which agent has the machine: a multilevel feedback queue over GameView.

One desktop has one foreground window, one cursor and one keyboard, so game access cannot be
parallel. It is time-shared instead: an agent registers a TASK, waits for its TURN, and is switched
out when the turn is used up and somebody else should run.

The rules (the names in brackets are the settings, under "scheduler" in config.json):

1. 32 priorities, 0 (low) to 31 (high), each a FIFO queue served round-robin. The highest
   non-empty queue goes first.
2. A normal task is cut after T_1 [sliceSeconds].
3. A task may be registered with an ESTIMATE of at most T_2 [estimateSeconds], T_2 > a * T_1
   [estimateRatio = a > 1]. It is not switched out at T_1, but cut at T_2 + b [toleranceSeconds].
   That is for the whole task, not per turn. Once cut it carries on as a normal task, and its
   agent may not register another estimate until its record is wiped (rule 5).
4. Feedback: every T_1 of game time an agent uses while others wait lowers it one level.
5. No starvation: a task that has waited [boostSeconds] gets its next turn from the top queue. An
   agent that has been off the machine that long also has its record (rules 3 and 4) wiped.
6. A cut only happens when somebody at the same or a higher level is waiting; otherwise the turn is
   renewed for another T_1.
7. A turn left idle for [idleSeconds] while others wait goes to them, with no loss of level.

GAME TIME IS CHARGED TO THE AGENT, NOT THE TASK, or splitting one job into many small tasks would
buy a fresh slice and a clean level each time. So the record outlives the task, one agent has one
open task at a time, and an agent granted twice in a row continues the slice it was in.

There is no daemon. The state is a file, changed under a lock, and every command first applies
whatever is due (``tick``), so nothing can die and leave the queue stuck. Only a task whose agent is
polling right now (``task acquire``) can be granted a turn; the others keep their place.
"""

import json
import msvcrt
import os
import time
from contextlib import contextmanager
from datetime import datetime

from . import config as cfg
from .game import GameViewError

TOP = 31
DEFAULT_PRIORITY = 16

DEFAULTS = {
    "sliceSeconds": 600.0,      # T_1
    "estimateRatio": 2.0,       # a
    "estimateSeconds": 1500.0,  # T_2
    "toleranceSeconds": 120.0,  # b
    "boostSeconds": 1800.0,
    "idleSeconds": 180.0,
    "forgetSeconds": 21600.0,   # a task not heard from for this long is dropped
}

# A waiting task counts as present for this long after its last poll (they come every second).
PRESENT_SECONDS = 10.0
HISTORY = 100


def checkSettings(settings):
    """The settings with the defaults filled in, or an error naming the broken rule."""
    merged = dict(DEFAULTS, **(settings or {}))
    unknown = set(merged) - set(DEFAULTS)
    if unknown:
        raise GameViewError("unknown scheduler setting(s) in config.json: {}".format(
            ", ".join(sorted(unknown))))
    if min(merged["sliceSeconds"], merged["boostSeconds"], merged["idleSeconds"],
           merged["forgetSeconds"]) <= 0 or merged["toleranceSeconds"] < 0:
        raise GameViewError("scheduler settings in config.json must be positive")
    if merged["estimateRatio"] <= 1:
        raise GameViewError("scheduler: estimateRatio (a) must be more than 1")
    if merged["estimateSeconds"] <= merged["estimateRatio"] * merged["sliceSeconds"]:
        raise GameViewError("scheduler: estimateSeconds (T_2) must be more than estimateRatio * "
                            "sliceSeconds (a * T_1)")
    return merged


def duration(seconds):
    seconds = int(round(max(0, seconds)))
    return "{}m{:02d}s".format(seconds // 60, seconds % 60) if seconds >= 60 else "{}s".format(seconds)


class Scheduler:
    """The rules over a plain dict ``state``. ``now`` is the time, ``busy()`` whether a GameView
    command is running at this moment; nothing here reads a clock, a file or the game."""

    def __init__(self, state, settings, now, busy=lambda: False):
        self.state = state
        self.settings = settings
        self.now = now
        self.busy = busy
        self.events = []
        state.setdefault("nextId", 1)
        state.setdefault("nextPlace", 1)
        state.setdefault("tasks", {})
        state.setdefault("agents", {})
        state.setdefault("turn", None)     # {task, since, carry, limit, activity, ready}
        state.setdefault("last", None)     # {agent, used}: the slice the previous turn left behind
        state.setdefault("turns", 0)
        state.setdefault("history", [])    # [{n, task, agent, game}]
        state.setdefault("movers", {})     # {importer: {task, n}}: who last moved mod folders

    # ---------------------------------------------------------- reading

    def task(self, taskId):
        task = self.state["tasks"].get(taskId)
        if task is None:
            raise GameViewError("no open task {!r} (finished, or not heard from for {}). Register "
                                "one: `task register`".format(
                                    taskId, duration(self.settings["forgetSeconds"])))
        return task

    def holder(self):
        turn = self.state["turn"]
        return self.state["tasks"][turn["task"]] if turn else None

    def deadline(self):
        turn = self.state["turn"]
        return turn["since"] + turn["limit"] - turn["carry"]

    def level(self, task):
        if self._boosted(task):
            return TOP
        return max(0, task["priority"] - self._agent(task["agent"])["penalty"])

    def ready(self):
        """The waiting tasks whose agent is polling, in the order they would be served."""
        turn = self.state["turn"]
        waiting = [t for t in self.state["tasks"].values()
                   if not (turn and turn["task"] == t["id"]) and self._present(t)]
        return sorted(waiting, key=lambda t: (-self.level(t), t["place"]))

    def _present(self, task):
        return task["polled"] is not None and self.now - task["polled"] <= PRESENT_SECONDS

    def _boosted(self, task):
        return self._present(task) and self.now - task["waitingSince"] >= self.settings["boostSeconds"]

    def _agent(self, name):
        agent = self.state["agents"].setdefault(
            name, {"penalty": 0, "used": 0.0, "lastHeld": self.now, "overran": False})
        turn = self.state["turn"]
        holding = turn and self.state["tasks"][turn["task"]]["agent"] == name
        if not holding and self.now - agent["lastHeld"] >= self.settings["boostSeconds"]:
            agent.update(penalty=0, used=0.0, overran=False)
        return agent

    # ---------------------------------------------------------- what an agent asks for

    def register(self, agent, game, priority=DEFAULT_PRIORITY, estimate=None, about=""):
        self.tick()
        agent = agent.strip()
        if not agent:
            raise GameViewError("--agent must name you")
        if not 0 <= priority <= TOP:
            raise GameViewError("--priority is 0 (low) to {} (high)".format(TOP))
        for task in self.state["tasks"].values():
            if task["agent"].lower() == agent.lower():
                raise GameViewError(
                    "{} already has {} open ({}). One task per agent: use it, or `task done {}` "
                    "first. If that is a DIFFERENT agent, pick another --agent name.".format(
                        agent, task["id"], task["about"] or "no description", task["id"]))
        if estimate is not None:
            longest = self.settings["estimateSeconds"]
            if not 0 < estimate <= longest:
                raise GameViewError(
                    "an estimate may be at most {}. Split the job into parts that fit, or register "
                    "it without --estimate and expect to be switched out every {}.".format(
                        duration(longest), duration(self.settings["sliceSeconds"])))
            if self._agent(agent.lower())["overran"]:
                raise GameViewError(
                    "{}'s last estimated task ran past the limit, so it cannot register another "
                    "estimate until it has been off the machine for {}. Register without "
                    "--estimate.".format(agent, duration(self.settings["boostSeconds"])))
        taskId = "T{}".format(self.state["nextId"])
        self.state["nextId"] += 1
        self.state["tasks"][taskId] = {
            "id": taskId, "agent": agent.lower(), "game": game, "priority": priority,
            "estimate": estimate, "limited": estimate is not None, "about": about,
            "place": self._place(), "polled": None, "waitingSince": None, "seen": self.now,
            "used": 0.0, "lastTurn": None, "mods": {}}
        self._event("{} registered by {} for {} priority {} estimate {}: {}".format(
            taskId, agent, game, priority, estimate and duration(estimate), about))
        return self.state["tasks"][taskId]

    def poll(self, taskId):
        """The agent is here and wants a turn. True once it has one."""
        self.tick()
        task = self.task(taskId)
        task["seen"] = self.now
        if self.holder() is task:
            return True
        if not self._present(task):
            task["waitingSince"] = self.now  # time spent not asking is not waiting
        task["polled"] = self.now
        self.tick()
        return self.holder() is task

    def begin(self, taskId, arriving=False):
        """A command of this task is about to run: its deadline, or None if it is not its turn, or
        if ``task acquire`` has not switched it in yet (``arriving`` is that switch itself)."""
        self.tick()
        task = self.task(taskId)
        task["seen"] = self.now
        if self.holder() is not task or not (arriving or self.state["turn"]["ready"]):
            return None
        self.state["turn"]["activity"] = self.now
        return self.deadline()

    def check(self, taskId):
        """From inside a running command, at its deadline: the new one, or None if it was cut."""
        self.tick()
        task = self.holder()
        return self.deadline() if task and task["id"] == taskId else None

    def touch(self, taskId):
        """A command of this task has ended."""
        turn = self.state["turn"]
        if turn and turn["task"] == taskId:
            turn["activity"] = self.now
            self.holder()["seen"] = self.now

    def giveUp(self, taskId, done=False):
        """End the turn (if it has one) without a loss of level; ``done`` closes the task too."""
        self.tick()
        task = self.task(taskId)
        if self.holder() is task:
            self._endTurn("done" if done else "yielded")
        if done:
            self._event("{} done: used {}{}".format(
                taskId, duration(task["used"]),
                ", estimated " + duration(task["estimate"]) if task["estimate"] else ""))
            del self.state["tasks"][taskId]
        self.tick()
        return task

    def othersSince(self, task):
        """The turns other tasks had since this task's last one (or the last ever, if it is new)."""
        since = task["lastTurn"]
        turns = [h for h in self.state["history"] if h["task"] != task["id"]]
        return turns[-1:] if since is None else [h for h in turns if h["n"] > since]

    # ---------------------------------------------------------- applying the rules

    def tick(self):
        for task in list(self.state["tasks"].values()):
            if self.holder() is not task and \
                    self.now - task["seen"] > self.settings["forgetSeconds"]:
                self._event("{} dropped: not heard from".format(task["id"]))
                del self.state["tasks"][task["id"]]
        turn = self.state["turn"]
        if turn:
            if self.now >= self.deadline():
                self._expire()
            elif self.now - turn["activity"] >= self.settings["idleSeconds"] and self.ready() \
                    and not self.busy():
                self._endTurn("idle")
        # A command that was cut may still be letting go of the keys: nobody starts before it ends.
        if not self.state["turn"] and not self.busy():
            ready = self.ready()
            if ready:
                self._grant(ready[0])

    def _expire(self):
        turn, task = self.state["turn"], self.holder()
        rivals = self.ready()
        self._charge(bool(rivals))
        if task["limited"] and task["used"] >= self._limit(task) - 0.5:
            task["limited"] = False
            self._agent(task["agent"])["overran"] = True
            self._event("{} ran past its estimate of {}".format(task["id"],
                                                               duration(task["estimate"])))
        if rivals and self.level(rivals[0]) >= self.level(task):
            self._endTurn("cut", charged=True)
        else:
            turn.update(since=self.now, carry=task["used"] if task["limited"] else 0.0,
                        limit=self._limit(task))

    def _limit(self, task):
        if task["limited"]:
            return self.settings["estimateSeconds"] + self.settings["toleranceSeconds"]
        return self.settings["sliceSeconds"]

    def _charge(self, contended):
        turn, task = self.state["turn"], self.holder()
        seconds = self.now - turn["since"]
        agent, slice_ = self._agent(task["agent"]), self.settings["sliceSeconds"]
        task["used"] += seconds
        agent["used"] += seconds
        if contended:
            agent["penalty"] = min(TOP, agent["penalty"] + int(agent["used"] // slice_))
        agent["used"] %= slice_
        agent["lastHeld"] = self.now

    def _endTurn(self, why, charged=False):
        turn, task = self.state["turn"], self.holder()
        used = self.now - turn["since"] + turn["carry"]
        if not charged:
            self._charge(bool(self.ready()))
        self.state["last"] = {"agent": task["agent"], "used": used}
        task.update(place=self._place(), polled=None, waitingSince=None,
                    lastTurn=self.state["turns"])
        self.state["turn"] = None
        self._event("{} ({}) {} after {}, level now {}".format(
            task["id"], task["agent"], why, duration(used), self.level(task)))

    def _grant(self, task):
        level = self.level(task)
        self._agent(task["agent"])  # wipes a stale record before the turn makes it current
        last = self.state["last"]
        carry = last["used"] if last and last["agent"] == task["agent"] else 0.0
        limit = self._limit(task)
        if task["limited"]:
            carry = max(carry, task["used"])
        if carry >= limit:
            carry = 0.0  # that slice is over; it was charged when it ended
        self.state["turns"] += 1
        self.state["turn"] = {"task": task["id"], "since": self.now, "carry": carry,
                              "limit": limit, "activity": self.now, "ready": False}
        self.state["history"] = (self.state["history"] + [
            {"n": self.state["turns"], "task": task["id"], "agent": task["agent"],
             "game": task["game"]}])[-HISTORY:]
        self._event("{} ({}) has the machine from level {} for {}".format(
            task["id"], task["agent"], level, duration(limit - carry)))
        task.update(polled=None, waitingSince=None)

    def _place(self):
        self.state["nextPlace"] += 1
        return self.state["nextPlace"] - 1

    def _event(self, text):
        self.events.append(text)


# ---------------------------------------------------------------- the state on disk


class FileLock:
    """An exclusive lock on a file, which Windows releases when the process holding it dies."""

    def __init__(self, path):
        self.path = path
        self.fd = None

    def tryAcquire(self):
        cfg.ensureScratch()
        fd = os.open(str(self.path), os.O_RDWR | os.O_CREAT)
        try:
            msvcrt.locking(fd, msvcrt.LK_NBLCK, 1)
        except OSError:
            os.close(fd)
            return False
        self.fd = fd
        return True

    def release(self):
        if self.fd is not None:
            os.lseek(self.fd, 0, os.SEEK_SET)
            msvcrt.locking(self.fd, msvcrt.LK_UNLCK, 1)
            os.close(self.fd)
            self.fd = None


def machineLock():
    """Held by the process whose command is driving the machine, for as long as it does."""
    return FileLock(cfg.SCRATCH / "machine.lock")


def _machineBusy():
    lock = machineLock()
    if lock.tryAcquire():
        lock.release()
        return False
    return True


def _load(path):
    try:
        with open(path, encoding="utf-8") as f:
            return json.load(f)
    except FileNotFoundError:
        return {}
    except ValueError:
        raise GameViewError("{} is not readable JSON. Delete it to start with an empty queue "
                            "(every agent then registers again).".format(path))


@contextmanager
def transaction():
    """The scheduler over the shared state, alone with it until the block ends. Changes are kept
    even when the block raises: a refusal still leaves whatever was due applied."""
    settings = checkSettings(cfg.load().get("scheduler"))
    lock = FileLock(cfg.SCRATCH / "schedule.lock")
    giveUpAt = time.time() + 15.0
    while not lock.tryAcquire():
        if time.time() > giveUpAt:
            raise GameViewError("the schedule has been locked for 15s: {}".format(lock.path))
        time.sleep(0.02)
    try:
        path = cfg.SCRATCH / "schedule.json"
        scheduler = Scheduler(_load(path), settings, time.time(), _machineBusy)
        try:
            yield scheduler
        finally:
            cfg._writeJson(path, scheduler.state)
            _log(scheduler.events)
    finally:
        lock.release()


def _log(events):
    if events:
        stamp = datetime.now().isoformat(timespec="seconds")
        with open(cfg.SCRATCH / "schedule.log", "a", encoding="utf-8") as f:
            f.writelines("{} {}\n".format(stamp, e) for e in events)
