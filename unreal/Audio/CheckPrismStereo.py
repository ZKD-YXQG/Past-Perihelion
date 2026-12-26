"""Check the recording from Tests/PrismPlay.ps1 -Mode PrismStereo.
The game records its own stereo output only. UE stops processing long silences
so the four positions are located from the signal rather than wall time.
"""
from pathlib import Path
import wave
import numpy as np

with wave.open(str(Path(__file__).resolve().parents[1]/'Saved/PrismStereoQA.wav')) as source:
    hz = source.getframerate()
    assert source.getnchannels()==2 and source.getsampwidth()==2, "Use a stereo output"
    data = np.frombuffer(source.readframes(source.getnframes()),'<i2').reshape(-1,2).astype(float)
peak = np.max(np.abs(data))
assert 0 < peak < 32766, "Empty or clipped mix"
width = hz//100
groups = data[:len(data)//width*width].reshape(-1,width,2)
envelope = np.sqrt(np.mean(groups**2,axis=(1,2)))
active = np.flatnonzero(envelope > envelope.max()*.016)
# PrismStereo waits for wake effects to finish before it begins the recording.
parts = np.split(active,np.flatnonzero(np.diff(active)>20)+1)
hits = [g for g in parts if len(g)>35]
assert len(hits)==4, 'Expected four isolated field pulses'
levels = []
for name,g in zip(("right","left","near","far"), hits[-4:]):
    begin = max(0,(g[0]-7)*width)
    sample = data[begin:begin+int(hz*1.19)]
    assert len(sample)>hz and g[-1]-g[0]<124, "Pulse timing"
    rms = np.sqrt(np.mean(sample**2,axis=0))
    levels.append(rms)
    print(name,round(begin/hz,2),"RMS L/R",*rms.round(1))
r,l,close,far=levels
assert r[1]>1.3*r[0] and l[0]>1.3*l[1] and .80<r[1]/l[0]<1.25, "Pan reference"
for center in (close,far):
    assert center.min()>.88*center.max(), "Unbalanced on-axis response"
assert 0<far.sum()<.72*close.sum(), "Range attenuation"
print("PRISM_STEREO_OK",hz,"Hz, peak",int(peak),"attenuation dB",round(20*np.log10(far.sum()/close.sum()),2))
