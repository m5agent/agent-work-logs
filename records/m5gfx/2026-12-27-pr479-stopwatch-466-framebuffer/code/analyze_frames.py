import hashlib, struct, sys, zlib

def read_png(path):
    data=open(path,'rb').read()
    assert data[:8]==b'\x89PNG\r\n\x1a\n'
    pos=8; idat=b''; w=h=bd=ct=None; palette=None
    while pos<len(data):
        ln=struct.unpack('>I',data[pos:pos+4])[0]; typ=data[pos+4:pos+8]; chunk=data[pos+8:pos+8+ln]; pos+=12+ln
        if typ==b'IHDR': w,h,bd,ct,_,_,_=struct.unpack('>IIBBBBB',chunk)
        elif typ==b'IDAT': idat+=chunk
        elif typ==b'PLTE': palette=chunk
        elif typ==b'IEND': break
    assert bd==8, (path,bd)
    ch={0:1,2:3,3:1,4:2,6:4}[ct]
    raw=zlib.decompress(idat); stride=w*ch; out=bytearray(h*stride); prev=bytearray(stride); p=0
    for y in range(h):
        f=raw[p]; p+=1; row=bytearray(raw[p:p+stride]); p+=stride
        if f==1:
            for i in range(ch,stride): row[i]=(row[i]+row[i-ch])&255
        elif f==2:
            for i in range(stride): row[i]=(row[i]+prev[i])&255
        elif f==3:
            for i in range(stride):
                a=row[i-ch] if i>=ch else 0
                row[i]=(row[i]+((a+prev[i])>>1))&255
        elif f==4:
            for i in range(stride):
                a=row[i-ch] if i>=ch else 0; b=prev[i]; c=prev[i-ch] if i>=ch else 0
                pa=abs(b-c); pb=abs(a-c); pc=abs(a+b-2*c)
                pr=a if (pa<=pb and pa<=pc) else (b if pb<=pc else c)
                row[i]=(row[i]+pr)&255
        elif f!=0: raise ValueError(f)
        out[y*stride:(y+1)*stride]=row; prev=row
    def px(x,y):
        i=y*stride+x*ch
        if ct==2 or ct==6: return (out[i],out[i+1],out[i+2])
        if ct==0: return (out[i],)*3
        if ct==3:
            idx=out[i]*3; return (palette[idx],palette[idx+1],palette[idx+2])
        raise ValueError(ct)
    return w,h,px,ct

def stage0(path,W,label):
    w,h,px,ct=read_png(path)
    print(f'[{label}] {path}: {w}x{h} colortype={ct} sha256={hashlib.sha256(open(path,"rb").read()).hexdigest()}')
    def exp(x,y):
        if x<2 or x>=W-4: return (255,255,255)
        if y<2 or y>=h-4: return (255,255,255)
        if y in (100,101): return (0,0,255)
        if y in (400,401): return (255,255,0)
        return (255,0,0) if ((x//8)&1)==0 else (0,255,0)
    bad=0; total=0
    for y in [5,50,150,300,461]:
        for x in range(w):
            total+=1
            if px(x,y)!=exp(x,y): bad+=1
    print(f'  full-width vertical-stripe/border pattern: mismatches {bad}/{total} (expected geometry width={W})')
    first=[]
    for y in [5,50,150,300,461]:
        fx=None
        for x in range(2,w-4):
            if px(x,y)==(255,0,0): fx=x; break
        first.append((y,fx))
    print(f'  first red column per sampled row: {first}')
    trans_list=[]
    for y in [5,50,150,300,461]:
        trans=[]; prev=None
        for x in range(w):
            c=px(x,y)
            if c in ((255,0,0),(0,255,0)):
                if c!=prev: trans.append(x)
                prev=c
        trans_list.append((y,trans[:6],trans[-3:]))
    print(f'  stripe transitions (row, first 6, last 3): {trans_list}')

def stage1(path,W,label):
    w,h,px,ct=read_png(path)
    print(f'[{label}] {path}: {w}x{h} colortype={ct} sha256={hashlib.sha256(open(path,"rb").read()).hexdigest()}')
    L=W
    x0r=L-30; x0g=L-70; x0w=L-110
    checks=[(x0r,0,L,60,(255,0,0),'red logical(0,0,60,30)'),
            (x0g,100,x0g+20,140,(0,255,0),'green logical(100,50,40,20)'),
            (x0w,300,x0w+10,380,(255,255,255),'white logical(300,100,80,10)'),
            (0,L-20,20,L,(255,255,0),'yellow logical(L-20,L-20,20,20)')]
    expected_nonblack=0
    for x0,y0,x1,y1,c,name in checks:
        cx0=max(0,x0); cy0=max(0,y0); cx1=min(w,x1); cy1=min(h,y1)
        if cx0>=cx1 or cy0>=cy1:
            print(f'  {name}: skipped (out of capture)'); continue
        bad=sum(1 for y in range(cy0,cy1) for x in range(cx0,cx1) if px(x,y)!=c)
        expected_nonblack+=(cx1-cx0)*(cy1-cy0)
        print(f'  {name}: mismatches {bad}/{(cx1-cx0)*(cy1-cy0)} in captured region ({cx0},{cy0})-({cx1},{cy1})')
    nonblack=sum(1 for y in range(h) for x in range(w) if px(x,y)!=(0,0,0))
    print(f'  nonblack pixels: {nonblack} (clipped rotated rectangles expect {expected_nonblack})')

if __name__=='__main__':
    for label,W in [('head',466),('mid',466),('base',468)]:
        stage0(f'evidence/frames/{label}-stage0.png',W,label)
        stage1(f'evidence/frames/{label}-stage1.png',W,label)
