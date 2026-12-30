import struct
from pathlib import Path
# Fixed-size DIBs. The local page draws each app's letter and fills just the icon resources.
sizes = [16,24,32,48,64,128]
directory = struct.pack('<HHH',0,1,len(sizes))
images = b''
for size in sizes:
    pixels = size*size*4
    image = struct.pack('<IiiHHIIiiII',40,size,size*2,1,32,0,pixels,0,0,0,0)
    image += b'\x66\x86\x21\xff' * (size*size) + bytes(((size+31)//32)*4*size)
    directory += struct.pack('<BBBBHHII',size,size,0,0,1,32,len(image),6+16*len(sizes)+len(images))
    images += image
Path('build/app.ico').write_bytes(directory + images)
