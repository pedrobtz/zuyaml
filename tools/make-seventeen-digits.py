#!/usr/bin/env python3
"""Writes tests/testthat/fixtures/seventeen-digits.txt.

Each line is a double's IEEE-754 bit pattern (16 hex digits, most
significant first) and its "%.17g" text, written by Python, whose float
formatting is correctly rounded on every platform. test-numbers.R reads the
text back with yaml_parse() and expects the double of the bit pattern.

R's own sprintf() cannot be the oracle: on Windows it formats through R's
bundled trio, which works in long double, and on Windows arm64, where long
double is a plain double, its 16th and 17th digits go wrong.

Run from the package root: python3 tools/make-seventeen-digits.py
"""
import random
import struct

rng = random.Random(14)
values = []
# Positive and negative normals across every decimal magnitude.
for sign, count in ((1.0, 300), (-1.0, 50)):
    for _ in range(count):
        values.append(sign * rng.random() * 10.0 ** rng.randint(-307, 307))
# Subnormals.
for _ in range(50):
    values.append(rng.random() * 2.0 ** -1060)

lines = ["# bit pattern\t%.17g text (tools/make-seventeen-digits.py)"]
for v in values:
    if v == 0.0:
        continue
    text = "%.17g" % v
    # Exponent-free output of an integral value would resolve as an integer.
    if "." not in text and "e" not in text:
        text += ".0"
    lines.append("%s\t%s" % (struct.pack(">d", v).hex(), text))

with open("tests/testthat/fixtures/seventeen-digits.txt", "w") as f:
    f.write("\n".join(lines) + "\n")
