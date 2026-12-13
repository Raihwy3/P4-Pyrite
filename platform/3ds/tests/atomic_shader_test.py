#!/usr/bin/env python3
"""Execute the actual shader's arithmetic against production CPU mesh output.
This checks shader math/branches, not PICA float24 rounding or rasterization.
"""
from pathlib import Path
import ctypes as C
import math
import random
import re
import subprocess
import tempfile
ROOT=Path(__file__).resolve().parents[3]
class Vertex(C.Structure):
    _fields_=[('pos',C.c_float*3),('nrm',C.c_float*3),('uv',C.c_float*2),('rgba',C.c_ubyte*4),('uv2',C.c_float*2)]
assert C.sizeof(Vertex)==44
f32=lambda x:C.c_float(x).value
source=(ROOT/'platform/3ds/p4_atomic.v.pica').read_text()
program=[line.split(';')[0].strip() for line in source.splitlines()]
def execute(v,d,scale):
    regs={f'data[{i}]':list(row) for i,row in enumerate(d)}
    regs.update(v0=list(v.pos)+[1],v1=list(v.nrm)+[1],v2=list(v.uv)+[0,1],
                v3=list(v.rgba),v4=list(v.uv2)+[0,1],uvScaleFog=[*scale,1/max(d[19][1]-d[19][0],.001),0])
    for i in range(16):regs[f'r{i}']=[0.0]*4
    for name in ('outpos','outclr','outuv'):regs[name]=[0.0]*4
    flags=dict(zip(('useLighting','useUv2','useModelUv','useEnvMap','useFog'),
                   (d[10][3]!=0,d[19][3]!=0,d[10][0]>1,d[23][0]!=0,d[17][3]!=0)))
    for name,values in re.findall(r'\.constf\s+(\w+)\(([^)]+)\)',source):
        regs[name]=[float(x) for x in values.split(',')]
    def read(arg):
        sign=-1 if arg.startswith('-') else 1
        arg=arg.lstrip('-');name,_,swizzle=arg.partition('.')
        swizzle=swizzle or 'xyzw';swizzle+=swizzle[-1]*(4-len(swizzle))
        return [sign*regs[name]['xyzw'.index(c)] for c in swizzle]
    stack=[]
    for line in program:
        if line.startswith('ifu '):
            stack.append(flags[line[4:]]);continue
        if line=='.end':
            if stack:stack.pop()
            continue
        if not line or line.startswith('.') or not all(stack):continue
        if line=='end':break
        op,args=line.split(None,1);args=[x.strip() for x in args.split(',')]
        dest=args.pop(0);val=[read(x) for x in args]
        if op=='mov':out=val[0]
        elif op=='mul':out=[a*b for a,b in zip(*val)]
        elif op=='add':out=[a+b for a,b in zip(*val)]
        elif op=='mad':out=[a*b+c for a,b,c in zip(*val)]
        elif op=='max':out=[max(a,b) for a,b in zip(*val)]
        elif op=='min':out=[min(a,b) for a,b in zip(*val)]
        elif op=='rsq':out=[1/math.sqrt(x) for x in val[0]]
        elif op in ('dp3','dp4'):
            out=[sum(a*b for a,b in list(zip(*val))[:int(op[-1])])]*4
        else:raise AssertionError(op)
        name,_,mask=dest.partition('.');mask=mask or 'xyzw'
        for c in mask:regs[name]['xyzw'.index(c)]=f32(out['xyzw'.index(c)])
    return regs['outpos']+regs['outclr']+regs['outuv'][:2]
with tempfile.TemporaryDirectory(prefix='p4-shader-') as name:
    temp=Path(name);bridge=temp/'bridge.c';lib=temp/'reference.so'
    bridge.write_text('''#include "platform/3ds/tests/geometry_test.c"
void reference(const void *v,const float d[24][4],float *out) {
 uint32_t ix[3]={0,1,2};
 p4_3ds_bind_buffer(GL_ARRAY_BUFFER,3);
 p4_3ds_buffer_data(GL_ARRAY_BUFFER,3*44,v,GL_STATIC_DRAW);
 p4_3ds_bind_buffer(GL_ELEMENT_ARRAY_BUFFER,5);
 p4_3ds_buffer_data(GL_ELEMENT_ARRAY_BUFFER,sizeof ix,ix,GL_STATIC_DRAW);
 p4_3ds_atomic_elements(GL_TRIANGLES,3,GL_UNSIGNED_INT,0,d);
 memcpy(out,submitted,sizeof submitted);p4_3ds_geometry_shutdown();
}
''')
    subprocess.run(['cc','-shared','-fPIC','-O2','-I.','-Itests/3ds_mock','-Iplatform/3ds','-Isrc/render','-Iinclude',
                    str(bridge),'platform/3ds/geometry_3ds.c','-lm','-o',str(lib)],cwd=ROOT,check=True)
    ref=C.CDLL(str(lib)).reference
    ref.argtypes=[C.c_void_p,C.c_void_p,C.c_void_p]
    rng=random.Random(37)
    for case in range(320):
        vertices=(Vertex*3)();d=((C.c_float*4)*24)()
        for i in range(4):d[i][i]=1
        for i in range(3):d[4+i][i]=d[7+i][i]=1
        for i in range(2):d[20+i][i]=rng.uniform(.5,2);d[22][i]=rng.uniform(-1,1)
        for row in (11,12,13,14,15,16,17):
            for k in range(4):d[row][k]=rng.uniform(0,1)
        d[10][3]=case&1;d[19][3]=(case>>1)&1;d[10][0]=2 if case&4 else 0
        d[23][0]=(case>>3)&1;d[23][1]=.7;d[17][3]=(case>>4)&1
        d[19][0]=.5;d[19][1]=8;d[3][0]=1.25;d[3][3]=2;d[0][3]=.1
        d[10][1]=.2;d[10][2]=-.3
        for v in vertices:
            for i in range(3):v.pos[i]=rng.uniform(-2,2);v.nrm[i]=0 if case%10==0 else rng.uniform(-1,1)
            for i in range(2):v.uv[i]=rng.random();v.uv2[i]=rng.random()
            for i in range(4):v.rgba[i]=rng.randrange(256)
        out=(C.c_float*30)();ref(vertices,d,out)
        for i,v in enumerate(vertices):
            cpu=list(out[i*10:(i+1)*10]);pos=cpu[:4]
            expected=[pos[1],-pos[0],-.5*(pos[2]+pos[3]),pos[3]]+cpu[4:8]+[cpu[8]*.75,1-cpu[9]*.625]
            actual=execute(v,d,(.75,.625))
            for k,(a,b) in enumerate(zip(actual,expected)):
                assert abs(a-b)<.0003,(case,i,k,a,b)
print('Atomic shader: 960 vertices match production CPU transforms, lighting, UVs and fog')
