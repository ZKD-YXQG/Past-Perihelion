"""Shared height sampler for the survey, contact and rendered terrain."""
surface_grid=np.memmap(root/'Content/Geometry/Vigil.topo',mode='r',dtype='<u2',shape=(2049,2049))
def ground(x,y):
    data=surface_grid
    a=1024.+np.asarray(x)/2.5;b=1024.+np.asarray(y)/2.5
    i=a.astype('i');j=b.astype('i');u=a-i;v=b-j
    band=((data[j,i]*(1-u)+data[j,i+1]*u)*(1-v)+(data[j+1,i]*(1-u)+data[j+1,i+1]*u)*v)*.025-160.
    def g(w):return np.exp(-w*w)
    def st(a,b,d):
        s=np.clip((d-a)/(b-a),0.,1.);return s*s*(3-2*s)
    path=y-43.7-1.98*np.sin(.08*x)
    profile=1.-st(-128.,57.,x)
    scar=(3.59*g((abs(path)-42.)/8.8)-2.88*g(path/33.))*st(-386,-238,x)*profile
    drift=28.4*g((x-140)/81.8)*g((path+3.72)/43.)
    bulge=7.21*g((x+57.4)/43.4)*g((y+.80)/11.6)+4.05*g((x-40)/16.2)*g((y-.67)/8.76)
    area=np.hypot(x,y)
    grain=.46*np.sin(.21*x+.54*y+.56*np.sin(.36*y))+.32*np.cos(.47*y+.111*x)+.157*np.sin(.421*x-.772*y)
    ridge=2.64*(np.sin(.031*y+.16*np.sin(.174*x))+.71*np.sin(.07*x+.086*y))
    land=band+scar+drift+bulge+(ridge+grain)*st(26,162,area)
    # Grooved ice is polished at the actual points of contact.
    if shot not in ('fall','bowshock'):
        fract=abs(y+41.3+.23*x+1.23*np.sin(.47*x)+.39*np.sin(1.9*x))
        land+=.52*g((fract-2.)/1.03)-1.63*g(fract/.92)
    return land
