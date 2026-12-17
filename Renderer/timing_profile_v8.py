"""V8: expose effective native bank timing without private asset metadata.
Envelope times are parameters, not measured audible tails; no preset changes.
"""
import math

def timing_profile(part):
    values=[float(x) for x in part['nativeParameters'].split()]
    fx=[float(x) for x in part['nativeFX'].split()]
    if len(values)!=18 or len(fx)!=2 or not all(math.isfinite(x) for x in values+fx):
        raise ValueError('invalid native bank timing')
    attack,decay,sustain,release=values[8:12]
    if min(attack,decay,release)<0 or not 0<=sustain<=1 or values[16] not in (0,1):
        raise ValueError('invalid envelope')
    return dict(attack_seconds=attack,decay_seconds=decay,sustain=sustain,
                release_seconds=release,mono=bool(values[16]),glide_seconds=values[17],
                delay_wet=fx[1],gain=values[14])
