"""Component stress diagnostics. Requires NumPy and SciPy; no alias certification."""
import argparse, csv, subprocess, tempfile
from pathlib import Path
import numpy as np
from scipy.signal import resample_poly, firwin, fftconvolve

def main():
    p=argparse.ArgumentParser();p.add_argument('binary');p.add_argument('out');a=p.parse_args()
    binary=str(Path(a.binary).resolve());rows=[]
    with tempfile.TemporaryDirectory() as td:
        path=Path(td)/'probe.raw'
        def render(mode,rate,target,f):
            subprocess.run([binary,mode,str(rate),str(target),str(f),str(path)],check=True)
            x=np.fromfile(path,dtype=np.float64)
            if len(x)!=2*rate or not np.isfinite(x).all():raise ValueError('bad native probe')
            return x
        def ratio_db(x,y):
            return float(10*np.log10(max(np.mean(x*x),1e-300)/max(np.mean(y*y),1e-300)))
        for rate in (44100,48000,96000):
            # Exact coherent FFT bins: count all energy outside the odd harmonics
            # that fit below Nyquist. Aliases coincident with legal bins are invisible.
            for mode in ('naive','drive'):
                x=render(mode,rate,rate,7000)[rate:]
                power=abs(np.fft.rfft(x))**2;power[1:-1]*=2
                legal=np.zeros(len(power),bool)
                for hz in range(7000,rate//2,14000):legal[hz]=True
                db=float(10*np.log10(max(power[~legal].sum(),1e-300)/power.sum()))
                rows.append(dict(rate=rate,mode=mode,frequency=7000,metric='off_odd_harmonic_energy_db',value_db=db,peak=float(abs(x).max())))
            for mode,fs in [('pwm',(1000,4000,9000)),('pm',(440,1000,2500)),('dynamic-drive',(7000,))]:
                for f in fs:
                    x=render(mode,rate,rate,f)
                    hi=render(mode,8*rate,rate,f)
                    ref=resample_poly(hi,1,8,window=('kaiser',12.0))
                    if mode=='dynamic-drive':
                        # Fractional delay compensates nominal 4-sample stage delay.
                        freq=np.fft.rfftfreq(len(ref));ref=np.fft.irfft(np.fft.rfft(ref)*np.exp(-2j*np.pi*freq*3.5),n=len(ref))
                    # Compare the shared passband; trim edges and align physical time.
                    filt=firwin(1025,.8,window=('kaiser',12.0))
                    lo,stop=rate//4,rate*7//4
                    xf=fftconvolve(x,filt,mode='same')[lo:stop]
                    rf=fftconvolve(ref,filt,mode='same')[lo:stop]
                    db=ratio_db(xf-rf,rf)
                    rows.append(dict(rate=rate,mode=mode,frequency=f,metric='matched_reference_residual_db',value_db=db,peak=float(abs(x).max())))
    with open(a.out,'w',newline='') as f:
        w=csv.DictWriter(f,fieldnames=['rate','mode','frequency','metric','value_db','peak']);w.writeheader();w.writerows(rows)
    print(len(rows),'component diagnostics')
if __name__=='__main__':main()
