// SPDX-License-Identifier: MIT
#include "PrismJourney.h"
#include <cassert>
#include <vector>
#include <iostream>
#include <cstring>
namespace P=PP7;

static P::Journey copyState(P::Journey j,bool current=true){
    P::Journey out;
    std::vector<unsigned char> b;
    auto emit=[&](auto& n){auto* p=reinterpret_cast<unsigned char*>(&n);b.insert(b.end(),p,p+sizeof n);};
    auto save=[&](auto&... n){(emit(n),...);};
    j.Fields(save,true,true,current);
    size_t off=0;
    auto get=[&](auto& n){std::memcpy(&n,b.data()+off,sizeof n);off+=sizeof n;};
    auto load=[&](auto&... n){(get(n),...);};
    out.Fields(load,true,true,current);
    assert(off==b.size()&&out.Valid());
    return out;
}
int main(){
    P::Journey doc;
    assert(!doc.TestSystem(1));
    doc.Change(P::Checklist);
    assert(!doc.TestSystem(-1)&&!doc.TestSystem(3));
    assert(!doc.ReadyForDeparture());
    assert(doc.TestSystem(0));
    doc.Console.Elapsed=1.e12;assert(!doc.Valid());
    doc.Console.Elapsed=-1.;assert(!doc.Valid());
    doc.Console.Elapsed=0;
    doc.Console.Running=1;assert(!doc.Valid());
    doc.Console.Running=0;
    P::Journey v3=copyState(doc,false);
    assert(!v3.Testing()&&v3.Marks==0&&v3.Console.ReserveUsed==0);
    int checks=0;
    for(int rate:{15,24,30,50,60,72,90,120,144,240}){
        int order[]={0,1,2};
        do{
            const double dt=1./rate;
            P::Journey q;q.Change(P::Checklist);
            int marks=0;bool mains[6]={},jets[12]={},deflect[4]={};
            for(int row:order){
                assert(q.TestSystem(row)&&!q.ReadyForDeparture());
                assert(!q.TestSystem(row)&&!q.TestSystem((row+1)%3));
                double t=0;
                while(q.Testing()){
                    assert(q.Valid()&&q.Marks==marks);
                    auto& c=q.Console;
                    for(int i=0;i<6;++i)mains[i]|=c.Main(i)>.27f;
                    for(int i=0;i<12;++i)jets[i]|=c.Jet(i)>.4f;
                    for(int i=0;i<4;++i)deflect[i]|=c.Field(i)>.95f;
                    P::Prop::Loads load;
                    for(int i=0;i<12;++i)load.Add(P::Prop::Trim[i],c.Jet(i));
                    assert(load.Force.Norm()<.01);
                    assert(c.Jet(0)*c.Jet(1)==0&&c.Jet(2)*c.Jet(4)==0);
                    assert(c.Jet(0)==c.Jet(7)&&c.Jet(1)==c.Jet(6));
                    assert(c.Jet(2)==c.Jet(10)&&c.Jet(4)==c.Jet(8));
                    if(row!=1)assert(c.Jet(0)==0&&c.Main(0)==0&&c.Field(2)==0);
                    if(t>=6&&row==0){assert(c.Sealed()==9);assert(c.Differential(8)>4.79f);}
                    if(t>=6.1&&row==2)assert(c.LivePlant()==4);
                    if(t>=1.5&&t<1.5+dt){
                        auto replay=copyState(q);assert(replay.Console.Elapsed==c.Elapsed&&replay.Readout==row);
                        q=replay;
                    }
                    int result=q.TestTick(dt);
                    assert(result==(q.Testing()?-1:row));
                    t+=dt;++checks;
                    assert(t<10.);
                }
                marks|=1<<row;
                assert(q.Marks==marks&&q.Valid()&&q.Console.Elapsed==0);
                assert(q.ReadyForDeparture()==(marks==7));
            }
            for(bool bit:mains)assert(bit);
            for(bool bit:jets)assert(bit);
            for(bool bit:deflect)assert(bit);
            assert(q.TestSystem(1)&&!q.ReadyForDeparture());
            assert(q.TestTick(12.)==1&&q.Marks==7);
            q.Change(P::Pilotage);
            assert(!q.Testing()&&!q.TestSystem(0));
            for(int interlock=0;interlock<=3;++interlock){
                q.Change(P::Safing);
                q.Interlocks=interlock;
                for(int i=0;i<30*rate-1;++i){
                    assert(!q.SafingTick(dt));
                    if(i==rate*18){
                        q=copyState(q);
                        assert(q.Interlocks==interlock&&std::abs(q.Console.Remaining()-(12.-dt))<.0001);
                    }
                }
                assert(q.SafingTick(dt)&&q.Interlocks==3&&q.Console.Remaining()<1.e-5);
                q.Change(P::DescentFilm);assert(!q.SafingTick(30.)&&q.Valid());
            }
            q.Change(P::Safing);
            assert(!q.SafingTick(12.5)&&!q.SafingTick(16.919));
            assert(q.SafingTick(.9));
            q.Change(P::Safing);q.Console.Close();assert(!q.SafingTick(.51));
            assert(q.SafingTick(.03));
        }while(std::next_permutation(order,order+3));
    }
    std::cout<<"RELAY_RULES_OK "<<checks<<" steps, all six orders, ten frame rates, six engines, twelve jets, four coils, saves and hard cutoff\n";
}
