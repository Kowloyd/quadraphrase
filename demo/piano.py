import numpy as np
from scipy.signal import fftconvolve, butter, sosfilt
from scipy.io import wavfile
SR=44100; spb=60/66; rng=np.random.default_rng(4)
on={};N=[]
for l in open('notes.txt'):
    b,o,c,k,v=l.split(); b=float(b);o,c,k,v=map(int,(o,c,k,v))
    if o: on[c,k]=(b,v)
    elif (c,k) in on:
        s,vel=on.pop((c,k)); N.append((s,b,c,k,vel))
# arrangement: arpeggio alone, bass, then melody, then high notes; thins out at the end
ent={0:0,1:4,2:16,3:32}; end={0:88,1:92,2:88,3:84}
N=[n for n in N if ent[n[2]]-.2<=n[0]<end[n[2]]-.1]
for i,k in enumerate((41,53,57,60,64,69,72)): N.append((92+i*.09,100,1,k,46-i))
T=int((100*spb+2.5)*SR); dry=np.zeros((2,T))
def tone(k,vel,hold):
    f=440*2**((k-69)/12); long=np.interp(k,[36,60,84],[6.5,4.2,1.9]); n=int(min(hold+1.6,long*1.7)*SR); t=np.arange(n)/SR
    B=2.2e-4*2**((k-60)/14); y=np.zeros(n); br=(vel/127)
    for h in range(1,17):
        fh=f*h*np.sqrt(1+B*h*h)
        if fh>7000: break
        a=np.exp(-h*(1.05-.75*br))*(1 if h>1 else 1.15)*abs(np.sin(np.pi*h*.127))/.39/(1+(fh/2600)**2)
        d=long/(1+.42*(h-1)); 
        for det,g in((-.35,.5),(.4,.5)):
            fd=fh*2**(det/1200); y+=a*g*np.sin(2*np.pi*fd*t+rng.uniform(0,.5))*(.72*np.exp(-t*4.2/d)+.28*np.exp(-t*1.5/d))
    y*=1-np.exp(-t/.006)
    th=rng.standard_normal(n)*np.exp(-t/.022); y+=sosfilt(butter(2,[90,420],'band',fs=SR,output='sos'),th)*.10
    r=np.clip((t-hold)/.55,0,1); y*=.5+.5*np.cos(np.pi*r)
    m=min(400,n); y[-m:]*=np.linspace(1,0,m); return y*br**1.5
lev={0:.62,1:.95,2:1.0,3:.6}
for s,e,c,k,v in N:
    v=max(18,min(100,v)); bar=np.floor(s/4+.02)*4+4        # pedal: ring to the end of the bar
    hold=max(max(e,bar)-s,.4)*spb; y=tone(k,v,hold)*lev[c]; i=max(0,int(s*spb*SR)+int(.15*SR)); y=y[:T-i]
    p=np.clip((k-62)/60,-.35,.35); dry[0,i:i+len(y)]+=y*np.cos((p+.5)*np.pi/2); dry[1,i:i+len(y)]+=y*np.sin((p+.5)*np.pi/2)
n=int(3.2*SR); t=np.arange(n)/SR; wet=[]
for ch in range(2):
    ir=rng.standard_normal(n)*np.exp(-t*2.1)*(1-np.exp(-t/.02)); ir=sosfilt(butter(1,[180,3000],'band',fs=SR,output='sos'),ir); ir/=np.sqrt((ir**2).sum()); wet.append(fftconvolve(dry[ch],ir)[:T])
x=dry+.30*np.array(wet); x=sosfilt(butter(1,6500,fs=SR,output='sos'),x); x=sosfilt(butter(2,30,'high',fs=SR,output='sos'),x)
x/=np.abs(x).max(); x=np.tanh(x*1.25)/np.tanh(1.25)*.84; f=int(4*SR); x[:,-f:]*=np.cos(np.linspace(0,np.pi/2,f))**2
wavfile.write('Quadraphase-mekani-klavir.wav',SR,(x.T*32767).astype(np.int16))
r=lambda z:20*np.log10(np.sqrt((z**2).mean())+1e-9)
print(len(N),'notes',T/SR,'s','peak',abs(x).max(),'rms',r(x),[round(r(x[:,int(i*SR):int((i+10)*SR)]),1) for i in range(0,95,10)],'max jump',abs(np.diff(x)).max())
X=np.abs(np.fft.rfft(x[0]))**2; fr=np.fft.rfftfreq(T,1/SR); print('energy >2k %.4f <100 %.3f'%(X[fr>2000].sum()/X.sum(),X[fr<100].sum()/X.sum()))
print(sorted({k for *_,k,_ in N}))
