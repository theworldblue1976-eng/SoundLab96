"""Opt-in local WAV slicing + Re-Pitch. No auto-approval, no license inference.
Requires NumPy/SciPy. Metadata is operator-supplied; this is not legal verification.
"""
import argparse, hashlib, json, math, pathlib, wave
from fractions import Fraction
import numpy as np
from scipy.io import wavfile
from scipy.signal import resample_poly

DESTINATIONS={"private-audition","commercial-song","preset-pack"}
def transform(source,output,authorization,*,destination="private-audition",start=0,end=None,onset=None,source_bpm=120,target_bpm=120,root_midi=None,fine_cents=0,fade_ms=1):
    source,output=pathlib.Path(source).resolve(),pathlib.Path(output).resolve()
    meta_path=output.with_suffix(output.suffix+".json")
    if output==source or output.exists() or meta_path.exists():raise ValueError("destination must be new")
    if destination not in DESTINATIONS:raise ValueError("unsupported destination")
    if not isinstance(authorization,dict) or not all(isinstance(authorization.get(k),str) and authorization[k].strip() for k in ("source","license","acquisition","sha256")):
        raise ValueError("authorization metadata incomplete")
    destinations=authorization.get("destinations")
    if type(destinations) is not list or not all(type(v) is str and v in DESTINATIONS for v in destinations):
        raise ValueError("invalid destination authorization list")
    if authorization["license"].strip().lower() in {"unknown","pending","unverified"} or authorization.get("review")!="authorized" or destination not in destinations:
        raise ValueError("destination not explicitly authorized")
    sha=hashlib.sha256(source.read_bytes()).hexdigest()
    if sha!=authorization["sha256"]:raise ValueError("source hash mismatch")
    sr,raw=wavfile.read(source)
    if not 8000<=sr<=192000 or raw.ndim not in (1,2) or (raw.ndim==2 and raw.shape[1] not in (1,2)):raise ValueError("unsupported WAV")
    if raw.dtype.kind=="i":x=raw.astype(np.float64)/(2**(raw.dtype.itemsize*8-1))
    elif raw.dtype.kind=="u" and raw.dtype.itemsize==1:x=(raw.astype(np.float64)-128)/128
    elif raw.dtype.kind=="f":x=raw.astype(np.float64)
    else:raise ValueError("unsupported PCM")
    if not np.all(np.isfinite(x)) or np.max(np.abs(x),initial=0)>1:raise ValueError("invalid input amplitude")
    end=len(x) if end is None else end;onset=start if onset is None else onset
    if not all(type(v) is int for v in (start,end,onset)) or not 0<=start<=onset<end<=len(x):raise ValueError("invalid frame/onset bounds")
    if not all(type(v) in (int,float) and math.isfinite(v) for v in (source_bpm,target_bpm,fine_cents,fade_ms)) or not 30<=source_bpm<=400 or not 30<=target_bpm<=400 or not 0<=fade_ms<=20 or not -100<=fine_cents<=100:
        raise ValueError("invalid transform values")
    if root_midi is not None and (type(root_midi) is not int or not 0<=root_midi<=127):raise ValueError("invalid MIDI root")
    ratio=target_bpm/source_bpm
    if not .25<=ratio<=4:raise ValueError("ratio outside supported range")
    fraction=Fraction(1/ratio).limit_denominator(10000);actual=fraction.denominator/fraction.numerator
    if abs(1200*math.log2(actual/ratio))>.1:raise ValueError("ratio approximation too coarse")
    y=resample_poly(x[start:end],fraction.numerator,fraction.denominator,axis=0)
    # Do not silently normalize or fade through a declared onset. A leading fade is
    # limited to available pre-onset samples; fade-out is short and explicit.
    offset=(onset-start)/actual
    fade=max(0,min(int(round(fade_ms*sr/1000)),len(y)//2))
    leading=min(fade,int(math.floor(offset)))
    if leading:
        curve=np.linspace(0,1,leading,endpoint=False);y[:leading]*=curve if y.ndim==1 else curve[:,None]
    if fade:
        curve=np.linspace(1,0,fade);y[-fade:]*=curve if y.ndim==1 else curve[:,None]
    peak=float(np.max(np.abs(y),initial=0))
    if peak>=1:raise ValueError("transform overshoot; explicitly adjust source gain first")
    # Write actual 24-bit PCM (no dither/normalization) with a new hash.
    pcm=np.rint(y*8388607).astype(np.int32).reshape(-1)
    packed=np.stack((pcm&255,(pcm>>8)&255,(pcm>>16)&255),axis=1).astype(np.uint8)
    output.parent.mkdir(parents=True,exist_ok=True)
    with wave.open(str(output),"wb") as f:
        f.setnchannels(1 if y.ndim==1 else y.shape[1]);f.setsampwidth(3);f.setframerate(sr);f.writeframes(packed.tobytes())
    cents=1200*math.log2(actual)
    result={"schema":"soundlab96.sample-transform.v2","source_sha256":sha,"output_sha256":hashlib.sha256(output.read_bytes()).hexdigest(),
            "authorization":authorization,"destination":destination,"status":"audition-required-not-auto-approved",
            "source_frames":[start,end],"source_onset_frame":onset,"source_rate":sr,"output_rate":sr,"output_frames":len(y),
            "source_bpm":source_bpm,"target_bpm":target_bpm,"requested_ratio":ratio,"actual_ratio":actual,"resample_up":fraction.numerator,"resample_down":fraction.denominator,
            "pitch_change_cents":cents,"effective_midi":None if root_midi is None else root_midi+(fine_cents+cents)/100,
            "onset_offset_frames":offset,"onset_offset_ms":1000*offset/sr,"onset_rounded_frame":int(round(offset)),
            "leading_fade_frames":leading,"trailing_fade_frames":fade,"peak":peak,
            "groove_policy":"retain source onset offset; no swing, stretch or automatic quantization added; not approval"}
    meta_path.write_text(json.dumps(result,indent=2)+"\n",encoding="utf-8")
    return result
def main():
    p=argparse.ArgumentParser();p.add_argument("source");p.add_argument("output");p.add_argument("authorization")
    p.add_argument("--destination",choices=sorted(DESTINATIONS),default="private-audition")
    p.add_argument("--start",type=int,default=0);p.add_argument("--end",type=int);p.add_argument("--onset",type=int)
    p.add_argument("--source-bpm",type=float,required=True);p.add_argument("--target-bpm",type=float,required=True)
    p.add_argument("--root-midi",type=int);p.add_argument("--fine-cents",type=float,default=0);p.add_argument("--fade-ms",type=float,default=1)
    a=p.parse_args()
    print(json.dumps(transform(a.source,a.output,json.loads(pathlib.Path(a.authorization).read_text()),destination=a.destination,start=a.start,end=a.end,onset=a.onset,source_bpm=a.source_bpm,target_bpm=a.target_bpm,root_midi=a.root_midi,fine_cents=a.fine_cents,fade_ms=a.fade_ms),indent=2))
if __name__=="__main__":main()
