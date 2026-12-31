"""Check the FPS build against a local, unmodified Steam x64 executable.

Run adjacent to link.py after --fps. Only read files. Does not load the game.
"""
from pathlib import Path
import argparse
import hashlib
import json
import struct
import sys

HERE = Path(__file__).resolve().parent
import pefile
from label_sites import SITES
from speech_sites import SITES as SPEECH_SITES
SITES = (*SITES, *SPEECH_SITES)


def audit(original, patched, map_file):
    if not __debug__:
        raise RuntimeError("Assertions required.")
    source = original.read_bytes()
    built = patched.read_bytes()
    meta = json.loads(map_file.read_text())
    assert hashlib.sha256(source).hexdigest() == '3ce417f8c2d1a254f8b6bf4636d8143a4b3dc2a9e96e7f8e2a41ea2a343a1e57'
    assert hashlib.sha256(built).hexdigest() == meta['hash']
    base = pefile.PE(data=source, fast_load=True)
    fps = pefile.PE(data=built, fast_load=True)
    assert len(base.sections) == 8 and len(fps.sections) == 10
    assert fps.sections[-2].Name.startswith(b'.cam') and fps.sections[-1].Name.startswith(b'.cam')
    assert not any(s.IMAGE_SCN_MEM_EXECUTE and s.IMAGE_SCN_MEM_WRITE for s in fps.sections)
    assert not any(s.Name.startswith(b'.ui') for s in fps.sections)
    assert not fps.sections[-1].SizeOfRawData
    for k in ('AddressOfEntryPoint', 'ImageBase', 'DllCharacteristics', 'Subsystem'):
        assert getattr(base.OPTIONAL_HEADER, k) == getattr(fps.OPTIONAL_HEADER, k)
    for i, (old, new) in enumerate(zip(base.OPTIONAL_HEADER.DATA_DIRECTORY, fps.OPTIONAL_HEADER.DATA_DIRECTORY)):
        assert old.VirtualAddress == new.VirtualAddress
        if i != 3:
            assert old.Size == new.Size
    for i, (old, new) in enumerate(zip(base.sections, fps.sections)):
        assert old.Name == new.Name and old.Characteristics == new.Characteristics
        assert old.VirtualAddress == new.VirtualAddress
        if i == 3:
            assert new.get_data()[:old.Misc_VirtualSize] == old.get_data()[:old.Misc_VirtualSize]
            assert new.Misc_VirtualSize > old.Misc_VirtualSize
        else:
            assert old.Misc_VirtualSize == new.Misc_VirtualSize
            if i:
                assert old.get_data() == new.get_data(), old.Name
    fps.parse_data_directories(directories=[3])
    assert len(fps.DIRECTORY_ENTRY_EXCEPTION) * 12 == fps.OPTIONAL_HEADER.DATA_DIRECTORY[3].Size
    # Enumerate only the render calls. Rebuild the expected .text byte-for-byte
    # from the clean image. This also checks for residual UI and IME changes.
    allowed = {
        0x2a82e6b:'sampleLayer',0x2a82eaa:'sampleSprite',0x2a82ea0:'sampleExtended',
        0x281f6dd:'sampleShadow',0x281f7ff:'sampleAura',0x281fd3d:'sampleInstance',
        0x281b280:'sampleLight',0x281cea5:'sampleBar',0x21cdaa2:'samplePlayer',
        0x2a8530d:'sampleScene',0x281d69c:'sampleGUI',0x2a3e74b:'showFrame',
        0x2aa22c8:'samplePrimitive',
    }
    allowed.update({a:'sampleLamp' for a in (0x1012c5a,0x101362b,0x1013ffb,0x10149ee)})
    allowed.update({a:'sampleClear' for a in (0x2813808,0x2814086,0x281476e,0x2814c8b,0x281593c)})
    allowed.update({a:name for a,_,_,name,_,_ in SITES})
    assert len(allowed) == 41
    target = bytearray(base.sections[0].get_data())
    start = base.sections[0].VirtualAddress
    first = fps.sections[-2].VirtualAddress
    last = first + fps.sections[-2].Misc_VirtualSize
    for at, name in allowed.items():
        dest = meta['symbols'][name]
        assert first <= dest < last
        value = bytes([0xe8]) + struct.pack('<i', dest - at - 5)
        if name == 'samplePrimitive':
            value += bytes([0x90])
        target[at-start:at-start+len(value)] = value
    assert target == fps.sections[0].get_data()
    print('PASS FPS-only: 41 verified render sites, remaining .text unchanged.')
    print('PASS unchanged resources, data, imports, entry point, relocation section and original exception entries.')
    print('SHA256', meta['hash'])


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('original', type=Path)
    parser.add_argument('--exe', type=Path, default=HERE / 'ChroniconFPS.exe')
    parser.add_argument('--map', type=Path, default=HERE / 'mapFPS.json')
    args = parser.parse_args()
    audit(args.original, args.exe, args.map)
