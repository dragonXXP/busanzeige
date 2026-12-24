# PlatformIO: the libraries the simulator needs differ per system
import sys

Import("env")  # noqa: F821
env.Append(LIBS=["ws2_32", "winhttp"] if sys.platform == "win32" else ["curl", "pthread"])  # noqa: F821
