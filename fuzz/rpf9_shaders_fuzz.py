"""Atheris/libFuzzer harness for the RPF9 shader archive reader (shaders/rpf9_shaders.py)."""
import collections
import os
import sys

import atheris

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(HERE, "..", "shaders"))

with atheris.instrument_imports():
    import rpf9_shaders


def TestOneInput(data):
    try:
        records = rpf9_shaders.scan(data)
    except rpf9_shaders.Rpf9Error:
        return
    census = collections.Counter()
    for record in records[:2]:
        code_off, dsize, usize = record[3], record[4], record[5]
        if dsize == 0 or usize > (1 << 20) or code_off + dsize > len(data):
            continue
        try:
            rpf9_shaders.verify_record(data, record, census)
        except rpf9_shaders.Rpf9Error:
            pass


atheris.Setup(sys.argv, TestOneInput)
atheris.Fuzz()
