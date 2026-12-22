"""Light from the transient breaks over the port quarter. The disc and ejecta
represent the ship's tracking optics (apparent, not a local blast radius).
Geometry is in ship metres. The front is distant enough to light parallel rays.
"""
sky(1.38,112,14)
s.cycles.max_bounces=3
s.view_settings.exposure=-.48
optics(.89,.51,.038)
carrier=axis('Eclipse')
_,F=ark(carrier)
refit(carrier,F,True,True)
sun((.43,-.14,.48),(.76,.812,.91),1.32,1.2)
sun((-1,-.6,.11),(.537,.69,1.),.61,4.)
# The ship occludes the lower edge of a fast transient. Keep one side readable.
centre=V((920,10440,-40))
source=axis('Transient • red giant',centre)
source.rotation_euler=orient(centre,(0,0,0)).to_euler()
key=sun(centre,(.561,.763,1),.3,1.62)
def ease(t,a,b):return smooth((t-a)/(b-a))
def radiance(t):
    return .018+.043*ease(t,.17,.4)+.25*ease(t,.39,.54)+1.8*ease(t,.52,.685)+12.7*ease(t,.676,.709)-11.9*ease(t,.72,.887)+.65*ease(t,.84,1)
fade(key.data,lambda t:1.48+24.7*radiance(t),n=140)
# Integrated emissivity along a distant sightline. The fine structure is
# displaced in three dimensions, then projected onto nested optical plates.
def turbulence(n,seed):
    R=np.random.default_rng(seed)
    out=np.zeros((n,n),'f')
    for step in [256,128,64,32,16,8,4,2,1]:
        k=n//step+1
        f=np.arange(n,dtype='f')/step
        ii=f.astype('i');t=f-ii;t=t*t*(3.-2.*t)
        fg=R.standard_normal((k,k),dtype='f')
        h=fg[:,ii]*(1.-t)+fg[:,ii+1]*t
        out+=(h[ii]*(1.-t[:,None])+h[ii+1]*t[:,None])*float((step/256)**.365)
    return out/out.std()
def nebula(k):
    n=1536
    x=np.linspace(-1,1,n,dtype='f')[None,:];y=np.linspace(-1,1,n,dtype='f')[:,None]
    a=turbulence(n,919+k*7);b=turbulence(n,38+k*5);c=turbulence(n,1132+k)
    X=x+.18*y;Y=(y-.23*x)*1.21
    rho=np.sqrt(X*X+Y*Y+.0000001)
    phi=np.arctan2(Y,X)
    ridge=rho*(1+.125*np.sin(3*phi+.4)+.15*np.sin(5*phi+k)+.05*np.sin(10*phi+.47*a))+.044*b+.03*c
    ray=np.zeros_like(rho)
    for j in range(1,57):
        ray+=np.sin((j*7+k+1)*phi+.33*c+j*.09*a+np.sin(j*783.7)*4)/(j**.41)
    dust=np.maximum(0.,1.-rho**2)**2.6
    ion=np.exp(-abs(ridge-.415-.041*k)*17.)*dust*(np.maximum(.04,1.+.7*a+.43*c)**2)
    shock=np.exp(-abs(ridge-.369-.041*k)*90.)*dust
    radial=np.maximum(0.,ray+.34*b+1.6)**1.243*np.exp(-rho*7.7)*dust
    jet=np.exp(-abs(Y+.014*c)*33.-abs(X)*3.42)*dust*np.maximum(0.,b+.7*a+.9)
    wisps=np.exp(-rho*5.3)*np.maximum(0.,c+.5*a+.8*b)**2*dust
    rgb=np.stack((ion*.35+shock*.46+wisps*.86+radial*.13+jet*1.1,
                  ion*.185+shock*.36+wisps*.29+radial*.28+jet*.81,
                  ion*.092+shock*.21+wisps*.08+radial*.76+jet*.63),axis=2)
    if k:rgb=rgb[:,:,::-1]*np.array([.51,.77,1.91],dtype='f')
    pixels=np.ones((n,n,4),'f');pixels[:,:,:3]=rgb
    im=bpy.data.images.new('Ionisation map '+str(k),n,n,float_buffer=True)
    im.colorspace_settings.name='Non-Color';im.pixels.foreach_set(pixels.ravel());im.pack()
    return im
def lobe(k):
    m=material('Ionised circumstellar gas',(.1,.1,.1))
    n,L=graph(m)
    tx=n('TexImage',{0:n('TexCoord').outputs['Generated']},image=nebula(k))
    shine=n('Emission',{0:tx.outputs[0],1:1.})
    fade(shine.inputs[1],lambda t:(.001+.013*ease(t,.18,.49)+.22*ease(t,.47,.65)+(.75 if k else .57)*ease(t,.68,.91)),'default_value',93)
    add=n('AddShader',{0:shine.outputs[0],1:n('BsdfTransparent').outputs[0]})
    L(add.outputs[0],m.node_tree.nodes.get('Material Output').inputs[0])
    z=-6.-k*18.
    cloud=mesh('Light echo', [(-1,-1,z),(1,-1,z),(1,1,z),(-1,1,z)],[(0,1,2,3)],[m],parent=source)
    cloud.visible_shadow=False;cloud.visible_diffuse=False
    kcurve(cloud,'scale',lambda t:(228.+(2060.-k*680)*ease(t,.375+.123*k,1.12),)*2+(1.,),130)
    cloud.rotation_euler[2]=k*1.84
lobe(0);lobe(1)
heart=material('Oxygen ionisation',(.76,.886,1.),0,.31,1.)
core=sphere('Photosphere',(0,0,0),59.,heart,source,56)
kcurve(core,'scale',lambda t:(54.-15.*ease(t,.19,.41)+43.*ease(t,.4,.696)+183.*exp(-((t-.71)/.072)**2)+11.*ease(t,.84,1.),)*3,120)
fade(emiss(heart),lambda t:2.7+182*radiance(t),'default_value',130)
# Lens diffusion: a continuous radial falloff, never an opaque expanding shell.
veil=material('Diffraction wings',(.3,.46,.8))
n,L=graph(veil)
uv=n('TexCoord').outputs['Generated']
d=n('VectorMath',{0:uv,1:(.5,.5,.5)},operation='DISTANCE').outputs['Value']
amp=n('Math',{0:d,1:.004},operation='ADD').outputs[0]
amp=n('Math',{0:amp,1:-1.89},operation='POWER').outputs[0]
cut=n('Math',{0:.5,1:d},operation='SUBTRACT',use_clamp=True).outputs[0]
mask=n('Math',{0:amp,1:cut},operation='MULTIPLY').outputs[0]
boost=n('Math',{0:mask,1:1.},operation='MULTIPLY')
fade(boost.inputs[1],lambda t:.000111+.0047*radiance(t),'default_value',140)
scatter=n('Emission',{0:(.402,.636,1.,1.),1:boost.outputs[0]})
L(n('AddShader',{0:scatter.outputs[0],1:n('BsdfTransparent').outputs[0]}).outputs[0],veil.node_tree.nodes.get('Material Output').inputs[0])
a=mesh('Veiling glare',[(-2430,-2430,-14),(2430,-2430,-14),(2430,2430,-14),(-2430,2430,-14)],[(0,1,2,3)],[veil],parent=source)
a.visible_shadow=False;a.visible_diffuse=False
camera(lambda t:((-223+45*t,-428+19*t,138-54*t),(-91+9*t,46,92-54*t),37.1,-8+3*t))
