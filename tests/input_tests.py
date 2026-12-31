"""WARP multi-input regression. Windows, Python 3, Zig on PATH or set ZIG.

Run python input_tests.py [path/to/render]. Place extra_fixture.h beside this
script. Sources are built in a disposable directory without touching the game.
"""
import argparse
import hashlib
import os
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile

HERE = Path(__file__).resolve().parent
STUB = r"""
// t0 noise, t1 scene. The displaced source uses integral texels.
SamplerState noiseSampler : register(s0);
SamplerState baseSampler : register(s1);
float4 heatFixture(float4 v: SV_Position):SV_Target{
    uint w,h;
    prior.GetDimensions(w,h);
    int2 j=int2(round((world.SampleLevel(noiseSampler,v.xy/float2(w,h),0).xy-.5)*6));
    return prior.SampleLevel(baseSampler,(v.xy+j)/float2(w,h),0);
}
"""
GENERATE = """
from build import shader,Path
entries = ("fixture", "solid", "copyGamma", "quad", "textureQuad", "lightPass",
           "dynamicVS", "dynamicPS", "lampMultiply", "twoMaps", "landscape")
Path('fixture.h').write_text(''.join(shader(name, 'vs_4_0' if name in ('quad', 'dynamicVS')
                                           else 'ps_4_0') for name in entries), encoding='ascii')
Path('extra_shader.h').write_text(shader('heatFixture','ps_4_0'),encoding='ascii')
Path('shaders.h').write_text(shader('fullscreen','vs_4_0')+shader('compose','ps_4_0')+
    shader('composeTags','ps_4_0')+shader('validate','cs_5_0'),encoding='ascii')
"""

def run(src, out):
    env = os.environ.copy()
    if not env.get("ZIG"):
        env["ZIG"] = shutil.which("zig") or "zig.exe"
    for file in ["camera.c","build.py"]:
        shutil.copyfile(src/file, out/file)
    for header in src.glob("*.h"):
        shutil.copyfile(header, out/header.name)
    for file in ("replay.h", "record.h"):
        print(file,hashlib.sha256((out/file).read_bytes()).hexdigest(),flush=True)
    shutil.copyfile(HERE/"extra_fixture.h", out/"extra_fixture.h")
    shader = (src/"camera.hlsl").read_text(encoding="utf-8")
    if "float4 heatFixture(" not in shader:
        shader += STUB
    (out/"camera.hlsl").write_text(shader,encoding="utf-8")
    scene = (src/"scene_test.c").read_text(encoding="utf-8")
    if '#include "extra_fixture.h"' not in scene:
        anchor = "static Surface *paint("
        init = "CK(CONTROL>=4);"
        if scene.count(anchor)!=1 or scene.count(init)!=1:
            raise RuntimeError("scene_test.c fixture API has changed")
        scene = scene.replace(anchor, '#include "extra_fixture.h"\n'+anchor)
        scene = scene.replace(init,'if(getenv("MOTION_FIXTURE"))return testInputs();\n    '+init)
    (out/"scene_test.c").write_text(scene,encoding="utf-8")
    subprocess.run([sys.executable,"-B","-c",GENERATE],cwd=out,env=env,check=True)
    subprocess.run([env["ZIG"], "cc", "-target", "x86_64-windows-gnu", "-march=x86_64",
                    "-O2", "-g0", "scene_test.c", "-o", "scene_test.exe",
                    "-ld3d11", "-luser32", "-ldxgi"], cwd=out, env=env, check=True)
    env["MOTION_FIXTURE"]="1"
    rc=0
    for w,h in ((512,320),(3840,2160)):
        result=subprocess.run([str(out/"scene_test.exe"),str(w),str(h),"WARP"],cwd=out,env=env)
        rc = rc or result.returncode
    return rc

if __name__=="__main__":
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("source",type=Path,nargs="?",default=HERE.parent / "render")
    args=parser.parse_args()
    with tempfile.TemporaryDirectory(prefix="test-srv-") as tmp:
        raise SystemExit(run(args.source.resolve(), Path(tmp).resolve()))
