"""AUDITION110 coverage v2: count real traces, never reject instrument reuse."""
import argparse
import hashlib
import json
import re
from collections import Counter, defaultdict
from pathlib import Path


HEX = re.compile(r"[0-9a-f]{64}\Z")

def valid_hash(value):
    return isinstance(value, str) and HEX.fullmatch(value) is not None


def report(campaign, inventory, decision, traces, reviews):
    expected = {tid: s['id'] for s in campaign['styles'] for tid in s['trackIds']}
    if len(expected) != campaign['targetTracks']:
        raise ValueError('invalid campaign track IDs')
    presets = {p['id']: p for p in inventory['presets']}
    if len(presets) != len(inventory['presets']):
        raise ValueError('duplicate inventory ID')
    errors = []
    eligible, excluded = {}, {}
    for ident, p in presets.items():
        if p['archived'] or not p['active'] or p.get('rejected') is True:
            excluded[ident] = 'archived, rejected or inactive'
    seen = set()
    for p in decision.get('presets', []):
        ident = p['id']
        if ident not in presets or ident in seen or ident in excluded:
            errors.append('invalid eligibility decision: '+ident); continue
        seen.add(ident)
        if not valid_hash(p.get('evidence')):
            errors.append('missing eligibility evidence: '+ident); continue
        if p.get('status') == 'eligible' and all(p.get(k) is True for k in ('renderTested','rightsVerified','assetsVerified')) and p.get('styles') and set(p['styles']) <= set(expected.values()):
            eligible[ident] = p
        elif p.get('status') == 'excluded' and p.get('reason') in ('rights','missing-asset','technical-failure','no-compatible-style','owner-rejected'):
            excluded[ident] = p['reason']
        else:
            errors.append('unresolved eligibility: '+ident)
    pending = set(presets)-set(eligible)-set(excluded)
    usage = defaultdict(lambda: {'noteOns':0,'tracks':{},'audibleTracks':set()})
    track_status = {}
    seeds = set()
    trace_hashes = {}
    renderer = decision.get('rendererSha256')
    if not valid_hash(renderer):
        errors.append('missing frozen renderer hash')
    for digest, t in traces:
        ctx = t['context']; tid = ctx['trackId']; style = ctx['style']
        seed = str(ctx.get('seed'))
        if not valid_hash(digest) or tid in trace_hashes or expected.get(tid) != style or ctx.get('seed') is None or seed in seeds:
            errors.append('invalid/duplicate track or seed: '+tid); continue
        if t.get('schema') != 'soundlab96.audition-trace.v1' or t.get('exportSucceeded') is not True or t.get('soundRendererSha256') != renderer or not valid_hash(t.get('outputSha256')):
            errors.append('unverified export/snapshot: '+tid); continue
        trace_hashes[tid] = digest; seeds.add(seed)
        track_status[tid] = {'style':style,'seed':ctx['seed'],'traceSha256':digest,'outputSha256':t['outputSha256']}
        for item in t['usage']:
            ident = item['presetId']; count = len(item['noteOns'])
            if ident not in eligible or style not in eligible[ident]['styles'] or item['role'] not in presets[ident]['roles'] or count == 0:
                errors.append('ineligible or mismatched trigger: '+tid+'/'+ident); continue
            row = usage[ident]; row['noteOns'] += count
            row['tracks'][tid] = row['tracks'].get(tid,0)+count
    reviewed = set()
    for r in reviews:
        tid = r['trackId']; ident = r['presetId']; key=(tid,ident)
        if key in reviewed or tid not in usage.get(ident,{}).get('tracks',{}) or r.get('traceSha256') != trace_hashes.get(tid) or not valid_hash(r.get('evidence')):
            errors.append('invalid or duplicate listening evidence: '+tid+'/'+ident); continue
        reviewed.add(key)
        if r.get('audible') is True and r.get('renderVerified') is True:
            usage[ident]['audibleTracks'].add(tid)
    rows = []
    for ident,p in presets.items():
        row=usage[ident]; audible=sorted(row['audibleTracks'])
        status='eligible' if ident in eligible else 'excluded' if ident in excluded else 'pending'
        rows.append({'id':ident,'status':status,'exclusionReason':excluded.get(ident),'roles':p['roles'],
                     'noteOns':row['noteOns'],'trackCount':len(row['tracks']),'tracks':dict(sorted(row['tracks'].items())),
                     'audibleTrackCount':len(audible),'audibleTracks':audible})
    heard = sorted(p['id'] for p in rows if p['audibleTrackCount'])
    unused = sorted(set(eligible)-set(heard))
    missing = sorted(set(expected)-set(track_status))
    styles = Counter(t['style'] for t in track_status.values())
    return {'schema':'soundlab96.audition-coverage-report.v2','scope':'Declared trace and listening evidence, not independent audio/licence/composition verification.',
            'reuseAllowed':True,'targetTracks':len(expected),'tracedTracks':len(track_status),'styles':[{'id':s['id'],'target':len(s['trackIds']),'traced':styles[s['id']]} for s in campaign['styles']],
            'stored':len(presets),'eligibleCount':len(eligible),'pendingCount':len(pending),'excludedCount':len(excluded),
            'audiblyCoveredCount':len(heard),'coveragePercent':100*len(heard)/len(eligible) if eligible else None,
            'unheardEligibleIds':unused,'pendingEligibilityIds':sorted(pending),'missingTracks':missing,'errors':errors,
            'coverageReady':bool(eligible) and not (errors or pending or unused or missing),'tracks':track_status,'presets':rows}


def read(path):
    return json.loads(Path(path).read_text(encoding='utf-8'))


def main():
    p=argparse.ArgumentParser();p.add_argument('--campaign',required=True);p.add_argument('--inventory',required=True)
    p.add_argument('--decisions',required=True);p.add_argument('--reviews');p.add_argument('--trace',action='append',default=[]);p.add_argument('--out',required=True)
    a=p.parse_args();decision=read(a.decisions)
    if decision.get('inventorySha256') != hashlib.sha256(Path(a.inventory).read_bytes()).hexdigest():
        raise SystemExit('inventory hash mismatch')
    traces=[(hashlib.sha256(Path(t).read_bytes()).hexdigest(),read(t)) for t in a.trace]
    result=report(read(a.campaign),read(a.inventory),decision,traces,read(a.reviews) if a.reviews else [])
    Path(a.out).write_text(json.dumps(result,indent=2,ensure_ascii=False)+'\n',encoding='utf-8')
    return 0 if result['coverageReady'] else 2


if __name__=='__main__':raise SystemExit(main())
