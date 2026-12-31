"""Offline regression for the 1.63.2 x64 particle rings, Steam build 27687625.

Run after linking and generating the FX catalog. Requires pefile and unicorn.
Start at the actual E8 instruction, through any linked mod adapter, and run
the stock GML script and its math functions. The only intercepted routine
is dispatch, where we record the six particle APIs. No game process, live
character, graphics device or save files. Object maps, system/type handles,
positions, variable radii and dynamic speed are fixtures.
"""
import argparse
import hashlib
import json
from pathlib import Path
import re
import struct
import sys

import pefile
from unicorn import Uc, UC_ARCH_X86, UC_MODE_64, UC_HOOK_CODE
from unicorn.x86_const import (UC_X86_REG_RAX, UC_X86_REG_RCX, UC_X86_REG_RDX,
                               UC_X86_REG_R8, UC_X86_REG_R9, UC_X86_REG_RSP,
                               UC_X86_REG_RIP)

B = 0x140000000
REGS = [UC_X86_REG_RCX, UC_X86_REG_RDX, UC_X86_REG_R8, UC_X86_REG_R9]
ORIGINAL = '3ce417f8c2d1a254f8b6bf4636d8143a4b3dc2a9e96e7f8e2a41ea2a343a1e57'
APIS = {
    0x3a17388: 'part_type_life', 0x3a17428: 'part_type_speed',
    0x3a173c8: 'part_type_orientation', 0x3a173e8: 'part_type_direction',
    0x3a1d5b8: 'part_particles_create', 0x3a18f98: 'part_particles_create_colour',
}
LEVELS = (100, 75, 50, 25, 10)
# Colour words use GML byte order. The two Expulsion call sites are tested
# with both stock tints. True is the GML Boolean tag used by these callers.
CASES = {
    'judgment': (0x18c12ce, [12, 33, 750, 600, 16, True, 60, 0x00d7ff]),
    'expulsion': (0x1636866, [12, 33, 750, 600, 16, True, 48, 0xffffff]),
    'expulsion_self': (0x1636d15, [12, 33, 713, 659, 16, True, 48, 0xffffff]),
    'expulsion_alt': (0x1636866, [12, 33, 750, 600, 16, True, 48, 0x428df5]),
    'expulsion_self_alt': (0x1636d15, [12, 33, 713, 659, 16, True, 48, 0x428df5]),
    'holy_nova': (0x24fd201, [12, 33, 750, 600, 30, True, 6, 20]),
}
FLAGS = (1, 0xcccccccc, 0xffffffff)


class Runner:
    def __init__(self, exe, render, basic=None):
        self.basic = basic
        if basic is None:
            self.data = exe.read_bytes()
            assert hashlib.sha256(self.data).hexdigest() == ORIGINAL
        else:
            meta = json.loads((render / f'mapFx{basic}.json').read_text('utf8'))
            self.data = bytearray((render / f'ChroniconFx{basic}.exe').read_bytes())
            assert hashlib.sha256(self.data).hexdigest() == meta['hash']
            self.pos = self.data.index(b'CHRVFX12') + 8
            digest_list = render.parent / 'installer' / 'FxCatalog.cs'
            self.catalog = re.findall('[0-9a-f]{64}', digest_list.read_text('ascii'))
            assert len(self.catalog) == len(set(self.catalog)) == 96
        pe = pefile.PE(data=bytes(self.data), fast_load=True)
        assert pe.OPTIONAL_HEADER.ImageBase == B
        from protected_fx import PROTECTED
        for rva, size, digest, name in PROTECTED:
            assert hashlib.sha256(pe.get_data(rva, size)).hexdigest() == digest, name
        m = self.m = Uc(UC_ARCH_X86, UC_MODE_64)
        m.mem_map(B, pe.OPTIONAL_HEADER.SizeOfImage)
        m.mem_map(0x100000, 0x200000)
        for section in pe.sections:
            m.mem_write(B + section.VirtualAddress, section.get_data())
        self.functions = {}
        for index, (key, name) in enumerate(APIS.items(), 10):
            address = self.read(B + key - 8, 'Q')
            assert m.mem_read(address, len(name) + 1) == name.encode('ascii') + b'\0'
            self.functions[index] = name
            self.put(B + key, 'I', index)
        m.hook_add(UC_HOOK_CODE, self.dispatch, begin=B + 0x28c0600, end=B + 0x28c0600)
        self.context = m.context_save()
        if basic is not None:
            self.put(B + meta['symbols']['imageBase'], 'Q', B)
            self.levels = B + meta['symbols']['fxLevels'] + 8
            self.actors()

    def put(self, address, fmt, *values):
        self.m.mem_write(address, struct.pack('<' + fmt, *values))

    def read(self, address, fmt):
        return struct.unpack('<' + fmt, self.m.mem_read(address, struct.calcsize('<' + fmt)))[0]

    def value(self, address):
        kind = self.read(address + 12, 'I') & 0xffffff
        return self.read(address, {0: 'd', 13: 'd', 7: 'i', 10: 'q'}[kind])

    def dispatch(self, m, address, size, user):
        stack = m.reg_read(UC_X86_REG_RSP)
        name = self.functions[self.read(stack + 40, 'I')]
        argv = self.read(stack + 48, 'Q')
        n = m.reg_read(REGS[3]) & 0xffffffff
        assert 3 <= n <= 6
        values = [self.value(self.read(argv + 8*i, 'Q')) for i in range(n)]
        self.calls.append((name, values))
        result = m.reg_read(REGS[2])
        self.put(result, 'dII', 0., 0, 5)
        m.reg_write(UC_X86_REG_RAX, result)
        m.reg_write(UC_X86_REG_RSP, stack + 8)
        m.reg_write(UC_X86_REG_RIP, self.read(stack, 'Q'))

    def prop(self, base, n, num, instance=False):
        offset = base + 0x700 + n*16
        tag = 0x04000001 if instance else 0x01000000
        self.put(offset, 'QII', (tag << 32) | num, 0, 15)
        self.put(base + 0x500 + ((72 + n) & 15)*16, 'QII', offset, 0, 72 + n)

    def actors(self):
        for n, rva in enumerate([0x3a1cf48, 0x3a1d138, 0x3a1ce58, 0x3a1ceb8]):
            self.put(B + rva, 'I', 71 + n)
        self.put(B + 0x38fe228, 'Q', 0x130000)
        self.put(B + 0x38fe230, 'I', 15)
        for j, kind in enumerate([699, 674, 682, 1134]):
            p = 0x110000 + j*0x1000
            self.put(p + 8, 'Q', p + 0x400)
            self.put(p + 0x74, 'I', 1)
            self.put(p + 0xb4, 'II', 100000 + j, kind)
            self.put(p + 0x400, 'III4xQ', 16, 4, 15, p + 0x500)
            self.put(0x130000 + 16*j, 'Q', p + 0x900)
            self.put(p + 0x910, 'I4xQ', 100000 + j, p)
            self.prop(p, 0, 100000, True)
            self.prop(p, 1, 17)
            self.prop(p, 2, 21)
            self.prop(p, 3, 17)

    def select(self, player, summon):
        levels = bytes([player, summon])
        self.data[self.pos:self.pos+2] = levels
        digest = hashlib.sha256(self.data).hexdigest()
        index = self.catalog.index(digest)
        assert index % 4 == self.basic
        self.m.mem_write(self.levels, levels)
        return index

    def run(self, entry, args, obj=682, owner=100000, target=17, flags=0):
        m = self.m
        m.context_restore(self.context)
        m.mem_write(0x200000, bytes(0x11000))
        receiver, sp, v = 0x113000, 0x2100f8, 0x150000
        self.put(receiver + 0xb8, 'I', obj)
        self.prop(receiver, 0, owner, True)
        self.prop(receiver, 1, target)
        for i, arg in enumerate(args):
            self.put(v + i*8, 'Q', v + 256 + i*16)
            self.put(v + 256 + i*16, 'dII', arg, flags if i == len(args)-1 else 0,
                     13 if isinstance(arg, bool) else 0)
        before = m.mem_read(v, 256 + len(args)*16)
        assert self.read(B + entry, 'B') == 232
        self.put(sp + 40, 'Q', v)
        self.put(0x140000, 'dII', 0., 0, 5)
        for r, val in zip(REGS, [receiver, 0x120000, 0x140000, len(args)]):
            m.reg_write(r, val)
        m.reg_write(UC_X86_REG_RSP, sp + 8)
        self.calls = []
        ret = B + entry + 5
        m.emu_start(B + entry, ret, count=1000000)
        assert m.reg_read(UC_X86_REG_RIP) == ret
        assert m.reg_read(UC_X86_REG_RSP) == sp + 8
        assert m.reg_read(UC_X86_REG_RAX) == 0x140000
        assert m.mem_read(v, len(before)) == before
        return self.calls


def fade(word, pct):
    return sum(((((int(word) >> bit) & 255)*pct + 50)//100) << bit for bit in (0, 8, 16))


def geometry(out):
    sequence, colors = [], []
    for name, args in out:
        if name in ('part_particles_create', 'part_particles_create_colour'):
            colors.append(int(args[4]) if len(args) == 6 else 0xffffff)
            sequence.append(('create', args[:4] + args[-1:]))
            assert args[-1] == 1
        else:
            sequence.append((name, args))
    return sequence, colors


def check(reference, out, pct):
    seq, source = geometry(reference)
    actual, colors = geometry(out)
    assert seq == actual, 'emission count, lifetime, speed, position or direction changed'
    assert colors == [fade(c, pct) for c in source], (pct, hex(colors[0]), hex(source[0]))
    if pct == 100:
        assert reference == out
    return colors


def matrix_cases():
    from particle_sites import RINGS
    assert len(RINGS) == 42
    for r, kind, adapter in RINGS:
        args = [12, 33, 750 + kind % 44, 600 + kind % 16, 7 + r % 17, bool((r >> 2) & 1)]
        if adapter == 'fxSimple':
            args += [32 + kind % 33, 0xab4cff]
        elif adapter == 'fxNova':
            args += [4 + kind % 4, 15]
        else:
            assert adapter == 'fxRingColour'
            args += [4 + kind % 4, 15, 0xa361fb]
        yield r, kind, args


def run(cli):
    src = Runner(cli.exe, cli.render)
    originals = {k: src.run(addr, args) for k, (addr, args) in CASES.items()}
    for k, out in originals.items():
        n = CASES[k][1][4]
        assert len(out) == 2 + 3*n and len(geometry(out)[1]) == n
    if cli.matrix:
        refs = {r: src.run(r, args) for r, _, args in matrix_cases()}
    if cli.strict:
        for key, (r, args) in CASES.items():
            if key != 'holy_nova':
                for flags in FLAGS:
                    check(originals[key], src.run(r, args, flags=flags), 100)
    del src
    count = controls = emissions = flagged = 0
    indexes = set()
    for basic in (3, 0, 1, 2):
        p = Runner(cli.exe, cli.render, basic)
        result = {'stock': originals}
        for player in LEVELS:
            p.select(player, 25)
            res = {}
            for key, (r, args) in CASES.items():
                out = p.run(r, args, obj=1134 if key == 'holy_nova' else 682)
                check(originals[key], out, player)
                res[key] = out
                if cli.strict and key != 'holy_nova':
                    for flags in FLAGS:
                        try:
                            check(originals[key], p.run(r, args, flags=flags), player)
                        except AssertionError as err:
                            raise AssertionError((key, basic, player, hex(flags), str(err))) from err
                        flagged += 1
            for name, target, owner, rate in [('invalid', 0, 100000, 100),
                                             ('hostile_caster', 17, 100002, 100),
                                             ('hostile_target', 21, 100000, 100),
                                             ('missing', 17, 123456, 100),
                                             ('summon', 17, 100001, 25)]:
                out = p.run(*CASES['holy_nova'], obj=1134, owner=owner, target=target)
                check(originals['holy_nova'], out, rate)
                res[name] = out
            result[player] = res
            if cli.matrix:
                for summon in LEVELS:
                    if player == summon == 100:
                        continue
                    indexes.add(p.select(player, summon))
                    for r, k, args in matrix_cases():
                        tests = [(100000, 17, player, k or 699)]
                        if k and (player, summon) in [(10,25), (100,10), (10,100), (10,10)]:
                            tests += [(100001,17,summon,k), (100002,17,100,k),
                                      (100000,21,100,k), (100000,17,100,981), (122333,17,100,k)]
                        for owner, target, expected, obj in tests:
                            out = p.run(r, args, obj=obj, owner=owner, target=target)
                            check(refs[r], out, expected)
                            count += 1
                            emissions += args[4]
                            if obj not in (k,699) or target != 17 or owner not in (100000,100001):
                                controls += 1
        if basic == 3 and cli.dump:
            with cli.dump.open('x', encoding='utf8') as f:
                json.dump(result, f, separators=(',', ':'))
        print('PASS template', basic, 'five player levels, six effects, five controls', flush=True)
        del p
    if cli.matrix:
        assert indexes == set(range(96))
        print('PASS', len(indexes), 'files,', count, 'ring calls,', controls,
              'hostile or invalid controls,', emissions, 'creation submissions')
    if cli.strict:
        print('PASS', flagged, 'nonzero colour flags checks')


if __name__ == '__main__':
    if not __debug__:
        raise RuntimeError('Assertions required')
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('exe', type=Path, help='clean local Chronicon.exe')
    parser.add_argument('render', type=Path, help='linked render folder within the DevKit')
    parser.add_argument('--strict', action='store_true', help='require dimming for numeric colors with nonzero flags')
    parser.add_argument('--matrix', action='store_true', help='all 42 sites across all 96 FX variants')
    parser.add_argument('--dump', type=Path, help='new JSON path for stock and template 3 traces')
    cli = parser.parse_args()
    sys.path.insert(0, str(cli.render.resolve()))
    run(cli)
