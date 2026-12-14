"""Measure off-harmonic energy in coherent stationary raw stereo probes. Requires numpy."""
import csv,sys,pathlib
import numpy as np
w=csv.writer(sys.stdout,lineterminator='\n'); w.writerow(['rate','wave','bin','hz','off_harmonic_db'])
for p in sorted(pathlib.Path(sys.argv[1]).glob('alias-*.f32')):
    _,rate,wave,k=p.stem.split('-');rate,wave,k=map(int,(rate,wave,k));x=np.fromfile(p,dtype='<f4').reshape(-1,2).mean(axis=1);N=len(x)
    power=np.abs(np.fft.rfft(x.astype(float)))**2; mask=np.ones(len(power),bool);mask[0]=False;mask[k::k]=False
    db=10*np.log10(max(power[mask].sum(),1e-300)/max(power[~mask].sum()-power[0],1e-300))
    w.writerow([rate,wave,k,round(k*rate/N,6),round(db,3)])
