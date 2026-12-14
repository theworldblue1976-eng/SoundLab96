"""Derive diagnostic regions from an actual monophonic bass MIDI track."""
from bisect import bisect_right
from fractions import Fraction
from pathlib import Path
import hashlib
import mido


def digest(path):
    with open(path, 'rb') as f:
        return hashlib.file_digest(f, 'sha256').hexdigest()


def regions(path, rate, track, channel, fallback_tempo=None):
    midi = mido.MidiFile(path)
    if midi.type not in (0, 1) or midi.ticks_per_beat <= 0 or not 0 <= track < len(midi.tracks) or not 0 <= channel <= 15:
        raise ValueError('unsupported MIDI or bass selection')
    if type(rate) is not int or not 22050 <= rate <= 192000:
        raise ValueError('invalid sample rate')
    tempo = {}
    for tr in midi.tracks:
        tick = 0
        for msg in tr:
            tick += msg.time
            if msg.type == 'set_tempo':
                if msg.tempo <= 0 or (tick in tempo and tempo[tick] != msg.tempo):
                    raise ValueError('conflicting MIDI tempo')
                tempo[tick] = msg.tempo
    if 0 not in tempo:
        if type(fallback_tempo) is not int or not 1 <= fallback_tempo <= 16777215:
            raise ValueError('explicit initial tempo in microseconds per quarter required')
        tempo[0] = fallback_tempo
    elif fallback_tempo is not None and fallback_tempo != tempo[0]:
        raise ValueError('initial tempo contradicts MIDI')
    ticks = sorted(tempo)
    elapsed = [0]
    for a, b in zip(ticks, ticks[1:]):
        elapsed.append(elapsed[-1] + (b-a)*tempo[a])

    def frame(tick):
        i = bisect_right(ticks, tick)-1
        return round(Fraction((elapsed[i]+(tick-ticks[i])*tempo[ticks[i]])*rate, midi.ticks_per_beat*1000000))

    result, active, tick = [], None, 0
    for msg in midi.tracks[track]:
        tick += msg.time
        if getattr(msg, 'channel', None) != channel:
            continue
        if msg.type == 'note_on' and msg.velocity:
            if active is not None:
                raise ValueError('overlapping bass notes; separate legato diagnostic required')
            active = (tick, msg.note)
        elif msg.type in ('note_off', 'note_on'):
            if active is None or active[1] != msg.note:
                raise ValueError('unmatched bass note-off')
            a, b = frame(active[0]), frame(tick)
            if a >= b:
                raise ValueError('empty bass note')
            result.append(dict(startFrame=a, endFrame=b, midiNote=msg.note))
            active = None
    if active is not None or not result:
        raise ValueError('missing or hanging bass notes')
    return result


def verify(manifest, directory):
    source = manifest['bassMidi']
    p = Path(directory) / source['path']
    a = Path(directory) / manifest['arrangementPath']
    if digest(p) != source['sha256'] or digest(a) != manifest['arrangementSha256']:
        raise ValueError('MIDI or arrangement hash mismatch')
    actual = regions(p, manifest['sampleRate'], source['track'], source['channel'], source.get('initialTempoUs'))
    if actual != manifest['bassRegions']:
        raise ValueError('bass regions do not match actual MIDI events')
    return len({r['midiNote'] for r in actual})
