"""Optical precursor shared across the orbital and aerodynamic exposures."""
# SPDX-License-Identifier: MIT
def hot7(t):
    # First the lip. The shock strengthens before propagating to the rear.
    return smooth((t+2.72)/2.666)*(.024+.976*smooth((t+.1)/3.66))*(1.-.963*smooth((t-6.22)/4.817))*(1.-smooth((t-10.16)/2.781))

def map7(socket,fn,steps=64):
    kcurve(socket,'default_value',lambda v:fn(clock8(v,sec,fps)+originTime),steps)
def streamMat7(kind):
    m=transparent7('Shock layer / '+kind)
    n,L=graph(m)
    def ma(op,x,y=0):return n('Math',{0:x,1:y},operation=op).outputs[0]
    def mul(x,y):return ma('MULTIPLY',x,y)
    def add(x,y):return ma('ADD',x,y)
    def inv(x):return ma('SUBTRACT',1.,x)
    def cut(x,a,b):
        return n('MapRange',{'Value':x,'From Min':a,'From Max':b},interpolation_type='SMOOTHSTEP').outputs[0]
    def ramp(x,items):
        v=n('ValToRGB',{0:x});r=v.color_ramp
        r.interpolation='EASE'
        r.elements.remove(r.elements[1])
        for j,(p,c) in enumerate(items):
            node=r.elements.new(p) if j else r.elements[0]
            node.position=p;node.color=(*c,1.)
        return v.outputs[0]
    obj=n('TexCoord').outputs['Object']
    ref=n('SeparateXYZ',{0:obj})
    x=ref.outputs[0]
    low=inv(cut(ref.outputs[2],-48.,48.))
    distance=cut(x,-458.,227.)
    tip=cut(x,138.,266.)
    # The wind is swept along local -X. Slow the coordinates, never the camera.
    def roll(scale,advect,detail,rough,distort,j):
        clock=n('Value').outputs[0];salt=n('Value').outputs[0]
        map7(clock,lambda t:advect*(t-.0248*t*t)+13.02*j)
        map7(salt,lambda t:t*1.81+j*.27,12)
        shift=n('CombineXYZ',{0:clock,1:1.391*j,2:8.311*j}).outputs[0]
        w=n('VectorMath',{0:obj,1:scale},operation='MULTIPLY').outputs[0]
        a=n('VectorMath',{0:w,1:shift},operation='ADD').outputs[0]
        return n('TexNoise',{'Vector':a,'W':salt,'Scale':1.,'Detail':detail,'Roughness':rough,'Distortion':distort},noise_dimensions='4D').outputs[0]
    front=kind=='front'
    wakelet=kind=='vorticity'
    # Layer frequencies straddle the visible width of the boundary filaments.
    eddy=roll((.0113,.061,.0831),3.84,4.171,.619,.417,1 if front else 4)
    fines=roll((.0243,.24,.266),7.86,3.23,.53,.484,9 if front else 6)
    turbulence=add(mul(eddy,.72),mul(fines,.28))
    knot=cut(turbulence,.321 if front else .39,.711)
    patch=add(mul(.843,knot),mul(.157,fines))
    grazing=n('LayerWeight',{'Blend':.5}).outputs['Facing']
    side=ma('POWER',grazing,2.51 if front else 1.331)
    # Retain non-luminous gaps. In particular, no opaque sheath across the
    # windows or the reactor, even at maximum heating.
    leading=mul(add(.216,mul(.784,tip)),ma('POWER',distance,1.462))
    strength=n('Value').outputs[0];ionisation=n('Value').outputs[0]
    map7(ionisation,lambda t:smooth((t-2.3)/2.6)*(1.-smooth((t-6.53)/3.42)))
    map7(strength,lambda t:hot7(t if front else t-.498)*(1.+.021*sin(t*6.2)+.012*sin(9.41*t)))
    if front:
        # Only a fine ionised slip line on the lee fringe. The massive
        # emissive gas is the advected 3D density, not a coloured cover.
        uneven=add(.071,mul(.929,patch))
        layer=mul(uneven,mul(add(.123,mul(.893,low)),add(mul(.174,tip),mul(1.47,side))))
        watts=mul(2.19,mul(leading,layer))
        hue=add(mul(.48,patch),add(mul(.31,tip),mul(.21,side)))
    elif wakelet:
        cache=n('TexCoord').outputs['Generated']
        u=n('SeparateXYZ',{0:cache}).outputs[0]
        taper=mul(cut(u,.0,.29),inv(cut(u,.83,1.)))
        watts=mul(3.562,mul(taper,mul(ma('POWER',patch,2.62),add(.121,mul(.821,side)))))
        hue=add(.053,mul(.83,patch))
    palette=ramp(hue,[(.08,(.126,.007,.002)),(.311,(.791,.043,.004)),(.517,(1.,.211,.016)),
                      (.726,(1.,.586,.21)),(.951,(1.,.904,.754))])
    plasma=ramp(hue,[(.061,(.111,.021,.003)),(.396,(.816,.071,.011)),(.581,(1.,.274,.085)),
                    (.741,(.994,.611,.282)),(.895,(1.,.833,.561)),(1.,(.877,.957,1.))])
    violet=mul(ionisation,add(.146,mul(.767,side)))
    color=n('MixRGB',{0:violet,1:palette,2:plasma}).outputs[0]
    output=n('Emission',{0:color,1:mul(watts,strength)})
    L(n('AddShader',{0:n('BsdfTransparent').outputs[0],1:output.outputs[0]}).outputs[0],m.node_tree.nodes.get('Material Output').inputs[0])
    return m

def spline7(values):
    # Smooth the convex profile without shrinking the gap at the leading lip.
    result=[]
    for i in range(len(values)-1):
        v0=np.array(values[max(i-1,0)]);v1=np.array(values[i]);v2=np.array(values[i+1]);v3=np.array(values[min(i+2,len(values)-1)])
        count=max(3,round(abs(v1[0]-v2[0])*.47))
        for j in range(count):
            t=j/count;tt=t*t;ttt=tt*t
            q=v1+(v2-v1)*t
            res=.5*(2*v1+t*(-v0+v2)+tt*(2*v0-5*v1+4*v2-v3)+ttt*(-v0+3*v1-3*v2+v3))
            result.append([q[0],*res[1:]])
    result.append(values[-1]);return result

def surface7(name,rows,count,fn,mat):
    pts=[];polys=[]
    for i,row in enumerate(rows):
        for j in range(count):
            a=tau*j/count
            pts.append(fn(row,a))
            if i:
                q=(i-1)*count+j
                c=(i-1)*count+(j+1)%count
                polys.append((q,c,c+count,q+count))
    return visible7(mesh(name,pts,polys,[mat],parent=hull,smooth=True))

if shot in ('coast','bowshock'):
    rim8=streamMat7('front')
    def shockline(x,a):
        d=267.6-x
        r=55.4*sqrt(1.-exp(-max(0.,d)*.0162))+.115*max(d,0.)
        edge=(1.+.032*sin(3*a+x*.021)+.017*cos(9*a-x*.037))*(1.+.024*smooth(d/41.))
        return (x+1.72,r*edge*cos(a),r*.894*edge*sin(a)-7.144+.068*d)
    surface7('Ion fringe',np.linspace(267.599,-336.,317),93,shockline,rim8)
for ix,(src7,dest7,energy7,colour7,size7) in enumerate([
    ((279,-19,-18),(219,-17,-6),596617.,(1.,.582,.322),49),
    ((210,-65,-21),(194,-36,-7),324545.,(1.,.146,.033),65),
    ((138,-16,-61),(164,-14,-6),728612.,(1.,.314,.074),85),
    ((57,-71,-24),(20,-35,-15),262751.,(1.,.172,.029),117),
    ((-99,-88,-27),(-112,-44,11),173577.,(1.,.231,.053),119),
    ((166,-43,65),(155,-15,27),138741.,(.926,.599,.316),117),
    ((-218,-43,-62),(-202,-11,-16),141226.,(1.,.211,.127),79)]):
    lamp=light('Radiative exchange',src7,dest7,colour7,0,size7,'AREA',27.,hull)
    fade(lamp.data,lambda t:hot7(originTime+clock8(t,sec,fps)-.072*ix)*energy7*(1.+.057*sin(ix*2.84+(originTime+clock8(t,sec,fps))*4.917)),n=85)
