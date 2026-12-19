"""Layered boot soles, flexing grates, compacted ice, cabin alarms and collision transients."""
import numpy as np,wave,pathlib
root=pathlib.Path(__file__).parent/'Prints'
root.mkdir(exist_ok=True)
r=np.random.default_rng(8907)
sr=44100
def start(sec):
 global t,x,f
 t=np.arange(round(sr*sec))/sr;x=np.zeros_like(t);f=np.fft.rfftfreq(len(t),1/sr)
def band(a,b):
 w=np.exp(-.5*((f-a)/b)**2)*np.minimum(f/40,1)
 s=np.fft.irfft(w*np.fft.rfft(r.normal(size=len(t))),n=len(t))
 return s/s.std()
def env(d,a,b):
 u=np.maximum(0,t-d)
 return (1-np.exp(-u/a))*np.exp(-u/b)
def save(name,peak):
 s=x*np.minimum(1,np.maximum(0,t[-1]-t)/.028)
 s=s/max(abs(s))*peak
 with wave.open(str(root/(name+'.wav')),'w') as w:
  w.setparams((1,2,sr,0,'NONE','NONE'));w.writeframes((s*32760).astype('<i2').tobytes())
for floor in ['Sole','Grate','Powder']:
 for i in range(6):
  start(.61)
  heel=r.uniform(.052,.092)
  for d,g in [(0,1),(heel,.55)]:
   x+=g*(band(107,67)*env(d,.004,.049)+.48*band(290,130)*env(d,.002,.031))
   x+=.19*g*band(1150,710)*env(d,.002,.026)
  x+=.082*band(1730,900)*env(.095,.021,.086)
  if floor=='Powder':
   x*=.58
   for j in range(85):
    k=int(sr*r.uniform(.003,.204));u=t[:400]
    x[k:k+400]+=r.normal(0,.32)*np.sin(6.283*u*r.uniform(750,4100))*np.exp(-u*540)
   x+=.39*band(1860,1150)*env(.004,.016,.095)
  else:
   x+=.29*band(159,35)*env(.002,.005,.088)
   if floor=='Grate':
    for d in [.018,.119,.153]:x+=.46*band(1090,620)*env(d,.001,.019)
    x+=.21*band(439,62)*env(.043,.007,.14)
  save(floor+str(i),r.uniform(.47,.61))
start(.7)
for d in [0,.23]:
 x+=(np.sin(6.283*587*t)+.27*np.sin(6.283*881*t))*env(d,.009,.077)
save('Caution',.33)
for name,sec in [('Strike',3.3),('Ground',5.7),('Jammed',1.8),('Bypass',1.1)]:
 start(sec)
 blast=sec>3
 x+=band(78,48)*env(0,.004,.44 if blast else .119)+.51*band(214,130)*env(.01,.002,.24)
 x+=.42*band(1310,920)*env(0,.001,.082)
 for i in range(28 if blast else 6):
  d=r.random()**2*sec*.65
  x+=r.uniform(.07,.38)*band(r.uniform(200,2700),215)*env(d,.001,r.uniform(.015,.082))
 if blast:
  x+=.51*band(67,26)*env(.18,.23,sec*.32)+.16*band(950,610)*env(.17,.04,.83)
  if name=='Ground':x+=.6*band(136,121)*env(.55,.085,1.5)
 else:x+=.25*band(344,31)*env(.055,.037,.29)
 save(name,.93 if blast else .69)
start(9)
x+=(band(103,69)+.31*band(545,420)+.12*band(2250,1590))*np.minimum(t/5,1)*np.minimum((9-t)/1.8,1)
save('Plunge',.76)
