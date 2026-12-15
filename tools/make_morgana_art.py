from PIL import Image, ImageOps
import numpy as np
from scipy import ndimage as ndi
from pathlib import Path
import struct,sys
root=Path(__file__).resolve().parents[1]
im=Image.open(sys.argv[1]).convert('RGB'); a=np.asarray(im,dtype=np.float32)
d=np.max(np.abs(a-248),axis=2)
labels,n=ndi.label(d>17); sizes=np.bincount(labels.ravel());sizes[0]=0
sil=ndi.binary_fill_holes(labels==sizes.argmax());sil=ndi.binary_closing(sil,iterations=1)
# Keep sticker artwork and its original outline; antialias only the exterior.
inner=ndi.binary_erosion(sil);outer=ndi.binary_dilation(sil)
alpha=np.where(inner,255,np.where(outer,np.clip((d-3)/24,0,1)*255,0)).astype(np.uint8)
# Remove light-grey matte from partially covered boundary pixels.
nearest=ndi.distance_transform_edt(~inner,return_distances=False,return_indices=True)
rgb=np.where(inner[:,:,None],a,a[nearest[0],nearest[1]]).astype(np.uint8)
rgba=Image.fromarray(np.dstack((rgb,alpha)));rgba=rgba.crop(rgba.getbbox());rgba.save(root/'platform/3ds/art/morgana.png');rgba.save(root/'tools/pqconvert/art/morgana.png')
# Embedded native preview pixels, transparent over current Windows button-face colour.
canvas=Image.new('RGBA',(192,192)); thumb=ImageOps.contain(rgba,(184,184),Image.Resampling.LANCZOS);canvas.alpha_composite(thumb,((192-thumb.width)//2,(192-thumb.height)//2));raw=canvas.tobytes()
(root/'tools/pqview/include/morgana_art.h').write_text('/* Generated from the transparent Morgana artwork. */\n#define MORGANA_SIZE 192\nstatic const unsigned char morgana_rgba[] = {\n'+''.join(','.join(map(str,raw[i:i+32]))+',\n' for i in range(0,len(raw),32))+'};\n')
# Home Menu / HBL icon fields use RGB565 little-endian Morton-order 8x8 tiles.
raw=b''
for s in (24,48):
    icon=Image.new('RGBA',(s,s),(248,248,248,255));thumb=ImageOps.contain(rgba,(s-2,s-2),Image.Resampling.LANCZOS);icon.alpha_composite(thumb,((s-thumb.width)//2,(s-thumb.height)//2));icon.convert('RGB').save(root/f'platform/3ds/art/icon{s}.png')
    pix=icon.load()
    for ty in range(0,s,8):
        for tx in range(0,s,8):
            for m in range(64):
                x=sum(((m>>(2*b))&1)<<b for b in range(3));y=sum(((m>>(2*b+1))&1)<<b for b in range(3));r,g,b,_=pix[tx+x,ty+y];raw+=struct.pack('<H',((r>>3)<<11)|((g>>2)<<5)|(b>>3))
assert len(raw)==0x1680
(root/'platform/3ds/art/icon.rgb565').write_bytes(raw)
print(rgba.size, len(raw))
