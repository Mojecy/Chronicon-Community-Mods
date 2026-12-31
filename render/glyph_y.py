"""UI build 27687625. Make the untransformed bitmap glyph use the same
coordinate convention for both axes. No change to text, font data or sizes.
The entry and exit registers, instruction span and control flow are preserved.
"""
GLYPH_RVA = 0x2a537af
ORIGINAL = bytes.fromhex("""
  410f28d9 0fbf4b0c f30f5cdf 660f6ec0 0fbf4306 83c002 660f6ed1
  0f5bc0 660f6ee0 0fbf4308 f30f58d8 0f5bd2 83c002 f30f599f14010000
""")
# xmm9 is the baseline in output coordinates. xmm0 contains the raw
# vertical bearing, xmm7 the padding. Only the local delta is font-scaled.
CORRECTED = bytes.fromhex("""
  0fbf4b0c 660f6ec0 0fbf4306 83c002 660f6ed1 0f5bc0 660f6ee0
  0fbf4308 0f28d8 f30f5cdf 0f5bd2 83c002 f30f599f14010000 f3410f58d9
""")
assert len(ORIGINAL) == len(CORRECTED) == 56
