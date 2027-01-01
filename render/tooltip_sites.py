"""Plain outlined text in dynamically sized panels on Build 27687625.
The linker verifies the width dispatch at every RVA before redirecting it.
"""
TIP_SITES = {
    'GUIbufftipSurCreate': (
        0x92d735,
    ),
    'GUImiscTooltipSurCreate': (
        0xab4652,
    ),
    'GUIsmallTooltipSurCreate': (
        0xbd0064,
    ),
    'GUItooltipSurCreate': (
        0xc2a896, 0xc2baee, 0xc2d4c2, 0xc2e347, 0xc2f1e1, 0xc3007b,
        0xc310a0, 0xc48dd7, 0xc499d8, 0xc4be36,
        0xc5f06f, 0xc5fd70, 0xc63c38, 0xc83182, 0xc83ded, 0xc85c2b, 0xc9250a,
        0xc931a3, 0xc94a33, 0xc9550a, 0xc98813, 0xc9bf8b, 0xca4416,
        0xca5081, 0xcb363b, 0xcbff49,
    ),
    'GUItooltipSurCreateArtifact': (
        0xcc5607, 0xcc5aa9,
    ),
    'GUItooltipSurCreateCodex': (
        0xcc999d, 0xcc9de0, 0xcca122, 0xcd344c, 0xcd3b73, 0xcd5669, 0xcd6d95, 0xcd7153,
        0xcdaa57, 0xcdb06c, 0xcdc5c0, 0xcdda6e, 0xcddd22, 0xcdf60c,
        0xcdf901, 0xcdfbae,
    ),
    'GUItooltipSurCreateExpedition': (
        0xce3400, 0xce4da1, 0xce5346,
    ),
    'GUItooltipSurCreateIncubator': (
        0xceba94,
    ),
    'GUItooltipSurCreatePlunder': (
        0xcf0243, 0xcf0b48,
    ),
    'GUItooltipSurCreateSkill': (
        0xcf591e, 0xcf7e69, 0xcf847a, 0xcf8b1a, 0xcf9274, 0xcf96a1,
        0xcf9ace, 0xcf9e77, 0xcfa2a4, 0xcfa6f7, 0xcfab39, 0xcfaf8c,
        0xcfb3df, 0xcfb832, 0xcfbc85, 0xcfc0d8, 0xcfc527, 0xcfcaef,
        0xcfcf4b, 0xcfd39e, 0xcfd7f1, 0xcfdc44, 0xcfe097, 0xcfe4e6,
        0xcfe992, 0xcfedc8, 0xcff1f1, 0xcff639, 0xcffa6e, 0xcffec9,
        0xd00325, 0xd00735, 0xd00bfa,
    ),
    'obj_menu_popup_info_Other_11': (
        0x216bc51,
    ),
    'playerDrawItemInspection': (
        0x16fb9be, 0x16fbd50, 0x16fbdb8,
    ),
}
