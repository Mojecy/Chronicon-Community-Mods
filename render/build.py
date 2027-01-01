"""Build the stand-alone native camera pass. Uses local Windows D3DCompiler and zig cc."""
from pathlib import Path
import ctypes as c, subprocess as sp,os,sys
here=Path(__file__).resolve().parent
os.chdir(here)
cache=here/'cache'
env={**os.environ,'ZIG_GLOBAL_CACHE_DIR':os.environ.get('ZIG_GLOBAL_CACHE_DIR',str(cache/'global')),'ZIG_LOCAL_CACHE_DIR':str(cache/'local')}
zig=os.environ.get('ZIG','zig.exe')
def shader(entry,profile):
    P,U,I=c.c_void_p,c.c_uint32,c.c_int32
    def method(p,i,ty):
        return c.WINFUNCTYPE(ty,P)(c.cast(p,c.POINTER(c.POINTER(P)))[0][i])(p)
    def blob(p):
        data=c.string_at(method(p,3,P),method(p,4,c.c_size_t))
        method(p,2,U)
        return data
    f=c.WinDLL('d3dcompiler_47').D3DCompile
    f.restype=I; f.argtypes=[P,c.c_size_t,P,P,P,c.c_char_p,c.c_char_p,U,U,P,P]
    s=(b'#define VALIDATION_CS 1\n' if entry=='validate' else b'')+Path('camera.hlsl').read_bytes()
    result,errors=P(),P()
    code=f(s,len(s),None,None,None,entry.encode(),profile.encode(),0x8000,0,c.byref(result),c.byref(errors))
    if errors: print(blob(errors).decode(errors='replace'))
    assert code==0 and result
    d=blob(result)
    assert d.startswith(b'DXBC')
    print(entry,len(d))
    return 'static const unsigned char '+entry+'Code[] = {'+','.join(str(i) for i in d)+'};\n'
if __name__=='__main__':
    from particle_sites import table
    Path('particle_table.inc').write_text(table(),encoding='ascii')
    Path('shaders.h').write_text(shader('fullscreen','vs_4_0')+shader('compose','ps_4_0')+shader('composeTags','ps_4_0')+shader('validate','cs_5_0'),encoding='ascii')
    flags=[zig,'cc','-target','x86_64-windows-gnu','-march=x86_64','-O2','-g0','-fno-stack-protector','-fno-ident','-funwind-tables','-ffreestanding','-fno-builtin','-fasynchronous-unwind-tables','-fno-function-sections','-fno-data-sections','-Werror']
    sp.run(flags+['-c','camera.c','-o','camera.obj'],check=True,env=env)
    sp.run(flags+['-DUI_TIPS','-c','camera.c','-o','cameraUI.obj'],check=True,env=env)
    sp.run(flags+['-DUI_TIPS','-c','ui.c','-o','ui.obj'],check=True,env=env)
    for basic in (0,1,2,3):
        defs=['-DUI_TIPS'] if basic&2 else []
        sp.run(flags+defs+[f'-DFX_BASIC={basic}','-c','fx.c','-o',f'fx{basic}.obj'],check=True,env=env)
    if '--test' in sys.argv:
        Path('fixture.h').write_text(shader('fixture','ps_4_0')+shader('solid','ps_4_0')+shader('copyGamma','ps_4_0')+shader('quad','vs_4_0')+shader('textureQuad','ps_4_0')+shader('lightPass','ps_4_0')+shader('dynamicVS','vs_4_0')+shader('dynamicPS','ps_4_0')+shader('lampMultiply','ps_4_0')+shader('twoMaps','ps_4_0')+shader('landscape','ps_4_0'),encoding='ascii')
        for suite in ['scene_test','present_test','timing_test']:
            sp.run([zig,'cc','-target','x86_64-windows-gnu','-march=x86_64','-O2','-g0',suite+'.c','-o',suite+'.exe','-ld3d11','-luser32','-ldxgi'],check=True,env=env)
