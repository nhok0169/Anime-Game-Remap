"""Every wait of a command that drives the game goes through ``sleep``, because that is where a
command can be cut: between two inputs, with its ``finally`` blocks (release the key, put d3dx.ini
back) still ahead of it. Outside a turn it is ``time.sleep``."""

import time

STEP = 0.25

_check = None


def install(check):
    """``check()`` is called before and during every sleep, and raises to cut the command."""
    global _check
    _check = check


def uninstall():
    install(None)


def sleep(seconds):
    end = time.time() + seconds
    while _check is not None:
        _check()
        left = end - time.time()
        if left <= 0:
            return
        time.sleep(min(left, STEP))
    time.sleep(max(0.0, end - time.time()))
