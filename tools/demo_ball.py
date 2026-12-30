"""A sheet moved by a formula over a ball: no solver, only a test of the filming.
Left the sheet stays outside, right it is pushed into the ball on purpose and the red marks have to show it."""
import numpy as np, struct, subprocess
from pathlib import Path
R=Path(__file__).resolve().parent.parent; O=R/'out'/'demo'; O.mkdir(parents=True,exist_ok=True)
FPS,F,N,HALF,RB,GAP=30,180,121,0.75,0.5,0.006

def mesh(f,p,t):
    with open(f,'wb') as h: h.write(b'LOOMMSH1'+struct.pack('<ii',len(p),len(t))+np.asarray(p,'<f8').tobytes()+np.asarray(t,'<i4').tobytes())

def ball(r,c,nu=96,nv=48):
    p=[(0,0,r)]+[(r*np.sin(a)*np.cos(b),r*np.sin(a)*np.sin(b),r*np.cos(a)) for a in np.pi*np.arange(1,nv)/nv for b in 2*np.pi*np.arange(nu)/nu]+[(0,0,-r)]
    q=lambda i,j:1+(i-1)*nu+j%nu; t=[]
    for j in range(nu):
        t+=[(0,q(1,j),q(1,j+1)),(len(p)-1,q(nv-1,j+1),q(nv-1,j))]
        for i in range(1,nv-1): t+=[(q(i,j),q(i+1,j),q(i+1,j+1)),(q(i,j),q(i+1,j+1),q(i,j+1))]
    return np.array(p)+c,t

g=np.linspace(-HALF,HALF,N); X,Y=np.meshgrid(g,g); X,Y=X.ravel(),Y.ravel()
T=[]
for i in range(N-1):
    for j in range(N-1):
        a=i*N+j; T+=[(a,a+1,a+N+1),(a,a+N+1,a+N)] if (i+j)%2 else [(a,a+1,a+N),(a+1,a+N+1,a+N)]
S=np.hypot(X,Y); A=np.arctan2(Y,X); K=9
th=np.linspace(0,2*np.pi/K,400,endpoint=False)
def wave(s,rho):
    """Height of the folds so that a ring of cloth of length 2 pi s fits around radius rho."""
    lo,hi=0.0,1.0
    if s<=rho*1.0001: return 0.0
    for _ in range(30):
        m=(lo+hi)/2; r=rho+m*(1+np.cos(K*th)); d=-m*K*np.sin(K*th)
        if np.mean(np.hypot(r,d))<s: lo=m
        else: hi=m
    return lo
ss=np.linspace(0,S.max(),200)
def sheet(k,wrong):
    e=np.clip((k-20)/110,0,1); e=e*e*(3-2*e); phi=e*np.pi/2; r=RB+GAP
    fall=max(0,1-k/20)*0.35
    on=ss<=r*phi
    rho=np.where(on,r*np.sin(ss/r),r*np.sin(phi)+(ss-r*phi)*np.cos(phi))
    z=np.where(on,r*np.cos(ss/r),r*np.cos(phi)-(ss-r*phi)*np.sin(phi))
    # on the ball the formula simply squeezes the cloth, a real cloth would not allow that; folds begin where it leaves the ball
    am=np.array([wave(s,q)*min(1,(s-r*phi)/.15) if s>r*phi else 0 for s,q in zip(ss,rho)])
    ro,zz,aa=(np.interp(S,ss,v) for v in (rho,z,am))
    swing=0.12*np.sin(k*0.16)*np.clip((k-60)/40,0,1)*np.clip((S-r*phi)/.3,0,1)
    rr=ro+aa*(1+np.cos(K*A+swing*4)); p=np.stack([rr*np.cos(A),rr*np.sin(A),zz+RB+fall],1)
    if wrong:
        c=np.array([0,0,RB]); d=np.array([.35,-.62,.70]); d/=np.linalg.norm(d); v=p-c; n=v/np.linalg.norm(v,axis=1)[:,None]
        w=np.exp(-((1-n@d)/.035)**2)*0.035*np.clip((k-70)/50,0,1); p=p-n*w[:,None]
    return p
def points(f,wrong):
    with open(f,'wb') as h:
        h.write(b'LOOMPTS1'+struct.pack('<iii',N*N,4,0)+bytes(12))
        for k in range(F): h.write(struct.pack('<dii',k/FPS,k,k)+sheet(k,wrong).astype('<f4').tobytes())
mesh(O/'sheet.lmesh',np.stack([X,Y,0*X],1),T); mesh(O/'ball.lmesh',*ball(RB,np.array([0,0,RB])))
points(O/'good.bin',False); points(O/'bad.bin',True)
def panel(b): return f"""panel
cam 1.35 -2.45 1.55 0 0 0.52 31
floor 0
marks 1
mesh {(O/'sheet.lmesh').as_posix()} {(O/b).as_posix()} .16 .45 .72 .93 .62 .25 .1
mesh {(O/'ball.lmesh').as_posix()} - .80 .78 .74 .5 .5 .5 0
"""
(O/'job.txt').write_text(f'size 1280 720 {F}\n'+panel('good.bin')+panel('bad.bin'))
def text(t,x,y=24,c='black',s=26): return f"drawtext=fontfile='C\\:/Windows/Fonts/arial.ttf':text='{t}':x={x}:y={y}:fontsize={s}:fontcolor={c}"
vf=','.join([text('Nothing passes through',24),text('Pushed into the ball on purpose, marked red',664),text('Moved by a formula, no simulation yet',24,684,'0x444444',20),'drawbox=x=639:y=0:w=2:h=720:color=white:t=fill'])
film=subprocess.Popen([str(R/'build/tools/film.exe'),str(O/'job.txt')],stdout=subprocess.PIPE,stderr=open(O/'marks.txt','w'))
subprocess.run(['ffmpeg','-y','-loglevel','error','-f','rawvideo','-pix_fmt','rgb24','-s','1280x720','-r',str(FPS),'-i','-','-vf',vf,'-c:v','libx264','-crf','18','-pix_fmt','yuv420p','-movflags','+faststart',str(R/'out/film_test_ball.mp4')],stdin=film.stdout,check=True)
raise SystemExit(film.wait())
