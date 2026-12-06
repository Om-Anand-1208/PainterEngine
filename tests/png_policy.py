import struct
import subprocess
import sys
import tempfile
import zlib
from pathlib import Path

def chunk(kind,payload):
    return struct.pack('>I',len(payload))+kind+payload+struct.pack('>I',zlib.crc32(kind+payload)&0xffffffff)
signature=b'\x89PNG\r\n\x1a\n'
header=chunk(b'IHDR',struct.pack('>IIBBBBB',1,1,8,6,0,0,0))
pixels=chunk(b'IDAT',zlib.compress(bytes([0,128,64,32,128])))
end=chunk(b'IEND',b'')
chroma=struct.pack('>8I',31270,32900,64000,33000,30000,60000,15000,6000)
def check(name, metadata=b'', expected=None, data=None):
    with tempfile.TemporaryDirectory() as d:
        path=Path(d)/(name+'.png')
        path.write_bytes(data if data is not None else signature+header+metadata+pixels+end)
        result=subprocess.run([sys.argv[1],str(path)],text=True,capture_output=True,timeout=5)
        if expected is None:
            assert result.returncode==0 and result.stdout.strip()=='1 1 128 64 32 128',(name,result.returncode,result.stdout,result.stderr)
        else:
            assert result.returncode==1 and expected in result.stderr,(name,result.returncode,result.stderr)
check('untagged')
check('srgb',chunk(b'sRGB',b'\0'))
check('compatible',chunk(b'gAMA',struct.pack('>I',45455))+chunk(b'cHRM',chroma))
check('conflict-srgb',chunk(b'sRGB',b'\0')+chunk(b'gAMA',struct.pack('>I',100000)), 'Unsupported or invalid PNG gamma')
check('gamma',chunk(b'gAMA',struct.pack('>I',100000)), 'Unsupported or invalid PNG gamma')
check('chroma',chunk(b'cHRM',bytes(32)), 'Unsupported PNG chromaticities')
check('icc',chunk(b'iCCP',b'x\0\0bad'), 'Unsupported PNG colour profile')
check('cicp',chunk(b'cICP',bytes(4)), 'Unsupported PNG colour profile')
check('duplicate',chunk(b'sRGB',b'\0')*2, 'Invalid PNG sRGB metadata')
bad=bytearray(signature+header+pixels+end);bad[-1]^=1
check('crc',expected='PNG chunk CRC mismatch',data=bad)
check('truncated',expected='Truncated PNG chunk',data=(signature+header+pixels+end)[:-1])
huge=chunk(b'IHDR',struct.pack('>IIBBBBB',4097,1,8,6,0,0,0))
check('oversize',expected='PNG dimensions exceed budget',data=signature+huge+pixels+end)
print('PNG colour metadata, alpha and corruption checks passed')
