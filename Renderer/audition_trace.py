"""Private AUDITION110 trace. Trigger evidence is not proof of audible contribution."""
import hashlib
import json
import math
import os
import tempfile
from fractions import Fraction
from pathlib import Path


def sha(path):
    h=hashlib.sha256()
    with Path(path).open("rb") as f:
        for chunk in iter(lambda:f.read(1024*1024),b""):h.update(chunk)
    return h.hexdigest()


def validate_context(context):
    if not isinstance(context,dict) or not all(isinstance(context.get(k),str) and context[k].strip() for k in ("trackId","style")):
        raise ValueError("trace requires trackId and style")
    seed=context.get("seed")
    if type(seed) is not int and not (isinstance(seed,str) and seed.strip()):
        raise ValueError("trace requires actual generator seed")
    if not context["trackId"].startswith("LAB96-"+context["style"]+"-"):
        raise ValueError("track/style mismatch")


def locate(tick,ppq,signatures):
    """1-based bar and beat; a time signature change starts a new bar."""
    bar=1;start=0;num=4;den=4
    for at,n,d in signatures:
        if at>tick:break
        length=Fraction(ppq*4*num,den)
        bar+=math.ceil(Fraction(at-start)/length)
        start=at;num=n;den=d
    beat_length=Fraction(ppq*4,den)
    offset=Fraction(tick-start)/beat_length
    return bar+int(offset//num),float(offset%num+1)


def build_trace(context,audit,events,metadata,mapping,rate,bank,active,config,binary,midi,profile):
    validate_context(context)
    if len(events)!=len(metadata["ticks"]):raise ValueError("event/tick count mismatch")
    if any(type(ch) is not int or not 0<=ch<8 for ch in mapping.values()):
        raise ValueError("trace requires native role mapping 0..7")
    ppq=metadata["ppq"];signatures=metadata["time_signatures"]
    notes={};native=[];unmapped=[]
    for event,tick in zip(events,metadata["ticks"]):
        frame,source_ch,typ,a,b=event
        if typ!=15 and source_ch not in mapping:
            if typ==9 and b:unmapped.append({"tick":tick,"sourceChannel":source_ch,"note":a})
            continue
        ch=0 if typ==15 else mapping[source_ch]
        native.append([frame,ch,typ,a,b])
        if typ!=9 or not b:continue
        binding=audit["drums"].get(str(a)) if ch==7 else audit["parts"].get(str(ch))
        if binding is None:raise ValueError("unbound triggered note: "+str((ch,a,tick)))
        ident=binding["presetId"]
        if ident not in active:raise ValueError("archived/rejected triggered preset: "+ident)
        key=(ident,ch,a if ch==7 else None)
        if key not in notes:
            notes[key]={"presetId":ident,"role":binding["role"],"channel":ch,"drumNote":a if ch==7 else None,"binding":binding,"noteOns":[],"audible":None}
        bar,beat=locate(tick,ppq,signatures)
        notes[key]["noteOns"].append({"tick":tick,"frame":frame,"seconds":frame/rate,"bar":bar,"beat":beat,"note":a,"velocity":b,"sourceChannel":source_ch})
    if unmapped:raise ValueError("unmapped note-ons in audition trace: "+str(unmapped[:8]))
    if not notes:raise ValueError("no triggered instruments")
    # Full bank contains the actual native parameters and global insert/send options.
    # It may contain private absolute asset paths; never publish this file to GitHub.
    events_text="".join(" ".join(map(str,e))+"\n" for e in native)
    return {"schema":"soundlab96.audition-trace.v1","scope":"triggered notes, not audible review; private data",
            "context":context,"rate":rate,"ppq":ppq,"timeSignatures":signatures,"channelMap":mapping,
            "soundRendererSha256":sha(binary),"midiSha256":sha(midi),"bankSha256":hashlib.sha256(bank.encode()).hexdigest(),
            "eventStreamSha256":hashlib.sha256(events_text.encode()).hexdigest(),"bank":bank,"nativeEvents":native,
            "config":config,"profile":profile,"bindings":audit,"usage":list(notes.values()),
            "soundDrumSeed":96,"renderVerified":False}


def finish_trace(trace,path,out,stems,stdout):
    trace["outputSha256"]=sha(out)
    trace["stemsSha256"]={str(i):sha(str(stems)+str(i)+".wav") for i in range(1,9)} if stems else {}
    trace["nativeDiagnostics"]=stdout
    # Successful process/WAV checks alone are not full integration or audibility certification.
    trace["exportSucceeded"]=True
    path=Path(path).resolve()
    with tempfile.NamedTemporaryFile(mode="w",encoding="utf-8",dir=path.parent,delete=False) as f:
        temp=Path(f.name)
        try:
            json.dump(trace,f,ensure_ascii=False,indent=2,allow_nan=False);f.write("\n")
        except Exception:
            temp.unlink(missing_ok=True);raise
    try:os.replace(temp,path)
    finally:temp.unlink(missing_ok=True)
