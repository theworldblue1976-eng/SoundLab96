"""Dynamic high-rate diagnostic for the noise-free calibrated kick/PM subset.
Residual includes discretization, filter and saturation response, not pure aliasing.
"""
import csv,math,pathlib,sys
from fractions import Fraction
import numpy as np
from scipy.signal import resample_poly
def main():
 if len(sys.argv)!=3:raise SystemExit("usage: v2_rate_diagnostic.py probe_dir output.csv")
 d=pathlib.Path(sys.argv[1]);rows=[]
 for ref in sorted(d.glob("*-192000.f32")):
  ident,rate,_=ref.stem.rsplit("-",2);rate=int(rate);hi=np.fromfile(ref,dtype="<f4").astype(float)
  x=np.fromfile(d/f"{ident}-{rate}-{rate}.f32",dtype="<f4").astype(float)
  spec=np.abs(np.fft.rfft(hi))**2;freq=np.fft.rfftfreq(len(hi),1/192000)
  above=float(spec[freq>=rate/2].sum()/max(spec.sum(),1e-30))
  q=Fraction(rate,192000);y=resample_poly(hi,q.numerator,q.denominator)[:len(x)]
  n=min(len(x),len(y));best=(float("inf"),0,1.)
  for lag in range(-8,9):
   a=x[max(0,lag):min(n,n+lag)];b=y[max(0,-lag):min(n,n-lag)]
   g=float(np.dot(a,b)/max(np.dot(b,b),1e-30));error=float(np.linalg.norm(a-b*g)/max(np.linalg.norm(a),1e-30))
   if error<best[0]:best=(error,lag,g)
  rows.append(dict(id=ident,rate=rate,reference_rate=192000,reference_energy_above_target_nyquist_db=10*math.log10(max(above,1e-30)),aligned_residual_db=20*math.log10(max(best[0],1e-15)),alignment_samples=best[1],gain_match=best[2]))
 assert len(rows)==18,len(rows)
 with pathlib.Path(sys.argv[2]).open("w",newline="") as f:
  w=csv.DictWriter(f,fieldnames=list(rows[0]));w.writeheader();w.writerows(rows)
if __name__=="__main__":main()
