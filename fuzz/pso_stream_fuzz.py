"""Atheris/libFuzzer harness for the PSO stream walker (graphics/tools/pso_stream.py)."""
import os
import sys

import atheris

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(HERE, "..", "graphics", "tools"))

with atheris.instrument_imports():
    import pso_stream


def TestOneInput(data):
    try:
        entries = pso_stream.parse(data)
    except pso_stream.ParseError:
        return
    for entry in entries:
        pso_stream.describe(entry)


atheris.Setup(sys.argv, TestOneInput)
atheris.Fuzz()
