"""Additional visual routes, pinned to Steam x64 build 27687625."""
TARGETS5 = dict(v5NativeReverse=0x1569320, v5GameLights=0x100fa90,
                v5GameStep=0x27ffa30, fxGameGroundCircle=0x1c4fee0)
STEP5=0x3a7ab30
CALLS5={
    0x596bd4:('dispatch','v5Particles'),       # Holy Fire, inside with(foe)
    0x1eddfe3:('dispatch','v5Particles'),      # Consecration
    0x209e153:('dispatch','v5Particles'),      # fire trail 263 only
    0x151891:('drawShadow','v5Draw'),          # actor aura, frame/tint checked
    0x2640def:('v5NativeReverse','v5Reverse'),
    0x2640247:('fxBeginWith','v5Capture'),
    0x1c5ff77:('drawShadow','v5Draw'),
    0x1c601e7:('drawShadow','v5Draw'),
    0xffcb2c:('v5GameLights','v5Lights'),
    0x169ab1f:('v5GameLights','v5Lights'),
    0x281ef2a:('v5GameLights','v5Lights'),
    0x2758b3e:('fxGameGroundCircle','fxGroundMark'),
    0x20ebd9e:('drawShadow','fxGroundGlow'),
}
