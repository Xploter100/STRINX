# STRINX - preparacion de las grabaciones reales (violin, viola, chelo; 4 cuerdas al aire cada uno).
# Uso:  python3 build_assets.py  <carpeta_con_los_m4a>  <carpeta_de_salida_Assets>
# Pasos por nota: recorte -> tono (YIN) -> aplanado del nivel -> busqueda del mejor bucle (continuidad de FASE, nivel igual en las ventanas
# que se mezclan, bucle lo mas largo posible) -> normalizacion a -20 dBFS RMS -> FLAC 16 bit estereo + metadatos.
import numpy as np, json, os, subprocess, sys, glob
from scipy.io import wavfile
SRC=sys.argv[1] if len(sys.argv)>1 else '/mnt/user-data/uploads'
OUT=sys.argv[2] if len(sys.argv)>2 else '/mnt/user-data/outputs/STRINX/Assets'
TMP='/tmp/strinx_raw'; os.makedirs(TMP,exist_ok=True); os.makedirs(OUT,exist_ok=True)
FILES={'cello':'iker_-_Chelo_*.m4a','violin':'iker_-_Violin_*.m4a','viola':'iker_-_viola_*.m4a'}
INST={'violin':(180,1400),'viola':(120,900),'cello':(55,500)}

def yin_f0(x,sr,fmin,fmax):
    tmin=int(sr/fmax); tmax=int(sr/fmin); n=len(x)-tmax
    d=np.zeros(tmax+1)
    for tau in range(1,tmax+1):
        df=x[:n]-x[tau:tau+n]; d[tau]=np.dot(df,df)
    cm=np.cumsum(d[1:]); cmnd=np.ones(tmax+1); cmnd[1:]=d[1:]*np.arange(1,tmax+1)/np.maximum(cm,1e-12)
    for tau in range(tmin,tmax):
        if cmnd[tau]<0.15:
            while tau+1<tmax and cmnd[tau+1]<cmnd[tau]: tau+=1
            a,b,c=cmnd[tau-1],cmnd[tau],cmnd[tau+1]; den=(a-2*b+c); off=0.5*(a-c)/den if den!=0 else 0
            return sr/(tau+off)
    return 0.0
def rms_env(m,sr,win_s=0.06):
    w=int(sr*win_s)|1; k=np.ones(w)/w; return np.sqrt(np.convolve(m**2,k,mode='same')+1e-14)
def smooth(v,n):
    k=np.hanning(n); k/=k.sum(); return np.convolve(np.pad(v,(n//2,n//2),mode='edge'),k,mode='valid')[:len(v)]
def find_notes(x,sr):
    m=np.abs(x).max(axis=1); idx=np.where(m>1e-6)[0]; gaps=np.where(np.diff(idx)>int(0.15*sr))[0]
    starts=[idx[0]]+[idx[g+1] for g in gaps]; ends=[idx[g] for g in gaps]+[idx[-1]]
    return [(s,e+1) for s,e in zip(starts,ends) if e-s>sr*0.5]
def nc(u,v): return np.dot(u,v)/(np.sqrt(np.dot(u,u)*np.dot(v,v))+1e-12)

meta={}
for name,(fmin,fmax) in INST.items():
    src=glob.glob(os.path.join(SRC,FILES[name]))[0]; wav=f'{TMP}/{name}.wav'
    subprocess.run(['ffmpeg','-v','error','-y','-i',src,'-c:a','pcm_f32le',wav],check=True)
    sr,raw=wavfile.read(wav); x=np.clip(raw.astype(np.float64),-1,1)
    notes=find_notes(x,sr); assert len(notes)==4,(name,len(notes))
    meta[name]={'sampleRate':int(sr),'notes':[]}
    for k,(s0,e0) in enumerate(notes):
        seg=x[s0:e0].copy(); m=seg.mean(axis=1); n=len(m); env=rms_env(m,sr)
        a_,b_=int(0.5*sr),min(n-int(0.2*sr),int(1.7*sr)); w=int(sr*0.08)
        f0s=[f for f in (yin_f0(m[p:p+w],sr,fmin,fmax) for p in range(a_,b_-w,int(sr*0.04))) if f>0]; f0=float(np.median(f0s))
        edb=20*np.log10(env+1e-12); peakdb=edb.max()
        rise=int(np.argmax(edb>peakdb-2.5)); endlim=int(np.where(edb>peakdb-6.0)[0][-1])
        reg=(max(rise+int(0.08*sr),int(0.30*sr)),max(endlim-int(0.05*sr),rise+int(0.9*sr))); reg=(reg[0],min(reg[1],n-int(0.12*sr)))
        tgt=np.median(env[reg[0]:reg[1]]); g=np.clip(tgt/env,0.4,2.5); g=smooth(g,int(0.20*sr))
        ramp=np.ones(n); r0=max(0,reg[0]-int(0.25*sr)); ramp[r0:reg[0]]=np.linspace(0,1,reg[0]-r0); ramp[:r0]=0
        seg*=(1+(g-1)*ramp)[:,None]; m=seg.mean(axis=1)
        per=sr/f0; W=int(max(4*per,0.03*sr)); Xf=int(min(0.10*sr,max(3*per,0.05*sr))); span=reg[1]-reg[0]
        Ls_lo=reg[0]+Xf; Ls_hi=reg[0]+int(0.45*span); Le_lo=reg[0]+int(0.60*span); Le_hi=reg[1]
        best=(-9,None,None,0)
        for Le in range(Le_lo,Le_hi,max(1,int(per/2))):
            if Le+W>=n: continue
            ref_post=m[Le:Le+W]; ref_pre=m[Le-Xf:Le]; e_post=np.dot(ref_post,ref_post)+1e-12; e_pre=np.dot(ref_pre,ref_pre)+1e-12
            for Ls in range(Ls_lo,Ls_hi,max(1,int(per/6))):
                cp=m[Ls:Ls+W]; cq=m[Ls-Xf:Ls]
                c=min(nc(ref_pre,cq),nc(ref_post,cp))
                lv=max(abs(10*np.log10(e_pre/(np.dot(cq,cq)+1e-12))),abs(10*np.log10(e_post/(np.dot(cp,cp)+1e-12))))
                score=c+0.45*(Le-Ls)/max(1,span)-0.30*lv
                if score>best[0]: best=(score,Ls,Le,c)
        _,Ls,Le,corr=best
        rho=float(max(0.0,nc(m[Le-Xf:Le],m[Ls-Xf:Ls])))
        out=seg[:min(n,Le+int(0.06*sr))]
        rl=np.sqrt(np.mean(out[Ls:Le]**2)); gnorm=10**(-20/20)/rl; out=out*gnorm
        pkv=np.abs(out).max()
        if pkv>0.98: out*=0.98/pkv; gnorm*=0.98/pkv
        tmpw=f'{TMP}/{name}_{k}.wav'; wavfile.write(tmpw,int(sr),(out*32767).astype(np.int16))
        subprocess.run(['ffmpeg','-v','error','-y','-i',tmpw,'-c:a','flac','-compression_level','8',f'{OUT}/{name}_{k}.flac'],check=True)
        meta[name]['notes'].append(dict(file=f'{name}_{k}.flac',f0=round(f0,3),midi=round(69+12*np.log2(f0/440)),length=int(len(out)),loopStart=int(Ls),loopEnd=int(Le),xfade=int(Xf),
                                         loopCorr=round(float(corr),3),rho=round(rho,3),gainNorm=round(float(gnorm),4),attackSamples=int(rise)))
        print(f"{name} cuerda {k+1}: f0={f0:.2f} midi={meta[name]['notes'][-1]['midi']} dur={len(out)/sr:.2f}s bucle {Ls/sr:.2f}-{Le/sr:.2f}s ({(Le-Ls)/sr:.2f}s) corr={corr:.3f} rho={rho:.3f}")
json.dump(meta,open(f'{OUT}/strinx_meta.json','w'),indent=1)
