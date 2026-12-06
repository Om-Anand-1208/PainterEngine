#!/usr/bin/env python3
"""Original diagnostic fixtures; Python standard library only. Run at repository root."""
import json, struct, zlib, random, math
from pathlib import Path

def chunk(tag, data):
    return struct.pack('>I',len(data))+tag+data+struct.pack('>I',zlib.crc32(tag+data)&0xffffffff)
def png(w,h,pixels):
    rows=b''.join(b'\0'+bytes(pixels[y*w*4:(y+1)*w*4]) for y in range(h))
    return b'\x89PNG\r\n\x1a\n'+chunk(b'IHDR',struct.pack('>IIBBBBB',w,h,8,6,0,0,0))+chunk(b'IDAT',zlib.compress(rows,9))+chunk(b'IEND',b'')
def chart():
    w,h=64,64; p=[]
    for y in range(h):
        for x in range(w):
            c=([(240,50,40),(45,205,80),(35,95,235),(245,210,55)])[2*(y>=32)+(x>=32)]
            if 4<=x<12 and 4<=y<20: c=(255,255,255)
            if 48<=x<60 and 53<=y<60: c=(20,20,20)
            p.extend((*c,255))
    return png(w,h,p)
def stone():
    w,h=128,128; rng=random.Random(7401); p=[(137,125,103,255)]*(w*h)
    palette=[(101,101,91),(119,113,98),(155,141,114),(180,161,127),(202,181,143),(129,135,116),(96,111,100)]
    for _ in range(2300):
        x,y=rng.randrange(w),rng.randrange(h); a,b=rng.randint(1,4),rng.randint(1,3); c=(*rng.choice(palette),255)
        for dy in range(-b,b+1):
            for dx in range(-a,a+1):
                if (dx/a)**2+(dy/b)**2<=1: p[((y+dy)%h)*w+(x+dx)%w]=c
    return png(w,h,[v for px in p for v in px])
def make(source,out,name,texture,sampler):
    data=source.read_bytes(); magic,ver,total=struct.unpack_from('<4sII',data); assert (magic,ver,total)==(b'glTF',2,len(data))
    n,t=struct.unpack_from('<I4s',data,12); assert t==b'JSON'
    j=json.loads(data[20:20+n]); size,t=struct.unpack_from('<I4s',data,20+n); assert t==b'BIN\0'
    binary=data[28+n:28+n+size]; binary+=b'\0'*(-len(binary)%4); off=len(binary); binary+=texture
    j['bufferViews'].append({'buffer':0,'byteOffset':off,'byteLength':len(texture)})
    j['images']=[{'bufferView':len(j['bufferViews'])-1,'mimeType':'image/png'}]; j['samplers']=[sampler]; j['textures']=[{'source':0,'sampler':0}]
    j['materials'][0]['pbrMetallicRoughness'].update(baseColorFactor=[1,1,1,1],baseColorTexture={'index':0,'texCoord':0})
    j['asset']['generator']='Painter Engine original M4 diagnostic fixture'; j['buffers'][0]['byteLength']=len(binary)
    binary+=b'\0'*(-len(binary)%4); raw=json.dumps(j,separators=(',',':')).encode(); raw+=b' '*(-len(raw)%4)
    body=struct.pack('<I4s',len(raw),b'JSON')+raw+struct.pack('<I4s',len(binary),b'BIN\0')+binary
    (out/(name+'.glb')).write_bytes(struct.pack('<4sII',b'glTF',2,12+len(body))+body); (out/(name+'.png')).write_bytes(texture)
    print(out/(name+'.glb'))
if __name__=='__main__':
    src=Path('assets/demo/ruined_arch.glb'); out=Path('assets/demo/m4'); out.mkdir(parents=True,exist_ok=True)
    make(src,out,'arch_uv_test',chart(),{'magFilter':9728,'minFilter':9728,'wrapS':10497,'wrapT':10497})
    make(src,out,'arch_stipple',stone(),{'magFilter':9729,'minFilter':9987,'wrapS':10497,'wrapT':10497})
