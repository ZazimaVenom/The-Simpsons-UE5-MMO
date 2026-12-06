"""Decode recorded PPU state into indexed background layers and OBJ sprites."""
from pathlib import Path
from functools import lru_cache
import numpy as np
from PIL import Image


class Frame:
    def __init__(self, number, folder=Path('.')):
        b=(folder/f'frame{number:04}.bin').read_bytes()
        self.v=np.frombuffer(b[:65536],dtype=np.uint8)
        pal=np.frombuffer(b[65536:66048],dtype='<u2').astype(int)
        self.rgb=np.stack([((pal>>i)&31)*255//31 for i in (0,5,10)],axis=1).astype(np.uint8)
        self.o=b[66048:66592]
        self.reg=b[66592:66656]
        self.scroll=np.frombuffer(b[66656:66672],dtype='<u2').astype(int)
        self.mode=self.reg[5]&7
        self.rendered={}
        self.ram=b[66672:]

    def image(self,idx,alpha=False):
        pix=self.rgb[idx]
        if alpha:
            pix=np.dstack([pix,np.where(idx==0,0,255).astype(np.uint8)])
        return Image.fromarray(pix)

    def tiles(self,bpp):
        if bpp not in self.rendered:
            data=self.v.reshape(-1,bpp//2,8,2)
            bits=np.unpackbits(data[:,:,:,:,None],axis=-1)
            self.rendered[bpp]=np.einsum('npybx,pb->nyx',bits,(1<<np.arange(bpp)).reshape(-1,2)).astype(int)
        return self.rendered[bpp]

    def layer(self,n,screen=True):
        cfg=self.reg[7+n]
        base=(self.reg[11+n//2]>>(4*(n%2))&15)*8192
        bpp=((2,2,2,2),(4,4,2,0),(4,4,0,0),(8,4,0,0),(8,2,0,0))[self.mode][n]
        if bpp==0:return np.zeros((224,256),int)
        size=16 if self.reg[5]&(16<<n) else 8
        width=(1+(cfg&1))*32
        height=(1+((cfg>>1)&1))*32
        v=self.v.view('<u2')
        cy,cx=np.indices((height,width))
        addr=((cfg&252)*256 + ((cx//32)+(cy//32)*(width//32))*1024 + cy%32*32 + cx%32)&32767
        desc=v[addr].astype(int)
        py,px=np.indices((224,256) if screen else (size*height,size*width))
        if screen:
            px=(px+self.scroll[2*n])%(size*width)
            py=(py+self.scroll[2*n+1]+1)%(size*height)
        val=desc[py//size,px//size]
        tx=np.where(val&16384,size-1-px%size,px%size)
        ty=np.where(val&32768,size-1-py%size,py%size)
        tiles=self.tiles(bpp)
        num=((val&1023)+base//(8*bpp)+tx//8+ty//8*16)%len(tiles)
        pixels=tiles[num,ty%8,tx%8]
        offset=n*32 if self.mode==0 else 0
        return np.where(pixels,(pixels+offset+((val>>10)&7)*(1<<bpp))&255,0)

    def objects(self):
        info=self.reg[1]
        base=(info&7)*16384
        add=(((info>>3)&3)+1)*8192
        tiles=self.tiles(4)
        for n in range(128):
            x,y,no,attr=self.o[n*4:n*4+4]
            extra=(self.o[512+n//4]>>(2*(n%4)))&3
            if extra&1:x-=256
            size=((8,16),(8,32),(8,64),(16,32),(16,64),(32,64),(16,32),(16,32))[info>>5][extra>>1]
            if y>=224:y-=256
            if x+size<=0 or x>=256 or y+size<=0:continue
            src=(base+(add if attr&1 else 0))//32
            pal=128+((attr>>1)&7)*16
            py,px=np.indices((size,size))
            if attr&64:px=size-1-px
            if attr&128:py=size-1-py
            num=(((no+px//8)&15)|((no+py//8*16)&240))+src
            pix=tiles[num%len(tiles),py%8,px%8]
            yield n,x,y,no,attr,np.where(pix,pix+pal,0)

    def sprites(self, ids=None):
        buf=np.zeros((224,256),int)
        for n,x,y,no,attr,pix in reversed(list(self.objects())):
            if ids is not None and n not in ids:continue
            bottom=min(y+len(pix),224)
            right=min(x+len(pix),256)
            top,left=max(y,0),max(x,0)
            part=pix[top-y:bottom-y,left-x:right-x]
            dst=buf[top:bottom,left:right]
            dst[part>0]=part[part>0]
        return buf

    def compose(self,layers=None,screen=True,ids=None):
        if layers is None:layers=[i for i in (3,2,1,0,4) if (self.reg[44]|self.reg[45])&(1<<i)]
        buf=None
        for n in layers:
            layer=self.sprites(ids) if n==4 else self.layer(n,screen)
            buf=layer.copy() if buf is None else np.where(layer,layer,buf)
        return self.image(buf)
