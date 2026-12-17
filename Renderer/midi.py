"""SMF format 0/1 PPQ -> sample-aligned event stream; no dependencies."""
import struct,sys
from pathlib import Path

def vlq(b,i):
    n=0
    for _ in range(4):
        x=b[i];i+=1;n=(n<<7)|(x&127)
        if x<128:return n,i
    raise ValueError('invalid VLQ')

def parse(path,rate,include_tempo=False,metadata=None):
    b=Path(path).read_bytes(); assert b[:4]==b'MThd'
    size=struct.unpack_from('>I',b,4)[0];fmt,tracks,ppq=struct.unpack_from('>HHH',b,8)
    if fmt not in (0,1) or not 0<ppq<32768:raise ValueError('only SMF 0/1 PPQ')
    i=8+size; all_events=[]; signatures=[]
    for tr in range(tracks):
        if b[i:i+4]!=b'MTrk':raise ValueError('track header')
        n=struct.unpack_from('>I',b,i+4)[0];t=b[i+8:i+8+n];i+=8+n;j=tick=0;running=None
        while j<len(t):
            dt,j=vlq(t,j);tick+=dt;s=t[j]
            if s>=128:j+=1;running=s if s<240 else None
            else:
                if running is None:raise ValueError('running status')
                s=running
            if s==255:
                kind=t[j];j+=1;ln,j=vlq(t,j);payload=t[j:j+ln];j+=ln
                if kind==81 and ln==3:all_events.append((tick,tr,j,0,int.from_bytes(payload,'big'),0,0))
                if kind==88 and ln==4:
                    if not payload[0] or payload[1]>7:raise ValueError('invalid time signature')
                    signatures.append((tick,tr,j,payload[0],2**payload[1]))
                if kind==47:break
            elif s in (240,247):ln,j=vlq(t,j);j+=ln
            elif s<240:
                typ=s>>4;ch=s&15;a=t[j];j+=1;v=0
                if typ not in (12,13):v=t[j];j+=1
                if typ in (8,9,11,14):all_events.append((tick,tr,j,typ,ch,a,v))
            else:raise ValueError('unsupported system event')
    tempo=500000;last=0;elapsed=0;out=[(0,0,15,tempo,0)] if include_tempo and not any(x[0]==0 and x[3]==0 for x in all_events) else []
    ticks=[0]*len(out)
    for tick,tr,j,typ,ch,a,v in sorted(all_events):
        elapsed+=(tick-last)*tempo;last=tick
        if typ==0:
            if not ch:raise ValueError('zero tempo')
            tempo=ch
            if include_tempo:
                out.append((round(elapsed*rate/(ppq*1000000)),0,15,tempo,0));ticks.append(tick)
        else:
            out.append((round(elapsed*rate/(ppq*1000000)),ch,typ,a,v));ticks.append(tick)
    if metadata is not None:
        meter={0:(4,4)}
        for tick,tr,j,num,den in sorted(signatures):meter[tick]=(num,den)
        metadata.update(ppq=ppq,ticks=ticks,time_signatures=[[t,*v] for t,v in sorted(meter.items())])
    return out
if __name__=='__main__':
    for e in parse(sys.argv[1],int(sys.argv[2])):print(*e)
