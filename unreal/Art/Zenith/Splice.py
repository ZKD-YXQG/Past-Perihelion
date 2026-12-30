"""Original 60 Hz EDL. Addresses are half-open on the programme, 1-based on a roll.
A transition borrows exposures on both sides of its cut. It never shifts a contact
sound, the six cinematic gates, the optional captions, or the duration of the score.
"""
# SPDX-License-Identifier: MIT
from typing import NamedTuple

class Shot(NamedTuple):
    out:int
    roll:str
    src:int
    method:str
    handle:int
    cn:str
    en:str
    still:int

# 12 earlier gantry views are on the common 'assembly' negative. The new
# carriage actually clears the nozzle before the tugs leave. Keep the
# shoulder-cam, seal and door on their original sound sync marks.
Yard=[
    Shot(202,'IrisC',1,'first',0,'船坞的眼睛','Inspection iris',108),
    Shot(284,'assembly',68,'spark',9,'龙骨焊车','Keel weld',43),
    Shot(396,'assembly',265,'crane',8,'主机轴承座','Bearing race',47),
    Shot(547,'assembly',422,'match',0,'六机归位','Engine cradles',113),
    Shot(661,'Departure',10,'focus',10,'撤离千斤顶','Jack release',39),
    Shot(756,'assembly',660,'shade',12,'耐压段下放','Pressure train',54),
    Shot(936,'assembly',757,'cut',0,'舱段轴向收紧','Collar preload',100),
    Shot(1116,'assembly',937,'copper',13,'反应堆与工质罐','Power and propellant',115),
    Shot(1296,'assembly',1117,'match',0,'CP-171 锁环','Bayonet coupling',107),
    Shot(1476,'assembly',1297,'seam',13,'D07 隔离门','First passage',119),
    Shot(1552,'assembly',1497,'tunnel',16,'合壳前的剖面','Last open section',37),
    Shot(1738,'assembly',1673,'cut',0,'舷侧蒙皮','Shell closure',98),
    Shot(1851,'Departure',155,'focus',8,'百叶热试','Heat rejection test',64),
    Shot(1985,'assembly',1881,'match',0,'散热翼展开','Radiator deployment',91),
    Shot(2160,'Departure',316,'glare',14,'拖船撤离','Clear of the carriage',116),
    Shot(2400,'join',1,'cut',0,'三号推进器','Seam weld',121),
    Shot(2760,'bootstrap',1,'fade',22,'总线自检','Bus diagnostics',253),
    Shot(3180,'genesis',1,'pupil',27,'六路回声','First light',329),
    Shot(3480,'post',1,'bloom',17,'主控上线','On the bridge',192)]
Berth=[
    Shot(540,'Departure',511,'first',0,'离港点火','Departure burn',261),
    Shot(1500,'crossing',1,'trail',24,'清洁车请求通行','K-04 requests entry',486),
    Shot(2520,'vault',1,'continuous',0,'休眠区','Stasis ward',317),
    Shot(3360,'stasis',1,'rack',26,'最后的值班员','Last watch',459)]
Approach=[
    Shot(324,'limb',1,'first',0,'环面以外','Before the rings',131),
    Shot(562,'Holdover',3,'hours',29,'远航守时','Keeping time',73),
    Shot(1140,'limb',563,'pupil',27,'埃吉尔与曙光','Aegir and Eos',264),
    Shot(2040,'wake',1,'shade',14,'穿越环面','The ring plane',561),
    Shot(2460,'shield',1,'cut',0,'偏转护盾','Deflection',313),
    Shot(2940,'interrupt',1,'bus',10,'冲击越限','Impact threshold',365),
    Shot(3420,'sentience',1,'pupil',19,'棱镜唤醒','Wake pulse',255),
    Shot(3840,'answer',1,'beam',16,'驾驶舱接管','Bridge takeover',253)]
Front=[
    Shot(540,'nova',1,'first',0,'超新星','The radiation front',391),
    Shot(720,'flash',1,'nova',17,'母线过载','Bus surge',161),
    Shot(1068,'failure',1,'cut',0,'惯导失效','Loss of guidance',166),
    Shot(1248,'Holdover',264,'match',0,'舰钟切换至独立电源','Holdover cell',147),
    Shot(1320,'failure',529,'bus',7,'信号丢失','Signal loss',35),
    Shot(1680,'disconnect',1,'burnout',11,'棱镜断联','Link loss',211)]
Strike=[
    Shot(900,'graze',1,'first',0,'左舷擦碰','Port-side impacts',401),
    Shot(1500,'corehit',1,'crane',6,'推进舱破裂','Drive breach',231)]
Land=[
    Shot(840,'coast',1,'first',0,'掠过晨昏线','Limb crossing',465),
    Shot(1560,'bowshock',1,'continuous',0,'再入大气层','Atmospheric entry',372),
    Shot(2160,'strikeice',1,'impact',6,'首次触冰','Ice impact',318),
    Shot(2566,'hush',1,'powder',32,'冰原残骸','On the ice',217),
    Shot(2820,'Holdover',463,'night',30,'仍在计时','Still ticking',181),
    Shot(3300,'pulse',1,'echo',18,'触地重启','Ground restart',365)]
REELS=dict(Yard=Yard,Berth=Berth,Approach=Approach,Front=Front,Strike=Strike,Land=Land)
NATIVE={'assembly','limb','wake','shield','interrupt','answer','sentience','graze','corehit','coast','bowshock','strikeice'}
NEW={'IrisC':212,'Departure':1050,'Holdover':718}
def segments(reel):
    address=over=0
    for shot in REELS[reel]:
        frames=shot.out-address
        if not (frames>shot.handle+over and shot.src>=1 and 0<=shot.still<frames):
            raise ValueError(shot)
        yield address,frames,shot
        address=shot.out;over=shot.handle

if __name__=='__main__':
    import sys
    from pathlib import Path
    sys.path.insert(0,str(Path(__file__).resolve().parents[1]/'Prologue'))
    from PrismReel import length,times
    for (name,group),t in zip(REELS.items(),times,strict=True):
        for start,size,shot in segments(name):
            a=shot.src;b=a+size-1
            assert b<=(NEW[shot.roll] if shot.roll in NEW else length[shot.roll]*60)
            if shot.roll=='Departure':
                assert any(i<=a<=b<=j for i,j in [(1,130),(141,289),(301,499),(511,1050)])
            if shot.roll=='assembly':
                strips=[0,216,396,576,756,936,1116,1296,1476,1656,1872,2016,2160]
                assert any(i<a<=b<=j for i,j in zip(strips,strips[1:])),shot
        assert group[-1].out==60*t
        print(name,len(group),'shots',sum(bool(q.handle) for q in group),'optical joins',group[-1].out)
    print('ZENITH_EDIT',sum(map(len,REELS.values())),sum(t[-1].out for t in REELS.values()))
