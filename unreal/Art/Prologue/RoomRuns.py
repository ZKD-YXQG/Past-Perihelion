"""Interactive cross references for the yard. Every pin comes from a physical opening or a hose end."""
# SPDX-License-Identifier: MIT
from ServicePlan import room
from FramesPlan import manifest
import math

def register(yard,walk):
    all_edges=manifest()['edges']
    doors={(kind,key):(x,y,z+dict(ROOM=1.384,BYPASS=1.384,SPINE=1.5275,LADDER=.023)[kind])
           for kind,key,(x,y,z),_ in yard.doors}
    points={}
    def pin(p):
        v=tuple(round(coord,5) for coord in p)
        return points.setdefault(v,len(points))
    cable=[]
    gates=[]
    rows=[]
    for choice in range(180):
        deck=choice//30+5
        bay=choice%30//2
        side='PS'[choice%2]
        end=room(deck,bay,side)
        hall=f'{deck:02}-{bay+1:02}-X'
        assert [hall,end,'mezzanine' if choice==114 else 'door'] in all_edges
        def path(net,start,dest):
            raw=walk(net,start,dest)
            assert raw[0]==yard.nodes[start]['pos'] and raw[-1]==yard.nodes[dest]['pos']
            stream=[pin(p) for p in raw]
            offset=len(cable)
            cable.extend(stream)
            assert all(p!=q for p,q in zip(stream,stream[1:]))
            return (offset,len(stream),sum(math.dist(p,q) for p,q in zip(raw,raw[1:])))
        power=path('ELEC','RX-'+side,'E-'+end)
        inlet=path('AIR','ENV-P','AIR-'+end)
        outlet=path('EXHAUST','EXHAUST-'+end,'ENV-S')
        start=len(gates)
        def door(kind,tag,other):
            assert 0<=other<180 and other!=choice
            gates.append((pin(doors[kind,tag]),other,('SPINE','BYPASS','ROOM','LADDER').index(kind)))
        for step in [-1,1]:
            if not 0<=bay+step<15:continue
            joint=max(bay,bay+step)
            rescue=deck==7 and side=='P' and joint in (6,7)
            if rescue:
                left,right=room(deck,joint-1,side),room(deck,joint,side)
                assert [left,right,'rescue bypass'] in all_edges
                door('BYPASS',f'RESCUE-{joint}',choice+2*step)
            else:
                tag=f'{deck:02}-{joint+1:02}-X'
                assert [f'{deck:02}-{joint:02}-X',tag,'pressure door'] in all_edges
                door('SPINE',tag,choice+2*step)
        # The ward banks share an open volume. Do not invent a door between them.
        tag=hall[:-1]+side
        if ('ROOM',tag) in doors:door('ROOM',tag,choice^1)
        for other in (deck-1,deck+1):
            upper=min(deck,other)
            tag=f'{upper:02}-{bay+1:02}-T'
            if ('LADDER',tag) in doors:
                assert [tag[:-1]+'X',f'{upper+1:02}-{bay+1:02}-X','ladder'] in all_edges
                door('LADDER',tag,choice+(other-deck)*30)
        count=len(gates)-start
        assert 2<=count<=5
        rows.append((end,power,inlet,outlet,start,count))
    assert max(len(rows),len(cable),len(gates),len(points))<65536
    assert rows[114][0]==rows[144][0]=='09-13-P'
    assert len({key for key,*_ in rows})==179
    for i,(*_,start,count) in enumerate(rows):
        for vertex,other,kind in gates[start:start+count]:
            *_,a,n=rows[other]
            assert any(target==i and k==kind and (kind==2 or vertex==v)
                       for v,target,k in gates[a:a+n]),(i,other,kind)
    return list(points),cable,gates,rows

def write_table(study):
    points,cable,gates,rows=study
    yield '// Generated from the same deck openings and radiused pipes as the yard model.'
    yield 'namespace PPLeads {'
    yield 'struct Spot {float X,Y,Z;};'
    yield 'struct Span {uint16 First,Size; float Metres;};'
    yield 'struct Door {uint16 Pin,To,Style;};'
    yield 'struct Entry {Span Power,Inlet,Return; uint16 First,Count;};'
    yield 'inline constexpr Spot Anchors[]={'
    for p in points:yield '    {%.5ff,%.5ff,%.5ff},'%p
    yield '};'
    yield 'inline constexpr uint16 Via[]={'
    for j in range(0,len(cable),24):yield '    '+','.join(map(str,cable[j:j+24]))+','
    yield '};'
    yield 'inline constexpr Door Links[]={'
    for gate in gates:yield '    {%d,%d,%d},'%gate
    yield '};'
    yield 'inline constexpr Entry Rooms[]={'
    for end,power,inlet,outlet,start,count in rows:
        row=','.join('{%d,%d,%.5ff}'%p for p in (power,inlet,outlet))
        yield '    {%s,%d,%d}, // %s'%(row,start,count,end)
    yield '};'
    yield 'static_assert(UE_ARRAY_COUNT(Rooms)==180);'
    yield '}'
