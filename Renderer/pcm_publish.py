"""Stage native outputs; never publish a failed render as a successful PCM export."""
import os
import subprocess
import tempfile
import wave
from pathlib import Path
from contextlib import ExitStack


def render_and_publish(cmd, out, stems=None, pcm_bits=16):
    if pcm_bits not in (16,24):raise ValueError("unsupported PCM depth")
    sample_bytes=pcm_bits//8
    out = Path(out).resolve()
    targets = [out]
    if stems:
        targets += [Path(str(Path(stems).resolve())+str(i)+".wav") for i in range(1,9)]
    if len(set(targets)) != len(targets):
        raise ValueError("colliding output paths")
    with ExitStack() as stack:
        dirs = {}
        for target in targets:
            if target.parent not in dirs:
                dirs[target.parent] = Path(stack.enter_context(tempfile.TemporaryDirectory(prefix=".sl96-", dir=target.parent)))
        staged = [dirs[out.parent]/"mix.wav"]
        args = [*cmd, str(staged[0])]
        if stems:
            prefix = dirs[targets[1].parent]/"stem-"
            args.append(str(prefix))
            staged += [Path(str(prefix)+str(i)+".wav") for i in range(1,9)]
        if pcm_bits==24:args.append("--pcm24")
        r = subprocess.run(args,capture_output=True,text=True)
        if r.returncode:
            raise RuntimeError(f"renderer failed ({r.returncode}): {r.stdout}\n{r.stderr}")
        # A successful exit from a historical renderer is not sufficient.
        if "stem_clips=0" not in r.stdout.splitlines():
            raise RuntimeError("renderer missing verified stem headroom marker")
        layout = None
        for path in staged:
            with wave.open(str(path),"rb") as wav:
                params = wav.getparams()
                current = (params.nchannels,params.sampwidth,params.framerate,params.nframes)
                if params.nchannels != 2 or params.sampwidth != sample_bytes or params.nframes <= 0 or params.comptype != "NONE":
                    raise ValueError("unexpected WAV layout")
                if layout is not None and current != layout:
                    raise ValueError("misaligned stems")
                layout = current
                remaining = params.nframes
                while remaining:
                    chunk = wav.readframes(min(remaining,65536))
                    if not chunk or len(chunk)%(2*sample_bytes):
                        raise ValueError("truncated WAV")
                    remaining -= len(chunk)//(2*sample_bytes)
        # Each replace is atomic on the target filesystem, not the whole set.
        for source,target in zip(staged,targets):
            os.replace(source,target)
        return r
