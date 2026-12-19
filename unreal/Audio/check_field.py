"""Validate in-engine stereo panning and attenuation through a closed hatch."""
from pathlib import Path
import wave
import numpy as np

p=Path(__file__).resolve().parents[1]/'Saved'/'VisorQA.wav'
with wave.open(str(p),'rb') as wav:
    fs=wav.getframerate()
    ch=wav.getnchannels()
    assert wav.getsampwidth()==2 and ch>=2
    y=np.frombuffer(wav.readframes(wav.getnframes()),dtype='<i2').reshape(-1,ch).astype(float)
print('Engine master',fs,'Hz, channels',ch,'length',round(len(y)/fs,2),'peak',int(abs(y).max()))
assert abs(y).max()>0, "Muted submix"
assert ch==2, "Repeat this test on a stereo output"
# UE can stop rendering silence between sources (submix auto-disable).
# Locate four independent onsets. Keep identical analysis windows and do
# not normalize the pulses before testing attenuation.
width=fs//100
blocks=y[:len(y)//width*width].reshape(-1,width,2)
envelope=np.sqrt(np.mean(blocks**2,axis=(1,2)))
active=np.flatnonzero(envelope>envelope.max()*.033)
assert len(active)
onsets=[int(active[0])]
for frame in active[1:]:
    if frame-onsets[-1]>125:onsets.append(int(frame))
assert len(onsets)==4, f"Expected four distinct pulses, found {onsets}"
levels=[]
for i,frame in enumerate(onsets):
    start=max(0,(frame-1)*width)
    sample=y[start:start+round(1.23*fs)]
    assert len(sample)>fs, 'Truncated recording'
    rms=np.sqrt(np.mean(sample**2,axis=0))
    print(('right','left','open','steel')[i], 'rms L/R', *np.round(rms,2))
    levels.append(rms)
r,l,a,b=levels
print('Hatch attenuation (dB)', round(20*np.log10(max(b.sum(),.001)/max(a.sum(),.001)),2))
assert r[1]>1.3*r[0] and l[0]>1.3*l[1], 'Listener or spatialization mismatch'
assert a.min()>0 and 0<b.sum()<.72*a.sum(), 'Door occlusion mismatch'
print('ACOUSTIC_PASS')
