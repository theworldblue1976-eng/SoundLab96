import sys
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parents[1]/'Renderer'))
from timing_profile_v8 import timing_profile
p=timing_profile({'nativeParameters':'0 1 0 0 .2 1200 .3 1 .01 .2 .5 .25 2 .3 .2 .5 0 .02','nativeFX':'0 .2'})
assert p['release_seconds']==.25 and not p['mono'] and p['delay_wet']==.2
print('V8 timing profile passed')
