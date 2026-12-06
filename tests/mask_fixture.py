"""Generate original asymmetric RGBA controls for future MASK rendering tests."""
import json,struct,sys,zlib
from pathlib import Path

def chunk(kind,data):
    return struct.pack('>I',len(data))+kind+data+struct.pack('>I',zlib.crc32(kind+data)&0xffffffff)

def png():
    # Rows are top-to-bottom. Include transparent saturated RGB and cutoff neighbours.
    pixels=[[(255,0,255,0),(255,255,255,127),(255,255,255,128),(255,255,255,255)],
            [(0,255,0,255),(255,0,0,0),(0,0,255,255),(255,255,0,0)],
            [(20,40,60,255),(40,60,80,0),(90,80,70,255),(0,255,255,0)],
            [(70,30,10,255),(0,0,0,0),(90,60,20,0),(250,250,250,255)]]
    raw=b''.join(b'\0'+bytes(v for pixel in row for v in pixel) for row in pixels)
    return b'\x89PNG\r\n\x1a\n'+chunk(b'IHDR',struct.pack('>IIBBBBB',4,4,8,6,0,0,0))+chunk(b'IDAT',zlib.compress(raw,9))+chunk(b'IEND',b'')

def fixture(source,output,mode='MASK',double=False,default_cutoff=False):
    original=Path(source).read_bytes(); n=struct.unpack_from('<I',original,12)[0]
    doc=json.loads(original[20:20+n]);pos=20+n;size,kind=struct.unpack_from('<I4s',original,pos);assert kind==b'BIN\0'
    raw=bytearray(original[pos+8:pos+8+size]);raw.extend(b'\0'*(-len(raw)%4)); offset=len(raw); image=png();raw.extend(image)
    doc['bufferViews'].append({'buffer':0,'byteOffset':offset,'byteLength':len(image)})
    doc['images'][0]={'bufferView':len(doc['bufferViews'])-1,'mimeType':'image/png'}
    doc['materials'][0]['alphaMode']=mode
    if mode=='MASK' and not default_cutoff:doc['materials'][0]['alphaCutoff']=.5
    doc['materials'][0]['doubleSided']=double
    doc['buffers'][0]['byteLength']=len(raw);raw.extend(b'\0'*(-len(raw)%4))
    j=json.dumps(doc,sort_keys=True,separators=(',',':')).encode();j+=b' '*(-len(j)%4)
    body=struct.pack('<I4s',len(j),b'JSON')+j+struct.pack('<I4s',len(raw),b'BIN\0')+raw
    Path(output).write_bytes(struct.pack('<4sII',b'glTF',2,len(body)+12)+body)
if __name__=='__main__':
    fixture(sys.argv[1],sys.argv[2],sys.argv[3] if len(sys.argv)>3 else 'MASK',len(sys.argv)>4 and sys.argv[4]=='double',len(sys.argv)>5 and sys.argv[5]=='default')
