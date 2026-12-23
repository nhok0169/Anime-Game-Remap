"""Finding the game, focusing it, and driving it: input and capture in the game's coordinates."""

import fnmatch
import re
from datetime import datetime

from . import clock
from . import config as cfg
from . import keys
from . import win32


class GameViewError(Exception):
    pass


# The share of a capture's height cut off the bottom, where the games print the account id.
UID_STRIP = 0.04

#: Regions blacked out of every capture, as (x0, y0, x1, y1) fractions of the window. The bottom
#: strip above covers where the games print the account id in PLAY; this covers where WuWa's
#: Terminal (the `esc` menu) prints "User ID: <digits>", beside the player's portrait at about a
#: quarter across and a third down. Measured on a 2560x1382 client on 2026-09-23, with margin.
UID_RECTS = [(0.20, 0.35, 0.39, 0.43)]

#: The regions per GAME (importer name), since each menu prints the id somewhere else. A game not
#: listed gets UID_RECTS. ZZZ's `esc` menu prints it in the TOP LEFT corner, beside the profile
#: (measured on a 3440x1440 client on 2026-10-27), and WuWa's box there would cover the middle of
#: ZZZ's character previews. GIMI keeps the WuWa box until Genshin's own screens are measured (its
#: Paimon menu prints the UID top left too, see AI Agent Help/GameView).
UID_RECTS_BY_GAME = {"WWMI": UID_RECTS, "ZZMI": [(0.0, 0.0, 0.20, 0.18)]}


def uidRects(config, importer):
    """The regions to black out for a capture of 'importer' (GIMI / WWMI / ZZMI ...). The config's
    ``uidRects`` overrides: a list for every game, or a ``{importer: list}`` mapping per game."""
    configured = config.get("uidRects")
    if isinstance(configured, dict) and importer in configured:
        return [tuple(r) for r in configured[importer]]
    if isinstance(configured, list):
        return [tuple(r) for r in configured]
    return UID_RECTS_BY_GAME.get(importer, UID_RECTS)


class Target:
    """A window to drive: the game's main window, or (``--window``) any window by title / exe."""

    def __init__(self, hwnd, pid, exe, importer=None):
        self.hwnd = hwnd
        self.pid = pid
        self.exe = exe
        self.importer = importer

    @property
    def title(self):
        return win32.windowText(self.hwnd)

    def client(self):
        return win32.clientRect(self.hwnd)

    def describe(self):
        x, y, w, h = self.client()
        return "{} pid {} ({}) '{}' client {}x{} at ({}, {})".format(
            self.importer or "window", self.pid, self.exe, self.title, w, h, x, y)


def _largest(windows):
    best, bestArea = None, 0
    for hwnd in windows:
        _, _, w, h = win32.windowRect(hwnd)
        if w * h > bestArea:
            best, bestArea = hwnd, w * h
    return best


def gameProcesses(config):
    """[(importer, pid, exe)] of every running game the config knows."""
    names = win32.processNames()
    found = []
    for importer, info in config.get("importers", {}).items():
        wanted = {p.lower() for p in info.get("processes", [])}
        for pid, exe in names.items():
            if exe.lower() in wanted:
                found.append((importer, pid, exe))
    return found


def findTarget(config, importer=None, window=None):
    """The window to drive, or None. ``window`` is a regex over title or exe name."""
    names = win32.processNames()
    windows = win32.topLevelWindows()
    if window:
        pattern = re.compile(window, re.IGNORECASE)
        matches = [h for h in windows
                   if pattern.search(win32.windowText(h))
                   or pattern.search(names.get(win32.windowPid(h), ""))]
        hwnd = _largest(matches)
        if not hwnd:
            return None
        pid = win32.windowPid(hwnd)
        return Target(hwnd, pid, names.get(pid, "?"))

    for imp, pid, exe in gameProcesses(config):
        if importer and imp != importer:
            continue
        hwnd = _largest([h for h in windows if win32.windowPid(h) == pid])
        if hwnd:
            return Target(hwnd, pid, exe, imp)
    return None


def requireTarget(config, importer=None, window=None):
    target = findTarget(config, importer, window)
    if target is None:
        what = "window /{}/".format(window) if window else (importer or "any configured game")
        raise GameViewError("no running game found for {} -- `main.py launch {}` starts it".format(
            what, importer or "<GIMI|WWMI>"))
    return target


class Session:
    """Focus the target for the duration of a command, then (by default) hand the foreground back
    to whatever had it, so the maintainer's own window is not left buried under the game."""

    def __init__(self, target, restore=True, cropBottom=UID_STRIP, uidRects=UID_RECTS):
        self.target = target
        self.restore = restore
        self.cropBottom = cropBottom
        self.uidRects = uidRects
        self.previous = None
        self.focused = False

    def __enter__(self):
        return self

    def ensureFocus(self):
        if self.focused and win32.foreground() == self.target.hwnd:
            return
        if self.previous is None:
            self.previous = win32.foreground()
        if not win32.focus(self.target.hwnd):
            raise GameViewError(
                "could not bring {} to the foreground. If the game runs elevated, this command "
                "has to go through the helper (`main.py helper status`).".format(self.target.exe))
        self.focused = True

    def __exit__(self, *exc):
        if self.restore and self.previous and self.previous != self.target.hwnd:
            win32.focus(self.previous, timeout=1.0)
        return False

    # ---------------------------------------------------------- coordinates

    def toScreen(self, x, y, space="view"):
        """A point in one of four spaces -> screen pixels.

        view:   pixels of the last VIEW image taken of this window (what an agent looks at)
        client: pixels of the game's client area, full resolution
        frac:   fractions 0..1 of the client area
        screen: absolute desktop pixels"""
        cx, cy, cw, ch = self.target.client()
        if space == "screen":
            return int(round(x)), int(round(y))
        if space == "frac":
            return cx + int(round(x * cw)), cy + int(round(y * ch))
        if space == "view":
            shot = cfg.loadState().get("lastShot")
            if not shot:
                raise GameViewError("'view' coordinates are pixels of the last screenshot, and "
                                    "there is none yet: take one, or pass --space client/frac")
            if shot.get("stale"):
                raise GameViewError("another agent has used the machine since your last "
                                    "screenshot: take a new one before clicking by its pixels")
            if tuple(shot.get("clientSize", ())) != (cw, ch):
                raise GameViewError("the window is {}x{} but the last screenshot was of {}x{}: "
                                    "take a new one before clicking by its pixels".format(
                                        cw, ch, *shot.get("clientSize", (0, 0))))
            x, y = x * shot["scale"], y * shot["scale"]
        return cx + int(round(x)), cy + int(round(y))

    # ---------------------------------------------------------- input

    def keyDown(self, vk, forceVk=False):
        (win32.sendKeyVk if forceVk or keys.byVk(vk) else win32.sendKeyScan)(vk, True)

    def keyUp(self, vk, forceVk=False):
        (win32.sendKeyVk if forceVk or keys.byVk(vk) else win32.sendKeyScan)(vk, False)

    def chord(self, vks, hold=0.08, forceVk=False):
        """Press every key of a chord in order, hold, release in reverse. A hotkey 3DMigoto polls
        once per frame needs the hold, or a fast frame-less tap is missed. 'forceVk' injects by
        virtual key even where the scan code is the default (see `key --vk`)."""
        self.ensureFocus()
        pressed = []
        try:
            for vk in vks:
                self.keyDown(vk, forceVk)
                pressed.append(vk)
                clock.sleep(0.02)
            clock.sleep(hold)
        finally:
            for vk in reversed(pressed):
                self.keyUp(vk, forceVk)
                clock.sleep(0.02)

    def holdKeys(self, vks, seconds):
        self.chord(vks, hold=seconds)

    def typeText(self, text):
        self.ensureFocus()
        win32.sendUnicode(text)

    def moveTo(self, x, y, space="view"):
        self.ensureFocus()
        sx, sy = self.toScreen(x, y, space)
        win32.mouseMoveAbs(sx, sy)
        return sx, sy

    def click(self, x, y, space="view", button="left", count=1, hold=0.05):
        sx, sy = self.moveTo(x, y, space)
        clock.sleep(0.05)
        for _ in range(count):
            win32.mouseButton(button, True)
            clock.sleep(hold)
            win32.mouseButton(button, False)
            clock.sleep(0.08)
        return sx, sy

    def drag(self, x1, y1, x2, y2, space="view", button="left", duration=0.6, steps=30):
        """Press, glide, release -- e.g. to turn a character on the character screen."""
        sx1, sy1 = self.moveTo(x1, y1, space)
        sx2, sy2 = self.toScreen(x2, y2, space)
        clock.sleep(0.05)
        win32.mouseButton(button, True)
        try:
            for i in range(1, steps + 1):
                t = i / steps
                win32.mouseMoveAbs(sx1 + (sx2 - sx1) * t, sy1 + (sy2 - sy1) * t)
                clock.sleep(duration / steps)
        finally:
            win32.mouseButton(button, False)
        return (sx1, sy1), (sx2, sy2)

    def look(self, dx, dy, duration=0.4):
        """Relative mouse motion, which is what turns a game camera when the cursor is captured.
        Split into small steps: one huge delta is clamped or read as a flick by most games."""
        self.ensureFocus()
        steps = max(1, int(max(abs(dx), abs(dy)) / 15))
        doneX = doneY = 0
        for i in range(1, steps + 1):
            tx, ty = int(round(dx * i / steps)), int(round(dy * i / steps))
            win32.mouseMoveRel(tx - doneX, ty - doneY)
            doneX, doneY = tx, ty
            clock.sleep(duration / steps)

    def scroll(self, notches, x=None, y=None, space="view"):
        if x is not None and y is not None:
            self.moveTo(x, y, space)
        else:
            self.ensureFocus()
        step = 1 if notches > 0 else -1
        for _ in range(abs(int(notches))):
            win32.mouseWheel(step)
            clock.sleep(0.06)

    # ---------------------------------------------------------- capture

    def grab(self, method="auto"):
        """(PIL image, method used) of the client area. For ``blt`` / ``auto`` the game is
        focused first, since a covered window has nothing on screen to copy; ``print`` asks the
        window to render itself and leaves the foreground alone (works only from the helper when
        the game is elevated, and may come back black for some games)."""
        from PIL import Image
        if method != "print":
            self.ensureFocus()
        x, y, w, h = self.target.client()
        if w <= 0 or h <= 0:
            raise GameViewError("the window has an empty client area (minimised?)")
        used = method
        if method in ("auto", "blt"):
            raw = win32.grabScreen(x, y, w, h)
            image = Image.frombuffer("RGB", (w, h), raw, "raw", "BGRX", 0, 1)
            used = "blt"
            if method == "auto" and isBlack(image):
                method = "print"
        if method == "print":
            raw, w, h = win32.grabWindow(self.target.hwnd)
            image = Image.frombuffer("RGB", (w, h), raw, "raw", "BGRX", 0, 1)
            used = "print"
        return hideUid(image, self.cropBottom, self.uidRects), used


def hideUid(image, frac=UID_STRIP, rects=UID_RECTS):
    """Cut the bottom ``frac`` of a capture off, and black out ``rects``.

    BOTH games print the player's account id at the bottom right (Genshin "UID: ...", WuWa
    "User ID: ...", in the last ~1.5% of the frame), and the maintainer asked that no screenshot
    carry it -- scratch or kept. Done at CAPTURE time, so every crop, compare, pair and --keep made
    afterwards is already clean. Nothing is cut from the top, so 'view' click coordinates are
    unaffected.

    THE BOTTOM STRIP IS NOT THE ONLY PLACE (2026-09-23). WuWa's Terminal -- the `esc` menu -- prints
    "User ID: <digits>" beside the player's portrait, a third of the way DOWN the left of the frame,
    and a capture of that screen went to disk with the id legible on it. A strip off the bottom
    cannot reach it, so the fixed regions in ``rects`` are blacked out as well. They cost a small
    part of every other screen (on WuWa's outfit screen, the right edge of the outfit cards; the
    model itself sits well right of it), which is the cheap side of the trade the rule asks for.
    Set ``uidRects`` to [] in the config to turn it off, the same way ``uidStrip`` can be zeroed --
    and do not, for the same reason."""
    out = image.copy()
    if rects:
        w, h = out.size
        for x0, y0, x1, y1 in rects:
            box = (int(round(w * x0)), int(round(h * y0)), int(round(w * x1)), int(round(h * y1)))
            if box[2] > box[0] and box[3] > box[1]:
                # a colour rather than an Image, so this needs no PIL name at module scope (the
                #   capture path imports Image lazily inside the method, and this is called from it)
                out.paste((0, 0, 0), box)
    if not frac:
        return out
    w, h = out.size
    return out.crop((0, 0, w, h - int(round(h * frac))))


def isBlack(image, threshold=6):
    extrema = image.convert("L").getextrema()
    return extrema[1] <= threshold


def timestamp():
    return datetime.now().strftime("%Y%m%d-%H%M%S-%f")[:-3]


def matchesAny(name, patterns):
    return any(fnmatch.fnmatch(name.lower(), p.lower()) for p in patterns)
