"""Pressure-sealed aprons around the reconstructed plant. No wall at the
approach on the near side. The crossways, lifts and pipes tell which parts
were cannibalised. Units remain in centimetres for direct staging."""
def apron(g,k):
    # Two-module service sledges, an insulated return, cross bracing,
    # numbered inspection cassettes and a row of status lamps.
    hot=k in (1,3,8,12,13)
    industry=k in (2,4,5,7,12,13)
    north=828 if k in (4,10,12,15) else 666
    width=851 if k not in (4,8,10) else 721
    if k==5:width=1146
    for side in [-1,1]:
        x=width*side
        edge=north*.5
        g.box((x,edge+13,38),(304,north+321,57),fe)
        for j in range(12):
            y=-113+(north+314)*j/12
            g.box((x,y,78),(282,67,18),inox if j%4 else blue)
            for s0 in [-1,1]:
                g.box((x+s0*127,y,89),(8,48,8),black)
            if j%3==1:
                g.rod((x,y,17),(x,y,-281),39,black,7)
                g.rod((x-151,y,174),(x-151,y,34),6,amber,6)
                g.box((x-151,y,181),(18,18,18),warm)
        g.rod((x-151,-97,171),(x-151,north+116,171),5,inox,6)
        g.rod((x-151,-97,127),(x-151,north+116,127),4,inox,6)
        g.box((x,278,4),(308,91,41),blue)
        # Pipe socks return through the open lee side of the shelter.
        for i in range(3):
            u=side*(144+i*46)
            v=side*(width-211-i*51)
            z=122+47*i
            g.cable([(u,201,z),(u,364,z),(u+side*136,502,z),(v,502,z),(v,north,z),(v+side*193,north,z)],17,amber if i==0 else inox if i==1 else black,8)
            for j in range(3):
                g.ring((v,533+39*j,z),Y,22,9,12,fe if j!=1 else blue,8)
        if side<0:
            if hot:
                tank(g,x,north-121,108,127,432,iv)
                g.rod((x,north-121,553),(x,north-121,762),42,black,16)
                g.ring((x,north-121,731),Z,71,35,74,amber,16)
                g.ring((x,north-121,775),Z,53,21,17,lit,16)
            elif industry:
                for j in range(3):g.box((x,491,161+j*123),(266,401,106),blue if j==2 else amber)
                for j in [-1,1]:g.box((x+j*93,491,277),(34,417,378),fe)
            else:
                solar(g,x,north-234,303,382)
            if k in (2,3,5,6,7):
                trunk(g,x,-19,91,274,252,241,iv)
        elif k in (2,6,8,10,11,12,14,15,16):
            trunk(g,x,north-138,97,274,472,237,amber if k in (2,11,14) else iv)
        elif k in (3,9,13):
            for j in range(2):tank(g,x,north-23-j*271,99,113,267,iv)
        elif k in (1,4,5,7):solar(g,x,north-137,221,296)
        if k in (1,4,7,8,11,12,16):
            g.rod((x+side*153,-109,53),(x+side*153,-109,517),9,fe,7)
            g.box((x+side*153,-109,517),(41,53,27),amber)
            g.box((x+side*153,-127,499),(44,42,18),warm)
            g.rod((x+side*153,-109,518),(x+side*153,-109,631),5,black,6)
    g.box((0,north,42),(width*1.87,203,55),fe)
    for j in range(17):
        x=(j-8)*width/9
        g.box((x,north,74),(width/9.2,186,22),blue if j%3 else inox)
        if j%3==0:
            g.box((x,north+114,133),(17,17,173),amber)
            g.box((x,north+114,198),(21,21,16),warm)
    if k in (1,3,6,7,9,10,11,12,16):
        lattice(g,(-width+217,north+101,317),(width-217,north+101,317),55,12)
        for side in (-1,1):
            g.rod((side*(width-217),north+101,-83),(side*(width-217),north+101,344),27,amber)
        for j in range(3):
            g.rod((-width+217,north+66,372+j*23),(width-217,north+66,372+j*23),11,fe if j else amber,8)
            g.rod((-width+217,north+12,342+j*13),(width-217,north+12,342+j*13),7,lit if not j else black,6)
    if k==8:
        for j in range(3):
            g.lathe(((j-1)*316,north+182,146),Y,[(-157,131),(157,131)],pv,18)
            for i in range(5):g.ring(((j-1)*316,north+44+72*i,146),Y,137,26,11,iv if i%2 else warm,18)
    if k==5:
        # Pressure lamps over the new entrance, never part of the original crash.
        for j in [-1,1]:
            g.rod((j*342,-414,14),(j*342,-414,474),41,blue,9)
            g.rod((j*364,-414,426),(0,-414,571),41,iv,9)
            g.rod((j*321,-414,374),(0,-414,506),17,warm,9)
    if k==2:
        for j in range(6):
            g.box((511+49*j,-371,21+j*19),(303,38,73),amber if j==1 else inox,(0,.151*j,-.661))
