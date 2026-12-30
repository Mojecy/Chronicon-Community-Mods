"""Only camera-anchored drawing sites and two fixed inspection-card exceptions, build 27687625."""
SITES = (
    (0x281b360,0xa3c770,"drawHidden","sampleHidden",0,"7c24204533c94c8d442450488b9598050000488b8d90050000"),  # GUIdrawHiddenItems
    (0x281b7ce,0x8ea4c0,"drawFloat","sampleFloat",0,"7c24204533c94c8d442450488b9598050000488b8d90050000"),  # floatNumDraw
    (0x281b8be,0xffb200,"drawLevi","sampleLevi",0,"7c24204533c94c8d442450488b9598050000488b8d90050000"),  # leviTxtDraw
    (0x281bd3c,0xa65470,"drawPortal","samplePortal",3,"41b9030000004c8d442450488b9598050000488b8d90050000"),  # GUIdrawPortalTag
    (0x281c0b4,0xa65470,"drawPortal","samplePortal",3,"41b9030000004c8d442450488b9598050000488b8d90050000"),  # GUIdrawPortalTag
    (0x281c380,0xa536c0,"drawNameTag","sampleNameTag",3,"41b9030000004c8d442450488b9598050000488b8d90050000"),  # GUIdrawNameTag
    (0x281c915,0xa692b0,"drawBar","sampleRTS",2,"2041b9020000004c8d4570488b9598050000488b8d90050000"),  # GUIdrawRTSbars
    (0x281cc7f,0x16ff4d0,"drawLoot","sampleLoot",1,"442420448bce4c8d442450488b9598050000488b8d90050000"),  # playerDrawItemInspectionAll
    (0x281d0f7,0xa692b0,"drawBar","sampleRTS",2,"41b9020000004c8d442450488b9598050000488b8d90050000"),  # GUIdrawRTSbars
    (0x281d335,0xa56b60,"drawOverhead","sampleOverhead",2,"41b9020000004c8d442450488b9598050000488b8d90050000"),  # GUIdrawOverheadHealthbar
    (0xa0d1ce,0xa70990,"drawSpeech","sampleSpeech",0,"6424204533c94c8d442460488b9528060000488b8d20060000"),  # GUIdrawSpeech
    (0x281d817,0xa70990,"drawSpeech","sampleSpeech",0,"7424204533c94c8d442450488b9598050000488b8d90050000"),  # GUIdrawSpeech
    (0xa0d313,0x721b90,"drawChat","sampleChat",0,"6424204533c94c8d442460488b9528060000488b8d20060000"),  # dialogueDrawText
    (0xa0d4ff,0x720b40,"drawDialog","sampleDialog",2,"41b9020000004c8d442460488b9528060000488b8d20060000"),  # dialogueDraw
    (0x281645d,0x16f7800,"drawInteraction","sampleInteraction",0,"5c24204533c94c8d442450488b95c8020000488b8dc0020000"),  # playerDrawItemInspection
    (0x20eebe7,0x76a8a0,"drawLevel","sampleLevel",6,"488944242041b9060000004c8d45d8488b95d8000000498bce"),  # draw_text_shadow_scale
    (0x16f973d,0x28c0600,"dispatch","fixedCard",8,"8b05d8c539028944242041b9080000004c8d442450498bd5498bcf"),  # builtin draw_surface_ext
    (0x16f9f3d,0x28c0600,"dispatch","fixedCard",8,"8b05d8bd39028944242041b9080000004c8d442450498bd5498bcf"),  # builtin draw_surface_ext
)
