"""Arc-length camera rig. Aim, dolly and focal distance share the same clock."""
import math
import numpy as np

def pacing(path, size=1441):
    """Build a clock from projected travel at subject depth and variation in framing.
    Filter the speed, never the camera or the subject. Don't run this on a
    subject-locked tracking shot or a camera reacting to a timed impact.
    """
    times=np.linspace(0.,1.,size)
    poses=[path(float(t)) for t in times]
    eye=np.array([p[0] for p in poses],dtype=float)
    ray=np.array([p[1] for p in poses],dtype=float)-eye
    d=np.linalg.norm(ray,axis=1).clip(.1)
    forward=ray/d[:,None]
    lens=np.array([p[2] for p in poses],dtype=float)
    roll=np.unwrap(np.radians([p[3] for p in poses]))
    velocity=np.gradient(eye,axis=0)
    travel=np.linalg.norm(velocity,axis=1)/d*lens/36.
    pan=np.linalg.norm(np.gradient(forward,axis=0),axis=1)*lens/36.
    scale=np.gradient(np.log(lens/d))
    turn=np.gradient(roll)
    speed=np.sqrt(travel**2+pan**2+.23*scale**2+.095*turn**2)
    k=max(2,size//38)
    weights=np.hanning(k*2+1);weights/=weights.sum()
    speed=np.convolve(np.pad(speed,k,mode='edge'),weights,mode='valid')
    speed=np.maximum(speed,max(1.e-10,.16*speed.mean()))
    dist=np.r_[0.,np.cumsum((speed[1:]+speed[:-1])*.5)]
    dist/=dist[-1]
    return lambda t:float(np.interp(t,dist,times)), float(np.std(speed)/np.mean(speed))
