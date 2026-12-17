"""SoundLab96 offline integration: SMF -> eight-role WAV/stems.
No network, no dependencies. Sample candidates require explicit local approval.
"""
import argparse, hashlib, json, math, subprocess, tempfile
from pcm_publish import render_and_publish
from timing_profile_v8 import timing_profile
from audition_trace import build_trace, finish_trace, validate_context
from pathlib import Path
from midi import parse
from preset_policy import active_catalog, choose_default, curated_drums, CURATED, LEGACY

ROOT=Path(__file__).resolve().parents[1]
ROLES=("bass","chords","lead","arpeggio","pad","acid","details")
DEFAULT_DRUMS={36:"kick-club-96",38:"snare-dry-96",39:"clap-classic-club",42:"hat_closed-tight-metal",46:"hat_open-offbeat-silver",49:"crash-classic-96",57:"crash-bright-club",55:"reverse_crash-one-bar",52:"crash-dark-long",54:"crash-short-splash",80:"reverse_crash-one-beat",81:"reverse_crash-one-bar",82:"reverse_crash-two-bars",83:"reverse_crash-four-bars",84:"reverse_noise-silver-sweep",85:"reverse_noise-dark-vacuum",86:"reverse_snare-short-suck",87:"reverse_snare-long-suck",45:"tom-low-rave-tom",64:"conga-low-tribal",37:"rim-dry-rim",70:"shaker-soft-sand",56:"cowbell-analog-bell",75:"perc-laser-tom",51:"cymbal-short-ride-sketch",50:"tom-high-fill-tom",63:"conga-high-tribal",69:"shaker-tight-sand",76:"perc-metal-knock"}
def catalog(include_enc96=False):
    out={}
    for filename,typ in (("trance100_melodic.tsv","melodic"),("trance100_drums.tsv","drum"),("trance_transitions.tsv","drum"),("clean_melodic.tsv","melodic"),("clean_drums.tsv","drum")):
        for line in (ROOT/"Presets"/filename).read_text().splitlines():
            if not line.strip():continue
            role,name,params,extra=line.split("|")
            ident=role+"-"+name.lower().replace(" ","-")
            nums=[float(x) for x in params.split()]
            if typ=="melodic":
                if len(nums)!=18: raise ValueError(ident)
                for i in (0,1,2,16): nums[i]=int(nums[i])
                extra=[float(x) for x in extra.split()]
                candidate="tonal_bass" if role=="bass" else "tonal_mid"
            else:
                if len(nums)!=14: raise ValueError(ident)
                for i in (0,1,13): nums[i]=int(nums[i])
                candidate=extra if extra!="-" else None
            if ident in out: raise ValueError("duplicate "+ident)
            out[ident]={"id":ident,"role":role,"name":name,"type":typ,"parameters":nums,"fx":extra if typ=="melodic" else None,"sample_role":candidate,"status":"candidate","clean":filename.startswith("clean_")}
    if len(out)!=124: raise ValueError("expected 124 presets")
    if include_enc96:
        for name,schema in (("video01.json","soundlab96.enc96.candidates.v1"),("candidates.json","soundlab96.enc96.candidates.v1"),("acid_details.json","soundlab96.enc96.acid-details.v1"),("donk_bass.json","soundlab96.enc96.donk-bass.v1"),("v2_tonal.json","soundlab96.v2-tonal.v1")):
            enc=json.loads((ROOT/"Presets"/"ENC96"/name).read_text())
            if enc.get("schema")!=schema:raise ValueError("unsupported ENC96 catalog")
            for p in enc["presets"]:
                if p["id"] in out or p["type"]!="melodic" or len(p["parameters"])!=18 or len(p["voice_extension"])!=22 or len(p["fx"])!=2:raise ValueError("invalid ENC96 candidate")
                char=p.get("voice_character",[])
                if name=="acid_details.json" and len(char)!=12:raise ValueError("invalid voice character")
                if not all(type(v) in (int,float) and math.isfinite(v) for v in p["parameters"]+p["voice_extension"]+p["fx"]+char):raise ValueError("nonfinite ENC96 candidate")
                out[p["id"]]=p
        percussion=json.loads((ROOT/"Presets"/"ENC96"/"dark_percussion.json").read_text())
        if percussion.get("schema")!="soundlab96.dark-percussion.v1":raise ValueError("unsupported percussion catalog")
        for p in percussion["presets"]:
            if p["id"] in out or p["type"]!="drum" or len(p["parameters"])!=14 or p["replaces"] not in out:raise ValueError("invalid percussion candidate")
            if not all(type(v) in (int,float) and math.isfinite(v) for v in p["parameters"]):raise ValueError("nonfinite percussion candidate")
            if "drum_character" in p and (type(p["drum_character"]) is not int or not 1<=p["drum_character"]<=11):raise ValueError("invalid percussion model")
            if "profile_from" in p and p["profile_from"]!=p["replaces"]:raise ValueError("invalid percussion profile alias")
            out[p["id"]]=p
        calibrated=json.loads((ROOT/"Presets"/"ENC96"/"calibrated_drums.json").read_text())
        if calibrated.get("schema")!="soundlab96.calibrated-drums.v1":raise ValueError("unsupported calibrated drums catalog")
        for p in calibrated["presets"]:
            c=p.get("drum_calibration",[])
            if p["id"] in out or p["type"]!="drum" or len(p["parameters"])!=14 or len(c)!=11 or type(c[0]) is not int or not 1<=c[0]<=5:raise ValueError("invalid calibrated drum")
            if not all(type(v) in (int,float) and math.isfinite(v) for v in p["parameters"]+c):raise ValueError("nonfinite calibrated drum")
            out[p["id"]]=p
        sampledrums=json.loads((ROOT/"Presets"/"ENC96"/"sample_drums.json").read_text())
        if sampledrums.get("schema")!="soundlab96.sample-drums.v1":raise ValueError("unsupported private drum catalog")
        for p in sampledrums["presets"]:
            binding=p.get("sample_profile",{})
            if p["id"] in out or p["type"]!="drum" or len(p["parameters"])!=14 or not p.get("requires_sample"):raise ValueError("invalid private drum candidate")
            if not all(type(v) in (int,float) and math.isfinite(v) for v in p["parameters"]):raise ValueError("invalid drum parameters")
            if binding.get("preset")!=p["id"] or type(binding.get("sample_only")) is not bool or not isinstance(binding.get("sha256"),str) or len(binding["sha256"])!=64:raise ValueError("invalid private drum binding")
            out[p["id"]]=p
    return out
def v2_kit_catalog(catalogue=None):
    catalogue=catalogue if catalogue is not None else catalog(True)
    bank=json.loads((ROOT/"Presets"/"V2"/"kits.json").read_text())
    if bank.get("schema")!="soundlab96.v2.kits.v1":raise ValueError("unsupported V2 kit catalog")
    out={}
    for kit in bank["kits"]:
        ident=kit["id"]
        if ident in out or not ident.startswith("V2-KIT-"):raise ValueError("invalid kit ID")
        for note,patch in kit["drums"].items():
            if not note.isdigit() or not 0<=int(note)<=127 or patch not in catalogue or catalogue[patch]["type"]!="drum" or catalogue[patch].get("requires_sample"):raise ValueError("invalid kit binding")
        out[ident]=kit
    if len(out)!=9:raise ValueError("expected nine V2 kits")
    return out

def gate_catalog():
    out=[]
    for line in (ROOT/"DSP/GatePatterns.inc").read_text().splitlines():
        if not line.startswith("GATE("):continue
        ident,steps,beats,hold,swing,offset=json.loads("["+line[5:-1]+"]")
        out.append(dict(id=ident,index=len(out),steps=steps,step_beats=beats,hold=hold,swing=swing,stereo_steps=offset))
    if len(out)!=48 or len({p["id"] for p in out})!=48:raise ValueError("invalid gate catalog")
    return out

def load_assets(manifest,approvals):
    if not manifest or not approvals: return {}
    manifest=Path(manifest).resolve(); bank=json.loads(manifest.read_text())
    if bank.get("schema")!="lab96.sample_bank.v1":raise ValueError("unsupported manifest")
    approved=json.loads(Path(approvals).read_text())
    out={}
    for s in bank["samples"]:
        digest=s["sha256"]; a=approved.get(digest,{})
        if not isinstance(a,dict) or a.get("approved") is not True:continue
        if s.get("source_id")==9 or s["role_candidate"] not in ("tonal_bass","tonal_mid","kick_body","hat_open","hat_closed","clap_snare","perc_mid"):continue
        p=(manifest.parent/s["file"]).resolve()
        if not p.is_relative_to(manifest.parent):raise ValueError("path escape")
        if not p.is_file() or hashlib.sha256(p.read_bytes()).hexdigest()!=digest:raise ValueError("missing/changed approved asset: "+str(p))
        root=a.get("root",s.get("metrics",{}).get("midi_pitch_est"))
        if s["role_candidate"].startswith("tonal") and (not isinstance(root,int) or not 0<=root<=127):raise ValueError("approved tonal asset needs MIDI root")
        out[digest]={"path":p,"role":s["role_candidate"],"root":root,"loop":a.get("loop"),"sha256":digest}
    return out
def make_bank(config,assets,profile=None,audit=None,*,melodic_only=False):
    profile=profile or {}
    c=catalog(True); lines=[]; opts=[]; fxs=[]; used=[]
    policy=config.get("preset_policy",CURATED)
    if audit is not None:audit.update(parts={},drums={},kit_profile=config.get('kit_profile'),policy=policy)
    if policy not in (CURATED,LEGACY):raise ValueError("unknown preset_policy")
    def chosen(spec,typ,role=None):
        ident=spec["preset"] if isinstance(spec,dict) else spec
        p=c[ident]
        if isinstance(spec,str) and p.get("profile_from",ident) in profile: spec=profile[p.get("profile_from",ident)]
        if p["type"]!=typ or (role and p["role"]!=role):raise ValueError("wrong role: "+ident)
        if p.get("requires_sample"):
            binding=p["sample_profile"]
            keys=("layers","synth_gain") if typ=="melodic" else ("sha256","sample_only")
            if isinstance(spec,dict) and any(spec.get(k,binding[k])!=binding[k] for k in keys):
                raise ValueError("fixed private sample binding: "+ident)
            spec=binding
        return p, spec if isinstance(spec,dict) else {}
    def asset(digest,role):
        if digest not in assets or assets[digest]["role"]!=role:raise ValueError("sample not approved or role mismatch: "+str(digest))
        return assets[digest]
    for role,settings in config.get("eq",{}).items():
        i=(ROLES+("drums",)).index(role)+1
        bands=settings.get("bands",[])
        if len(bands)>5:raise ValueError("five EQ bands maximum")
        opts.append(f"eqlfo {i} {settings.get('lfo_hz',.4)} {settings.get('lfo_b_hz',.13)}")
        for slot,b in enumerate(bands,1):
            kind={"off":0,"hp":1,"low_shelf":2,"bell":3,"high_shelf":4,"lp":5}[b["type"]]
            opts.append(" ".join(map(str,["eq",i,slot,kind,b.get("hz",1000),b.get("gain_db",0),b.get("q",.70710678118),b.get("lfo_octaves",0),b.get("lfo_db",0),b.get("stereo_phase_deg",0),{"A":0,"B":1}[b.get("lfo","A")]])))
    for role,g in config.get("gate",{}).items():
        i=(ROLES+("drums",)).index(role)+1
        if not isinstance(g,dict) or set(g)-{"pattern","depth","step_beats","hold","swing","attack_ms","release_ms","stereo_steps","post_fx"}:raise ValueError("invalid gate config")
        pat=next((x for x in gate_catalog() if x["id"]==g.get("pattern","classic-offbeat")),None)
        if pat is None:raise ValueError("unknown gate pattern")
        vals=[g.get(k,pat.get(k,v)) for k,v in (("depth",0),("step_beats",.25),("hold",.82),("swing",0),("attack_ms",3),("release_ms",8),("stereo_steps",0),("post_fx",False))]
        if any(type(x) not in (int,float) or not math.isfinite(x) or not lo<=x<=hi for x,(lo,hi) in zip(vals[:6],[(0,1),(.0625,4),(.05,1),(0,.45),(.5,200),(.5,500)])):raise ValueError("invalid gate range")
        if type(vals[6])!=int or not 0<=vals[6]<len(pat["steps"]) or type(vals[7])!=bool:raise ValueError("invalid stereo or routing")
        vals[7]=int(vals[7])
        opts.append(" ".join(map(str,["gate",i,pat["index"],*vals])))
    for role,t in config.get("tape",{}).items():
        i=(ROLES+("drums",)).index(role)+1
        if not isinstance(t,dict) or set(t)-{"drive_db","tone","mix","output_db"}:raise ValueError("invalid tape config")
        vals=[t.get("drive_db",6),t.get("tone",.35),t.get("mix",0),t.get("output_db",0)]
        if any(type(x) not in (int,float) or not math.isfinite(x) or not lo<=x<=hi for x,(lo,hi) in zip(vals,[(0,18),(0,1),(0,1),(-12,6)])):raise ValueError("invalid tape range")
        opts.append(" ".join(map(str,["tape",i,*vals])))
    for role,wet in config.get("flanger",{}).items():
        opts.append(f"flanger {(ROLES+('drums',)).index(role)+1} {wet}")
    for role,beats in config.get("delay_beats",{}).items():
        if role in config.get("delay_seconds",{}):raise ValueError("choose delay_beats or delay_seconds")
        opts.append(f"delaybeats {(ROLES+('drums',)).index(role)+1} {beats}")
    parts=config.get("parts",{})
    for i,role in enumerate(ROLES,1):
        p,spec=chosen(parts.get(role,choose_default(c,role,policy)),"melodic",role)
        start=len(opts);asset_start=len(used)
        lines.append(" ".join(map(str,p["parameters"])))
        fxs.append(" ".join(map(str,p["fx"])))
        if p.get("voice_extension") is not None:opts.append(" ".join(map(str,["voiceext",i,*p["voice_extension"]])))
        if p.get("voice_character") is not None:opts.append(" ".join(map(str,["voicechar",i,*p["voice_character"]])))
        if p["clean"]:opts.append(f"quality {i} 1")
        vintage=config.get("vintage",{}).get(role,{})
        if vintage:
            hpf,chorus=vintage.get("hpf",0),vintage.get("chorus_mode",0)
            if type(hpf)!=int or not 0<=hpf<=3 or type(chorus)!=int or not 0<=chorus<=2:raise ValueError("invalid vintage settings")
            opts.append(f"vintage {i} {hpf} {chorus}")
        delay_time=config.get("delay_seconds",{}).get(role)
        if delay_time is not None:
            if not isinstance(delay_time,(int,float)) or not math.isfinite(delay_time) or not .01<=delay_time<=.99:raise ValueError("invalid delay seconds")
            opts.append(f"delaytime {i} {delay_time}")
        gain=spec.get("synth_gain",.7 if spec.get("layers") else 1)
        if not isinstance(gain,(int,float)) or not 0<=gain<=1:raise ValueError("invalid synth_gain")
        if gain!=1:opts.append(f"synthgain {i} {gain}")
        layers=spec.get("layers",[])
        if len(layers)>2:raise ValueError("two layers maximum")
        for slot,l in enumerate(layers,1):
            a=asset(l["sha256"],p["sample_role"]);root=a["root"]
            low,high=l.get("range",[max(0,root-12),min(127,root+12)])
            vl,vh=l.get("velocity",[1,127])
            opts.append(f"layer {i} {slot} {root} {low} {high} {vl} {vh} {l.get('gain',.35)} {l.get('cents',0)} {l.get('pan',0)} {json.dumps(str(a['path']),ensure_ascii=False)}")
            if a["loop"]:
                start,end,fade=a["loop"];opts.append(f"layerloop {i} {slot} {start} {end} {fade}")
            used.append(a["sha256"])
        if audit is not None:
            audit["parts"][str(i-1)]={"presetId":p["id"],"role":p["role"],"sourceRecord":p,"resolvedSpec":spec,"nativeParameters":lines[-1],"nativeFX":fxs[-1],"nativeOptions":opts[start:],"assetHashes":used[asset_start:]}
            audit["parts"][str(i-1)]["timingV8"]=timing_profile(audit["parts"][str(i-1)])
    lines.append(" ".join(map(str,[0,1,0,0,0,1000,0,1,.005,.1,0,.1,0,0,0,.5,0,.02])))
    fxs.append("0 0")
    opts+=["fx "+" ".join(fxs)]
    if melodic_only:
        # Keep the exact seven resolved presets while leaving drums to RhythmLab.
        if config.get("drums") or config.get("kit_profile"):raise ValueError("melodic bank cannot bind a drum kit")
        return "\n".join(lines+opts)+"\n",used
    opts.append("kit")
    kit_overrides={}
    if "kit_profile" in config:
        kits=v2_kit_catalog(c)
        ident=config["kit_profile"]
        if not isinstance(ident,str) or ident not in kits:raise ValueError("unknown V2 kit profile")
        kit_overrides={int(k):v for k,v in kits[ident]["drums"].items()}
    for note,spec in {**curated_drums(c,DEFAULT_DRUMS,policy),**kit_overrides,**{int(k):v for k,v in config.get("drums",{}).items()}}.items():
        p,spec=chosen(spec,"drum")
        start=len(opts);asset_start=len(used)
        kind,default_note,*params=p["parameters"];mode=0
        if "duration_seconds" in spec:
            duration=spec["duration_seconds"]
            if kind<12 or not isinstance(duration,(int,float)) or not math.isfinite(duration) or not .008<=duration<=12:raise ValueError("invalid transition duration")
            params[3]=duration
        if spec.get("sha256"):
            a=asset(spec["sha256"],p["sample_role"]);mode=1 if spec.get("sample_only") else 2
            opts.append(f"drumsample {note} {json.dumps(str(a['path']),ensure_ascii=False)}")
            used.append(a["sha256"])
        opts.append(" ".join(map(str,["pad",note,kind,*params,mode])))
        if p.get("drum_character"):opts.append(f"drumchar {note} {p['drum_character']}")
        if p.get("drum_calibration"):
            if mode!=0:raise ValueError("calibrated drum is synth only")
            opts.append(" ".join(map(str,["drumcal",note,*p["drum_calibration"]])))
        if audit is not None:audit["drums"][str(note)]={"presetId":p["id"],"role":p["role"],"sourceRecord":p,"resolvedSpec":spec,"nativeOptions":opts[start:],"assetHashes":used[asset_start:]}
    return "\n".join(lines+opts)+"\n",used
def render(binary,midi,config,out,rate=44100,manifest=None,approvals=None,stems=None,channel_map=None,profile=None,trace_context=None,trace_out=None,pcm_bits=16):
    if pcm_bits not in (16,24):raise ValueError("unsupported PCM depth")
    if rate not in (44100,48000,96000):raise ValueError("tested rates only")
    if bool(manifest)!=bool(approvals):raise ValueError("manifest and approvals required together")
    if (trace_context is None)!=(trace_out is None):raise ValueError("trace_context and trace_out required together")
    audit=None;metadata=None
    if trace_context is not None:
        validate_context(trace_context)
        targets=[Path(out).resolve(),Path(midi).resolve(),Path(binary).resolve()]
        if stems:targets.extend(Path(str(Path(stems).resolve())+str(i)+".wav") for i in range(1,9))
        if Path(trace_out).resolve() in targets:raise ValueError("trace output path collision")
        audit={};metadata={}
    bank,used=make_bank(config,load_assets(manifest,approvals),profile,audit)
    events=parse(midi,rate,include_tempo=bool(config.get("delay_beats") or config.get("gate")),metadata=metadata)
    if not config.get("delay_beats") and not config.get("gate") and any(t==11 and a in (28,29) for _,_,t,a,_ in events):events=parse(midi,rate,include_tempo=True,metadata=metadata)
    mapping={i:i for i in range(8)};mapping[9]=7
    if channel_map:mapping.update({int(k):int(v) for k,v in channel_map.items()})
    if audit is not None:
        trace=build_trace(trace_context,audit,events,metadata,mapping,rate,bank,set(active_catalog(catalog(True))),config,binary,midi,profile)
    events=[(t,0 if typ==15 else mapping[ch],typ,a,b) for t,ch,typ,a,b in events if typ==15 or ch in mapping]
    if not events:raise ValueError("no mapped events")
    with tempfile.TemporaryDirectory() as td:
        p=Path(td);(p/"bank.txt").write_bytes(bank.encode("utf-8"));(p/"events.txt").write_bytes(("\n".join(" ".join(map(str,e)) for e in events)+"\n").encode("utf-8"))
        cmd=[str(Path(binary).resolve()),str(rate),str(p/"bank.txt"),str(p/"events.txt")]
        r=render_and_publish(cmd,out,stems,pcm_bits=pcm_bits)
    if audit is not None:finish_trace(trace,trace_out,out,stems,r.stdout)
    melodic_cc={1,7,10,12,13,*range(20,30),70,71,72,73,74,75,76,77,80,91,93,94,123}
    drum_cc={12,13,20,21,23,24,25,27,28,29,71,74,80,91,93,94}
    supported=lambda ch,a: a in (drum_cc if ch==7 else melodic_cc)
    counts={str(cc):sum(1 for _,ch,typ,a,_ in events if typ==11 and a==cc and supported(ch,a)) for cc in (12,13,*range(20,30),70,71,72,73,74,75,76,77,80,91,93,94)}
    unsupported={}
    for _,ch,typ,a,_ in events:
        if typ==11 and not supported(ch,a):
            key=f"{ch+1}:{a}";unsupported[key]=unsupported.get(key,0)+1
    return {"render":r.stdout.splitlines()[0].strip(),"used_samples":used,"output":str(out),"pcm_bits":pcm_bits,"automation_counts":counts,"unsupported_automation":unsupported}
def main():
    p=argparse.ArgumentParser();p.add_argument("--list",action="store_true");p.add_argument("--list-enc96",action="store_true");p.add_argument("--list-percussion",action="store_true");p.add_argument("--list-active",action="store_true");p.add_argument("--list-gates",action="store_true");p.add_argument("--list-v2-kits",action="store_true");p.add_argument("--binary");p.add_argument("--midi");p.add_argument("--config");p.add_argument("--out");p.add_argument("--rate",type=int,default=44100);p.add_argument("--manifest");p.add_argument("--approvals");p.add_argument("--stems");p.add_argument("--channel-map");p.add_argument("--profile",help="local hybrid factory preset mapping JSON");p.add_argument("--bundle",help="local factory bundle root with Bank/, approvals.json, hybrid100.json")
    p.add_argument("--trace-context",help="private JSON: trackId, style, seed, optional derived seeds")
    p.add_argument("--trace-out",help="private effective bank and exact usage trace JSON")
    p.add_argument("--pcm-bits",type=int,choices=(16,24),default=16,help="24 for production stems; 16 preserves historical auditions")
    a=p.parse_args()
    if a.list_gates:print(json.dumps(gate_catalog(),indent=2));return
    if a.list_v2_kits:print(json.dumps(list(v2_kit_catalog().values()),indent=2));return
    if a.list:print(json.dumps(list(catalog().values()),indent=2));return
    if a.list_enc96:print(json.dumps([p for p in catalog(True).values() if p["id"].startswith("ENC96-")],indent=2));return
    if a.list_percussion:print(json.dumps([p for p in catalog(True).values() if p["id"].startswith("PERC96-")],indent=2));return
    if a.list_active:print(json.dumps(list(active_catalog(catalog(True)).values()),indent=2));return
    if not all((a.binary,a.midi,a.out)):p.error("--binary --midi --out required")
    if a.bundle:
        if a.manifest or a.approvals or a.profile:p.error("--bundle cannot be combined with --manifest, --approvals or --profile")
        bundle=Path(a.bundle);a.manifest=bundle/"Bank"/"sample_bank.json";a.approvals=bundle/"approvals.json";a.profile=bundle/"hybrid100.json"
    print(json.dumps(render(a.binary,a.midi,json.loads(Path(a.config).read_text()) if a.config else {},a.out,a.rate,a.manifest,a.approvals,a.stems,json.loads(a.channel_map) if a.channel_map else None,json.loads(Path(a.profile).read_text()) if a.profile else None,json.loads(Path(a.trace_context).read_text()) if a.trace_context else None,a.trace_out,a.pcm_bits),indent=2))
if __name__=="__main__":main()

