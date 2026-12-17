"""Offline bridge: aligned kick and bass WAVs -> wet return, dry/wet mixes, metrics.
No mastering, normalization, resampling, automatic approval or source substitution.
"""
import argparse
import hashlib
import json
from pathlib import Path
import re
import subprocess
import tempfile
import numpy as np
from scipy.io import wavfile
from scipy.signal import butter, sosfilt


def sha(path):
    with open(path, 'rb') as f:
        return hashlib.file_digest(f, 'sha256').hexdigest()


def load(path):
    sr, x = wavfile.read(path)
    if x.dtype.kind == 'i':
        x = x.astype(np.float64) / (2 ** (x.dtype.itemsize * 8 - 1))
    elif x.dtype == np.uint8:
        x = (x.astype(np.float64) - 128) / 128
    elif x.dtype.kind == 'f':
        x = x.astype(np.float64)
    else:
        raise ValueError('unsupported WAV')
    if x.ndim == 1:
        x = np.repeat(x[:, None], 2, axis=1)
    if x.ndim != 2 or x.shape[1] != 2 or not len(x) or not np.isfinite(x).all() or np.max(np.abs(x)) > 1:
        raise ValueError('invalid audio')
    return sr, x


def rms(x):
    return float(np.sqrt(np.mean(x*x)))


def peak(x):
    return float(np.max(np.abs(x)))


def corr(a, b):
    d = rms(a)*rms(b)
    return float(np.mean(a*b)/d) if d > 1e-15 else None


def run(manifest, native, output):
    manifest, native, output = map(lambda x: Path(x).resolve(), (manifest, native, output))
    m = json.loads(manifest.read_text(encoding='utf-8'))
    if m['schema'] != 'sl96.rumble-stems.v1' or m['mode'] not in ('fixture', 'declared-real'):
        raise ValueError('unsupported manifest')
    if not re.fullmatch(r'[0-9a-f]{64}', m['arrangementSha256']) or m['originFrame'] != 0:
        raise ValueError('invalid timeline provenance')
    arrays = []
    for key, engine in [('kick', 'RhythmLab96'), ('bass', 'TranceGen96')]:
        s = m[key]
        if s['role'] != key or s['arrangementSha256'] != m['arrangementSha256'] or s['originFrame'] != 0:
            raise ValueError('stem identity/timeline mismatch')
        if m['mode'] == 'declared-real' and (s['engine'] != engine or not re.fullmatch(r'[0-9a-f]{40}', s['commit'])):
            raise ValueError('missing engine revision')
        if m['mode'] == 'declared-real' and key == 'bass' and not re.fullmatch(r'[0-9a-f]{40}', s['soundCommit']):
            raise ValueError('missing bass renderer revision')
        p = (manifest.parent / s['path']).resolve()
        if sha(p) != s['sha256']:
            raise ValueError('stem hash mismatch')
        sr, a = load(p)
        if sr != m['sampleRate'] or len(a) != m['frames'] or not 22050 <= sr <= 192000:
            raise ValueError('stem length/rate mismatch; no resampling')
        if peak(a) == 0:
            raise ValueError('silent stem')
        arrays.append(a)
    kick, bass = arrays
    if m['mode'] == 'declared-real':
        from rumble_midi import verify
        verify(m, manifest.parent)
    regions = m['bassRegions']
    if len({r['midiNote'] for r in regions}) < 4:
        raise ValueError('need four distinct bass notes for diagnostic')
    previous = 0
    for r in regions:
        a, b, note = r['startFrame'], r['endFrame'], r['midiNote']
        if not (previous <= a < b <= len(bass) and 0 <= note <= 127 and peak(bass[a:b]) > 0):
            raise ValueError('invalid bass region')
        previous = b
    # Add explicit silence for the effect tail, never shift source events.
    tail = 4*sr
    kick = np.pad(kick, ((0,tail),(0,0)))
    bass = np.pad(bass, ((0,tail),(0,0)))
    source = kick.mean(axis=1)
    if peak(source) < peak(kick)*0.01:
        raise ValueError('kick cancels in mono; investigate polarity')
    detector = np.max(np.abs(kick), axis=1)
    output.mkdir(parents=True, exist_ok=False)
    try:
        with tempfile.TemporaryDirectory() as temp:
            raw, wetfile = Path(temp)/'in.raw', Path(temp)/'wet.raw'
            np.column_stack((source,detector)).astype('<f8').tofile(raw)
            subprocess.run([str(native),str(sr),str(raw),str(wetfile)],check=True)
            wet = np.fromfile(wetfile,dtype='<f8')
        if len(wet) != len(kick) or not np.isfinite(wet).all() or peak(wet) == 0:
            raise ValueError('invalid wet output')
        dry = kick+bass
        mix = dry+wet[:,None]
        # Same causal diagnostic filter and frame origin for all signals.
        sos = butter(2,[30,150],btype='bandpass',fs=sr,output='sos')
        kd, bd, wd = [sosfilt(sos,x) for x in (source,bass.mean(axis=1),wet)]
        rows = []
        for r in regions:
            sl = slice(r['startFrame'],r['endFrame'])
            rows.append(dict(r, kickBassCorrelation=corr(kd[sl],bd[sl]),
                             rumbleBassCorrelation=corr(wd[sl],bd[sl]),
                             dryLowRms=rms(kd[sl]+bd[sl]),wetLowRms=rms(kd[sl]+bd[sl]+wd[sl])))
        peaks = {k:peak(x) for k,x in [('dry',dry),('wet',wet),('mix',mix)]}
        if max(peaks.values()) >= 1:
            raise ValueError('sample peak reaches full scale; no limiter applied')
        report = dict(schema='sl96.rumble-diagnostic.v1',mode=m['mode'],
                      integratedValidated=False,manifestSha256=sha(manifest),nativeSha256=sha(native),
                      sampleRate=sr,frames=len(wet),peaks=peaks,monoRms=rms(mix.mean(axis=1)),
                      stereoRms=rms(mix),tailRms=rms(wet[-sr:]),regions=rows,outputs={})
        for name,x in [('rumble',wet),('dry',dry),('mix',mix)]:
            p=output/(name+'.wav'); wavfile.write(p,sr,x.astype(np.float32));report['outputs'][name]=sha(p)
        (output/'report.json').write_text(json.dumps(report,indent=2,allow_nan=False)+'\n',encoding='utf-8')
        return report
    except Exception:
        import shutil
        shutil.rmtree(output)
        raise


if __name__ == '__main__':
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('manifest');p.add_argument('native');p.add_argument('output')
    args=p.parse_args();run(args.manifest,args.native,args.output)
