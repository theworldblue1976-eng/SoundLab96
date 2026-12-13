"""Offline rule-based sound design. Never call from an audio callback."""
import hashlib,json,math,random,subprocess,tempfile,wave,struct,statistics
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1]
GROUPS={'oscillators':(0,1,3,4,13,15),'filter':(2,5,6,7,12),'envelopes':(8,9,10,11),'modulation':(16,17),'gain':(14,)}
ROLES={'bass':['rolling','deep','offbeat'],'chords':['stab','warm_saw','classic_saw'],'lead':['classic_saw','warm_saw','dutch','dark','supersaw'],'arpeggio':['arp','pluck'],'pad':['pad','strings'],'acid':['acid'],'details':['pluck','arp','hoover_candidate']}
FIELDS='wave unison mode detune sub cut res drive attack decay sustain release env width gain pw mono glide'.split()
def library():return {x['id'][5:]:x['parameters'] for x in json.loads((ROOT/'Presets/factory.json').read_text())}
def variant(base,role,character,amount,seed,locks=()):
    if not 0<=amount<=1 or role not in ROLES:raise ValueError('invalid variation request')
    if set(locks)-GROUPS.keys():raise ValueError('unknown lock')
    p=list(base);rng=random.Random(seed);locked={i for g in locks for i in GROUPS[g]}
    def setp(i,v,lo,hi):
        if i not in locked:p[i]=round(max(lo,min(hi,v)),6)
    def scale(i,lo,hi):setp(i,p[i]*2**(rng.uniform(-1,1)*amount),lo,hi)
    for i,lo,hi in [(5,120,8000),(8,.002,1.4),(9,.06,2),(11,.035,2.4),(3,0,30),(7,.7,2.5)]:scale(i,lo,hi)
    setp(6,p[6]+rng.uniform(-.2,.2)*amount,0,.95);setp(12,p[12]+rng.uniform(-.8,.8)*amount,0,4)
    setp(10,p[10]+rng.uniform(-.2,.2)*amount,.04,.96)
    if character=='dark':setp(5,p[5]*2**(-amount),120,8000)
    if character=='warm':setp(7,p[7]*(1+.25*amount),.7,2.5)
    if character=='wide' and role not in ('bass','acid'):setp(13,p[13]+.25*amount,0,1)
    if role in ('bass','acid'):setp(13,0,0,0);setp(1,1,1,1);setp(16,1,1,1)
    if role=='pad':setp(8,p[8],.25,1.4);setp(11,p[11],.6,2.4)
    if role in ('arpeggio','details'):setp(8,p[8],.002,.08);setp(11,p[11],.035,.35)
    return p

def measure(exe,p,role):
    with tempfile.TemporaryDirectory() as td:
        d=Path(td);(d/'bank').write_text((' '.join(map(str,p))+'\n')*8);note=40 if role in ('bass','acid') else 57
        (d/'events').write_text(f'0 0 9 {note} 96\n24000 0 8 {note} 0\n');subprocess.run([str(exe),'48000',str(d/'bank'),str(d/'events'),str(d/'out.wav')],check=True,capture_output=True)
        with wave.open(str(d/'out.wav')) as w:raw=w.readframes(w.getnframes())
        x=struct.unpack('<'+'h'*(len(raw)//2),raw);m=[(x[i]+x[i+1])/65536 for i in range(0,48000,2)];rms=math.sqrt(statistics.fmean(a*a for a in m));peak=max(abs(a) for a in x)/32768;dc=statistics.fmean(m);rough=math.sqrt(statistics.fmean((b-a)**2 for a,b in zip(m,m[1:])))/max(rms,1e-8);return {'rms':rms,'peak':peak,'dc':dc,'spectral_proxy':rough,'hash':hashlib.sha256(raw).hexdigest()}

def generate(exe,role,character='warm',amount=.6,seed=96,base_name=None,locks=(),count=8):
    lib=library();rng=random.Random(seed);out=[];seen=set()
    for i in range(count):
        name=base_name or rng.choice(ROLES[role]);p=variant(lib[name],role,character,amount,rng.randrange(2**32),locks);m=measure(exe,p,role)
        if m['hash'] in seen or not .001<m['rms']<.35 or m['peak']>.9 or abs(m['dc'])>.02:continue
        seen.add(m['hash']);score=-abs(math.log(max(m['rms'],.0001)/.045))-.5*max(0,m['spectral_proxy']-.8)
        out.append({'id':'sl96-var-'+m['hash'][:16],'base':name,'role':role,'character':character,'parameters':p,'metrics':m,'score':score,'validation':'numerical only','provenance':'rule-generated original'})
    return sorted(out,key=lambda a:a['score'],reverse=True)

def sound_match(seed=96,locked=None):
    # Heuristic baseline; no MIDI changes. Score complementary parameter ranges, not measured masking.
    locked=locked or {};rng=random.Random(seed);lib=library();out={}
    for role,choices in ROLES.items():
        if role in locked:out[role]=locked[role];continue
        options=list(choices);rng.shuffle(options)
        if role=='lead' and out.get('chords')=='warm_saw':options.sort(key=lambda n:lib[n][1]>3)
        if role=='pad':options.sort(key=lambda n:lib[n][5])
        if role=='details':options.sort(key=lambda n:lib[n][11])
        out[role]=options[0]
    return out
