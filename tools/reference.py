"""Exact answers the scenes are compared with. python reference.py prints a table."""
import numpy as np
G=9.81
def strip(gamma,n=400):
    """Strip clamped level at one end, bending under its own weight. gamma = weight*L^3/bend.
    Shape: angle'' = -gamma (1-s) cos(angle), angle(0)=0, angle'(1)=0. Returns (drop, reach) of the tip per length."""
    h=1/n
    def run(k):
        f=lambda s,y:np.array([y[1],-gamma*(1-s)*np.cos(y[0]),np.sin(y[0]),np.cos(y[0])])
        y=np.array([0,k,0,0.])
        for i in range(n):
            s=i*h;a=f(s,y);b=f(s+h/2,y+h/2*a);c=f(s+h/2,y+h/2*b);d=f(s+h,y+h*c);y=y+h/6*(a+2*b+2*c+d)
        return y
    lo,hi=0.,gamma/2+1e-9           # a straight strip would need the start bend gamma/2, a bent one needs less
    for _ in range(45):
        m=(lo+hi)/2
        if run(m)[1]>0: hi=m
        else: lo=m
    y=run(hi);return y[2],y[3]
def drag_speed(density,air=1.2,cd=1.2): return np.sqrt(2*density*G/(air*cd))
if __name__=='__main__':
    print('strip: gamma, drop/L, reach/L, chord angle, gamma after Peirce')
    for g in (1,5,10,50):
        d,r=strip(g);a=np.arctan2(d,r);print(f'{g:5} {d:.4f} {r:.4f} {np.degrees(a):5.1f}  {8*np.tan(a)/np.cos(a/2):.2f}')
    print('small-load check: drop/L over gamma should approach 1/8:',strip(.01)[0]/.01)
    print('flat falling sheet 0.2 kg/m2, top speed',drag_speed(.2),'m/s')
    print('hanging strip 0.2 kg/m2, 1 m, 1000 N/m: longer by',.2*G/(2*1000)*1000,'mm')
