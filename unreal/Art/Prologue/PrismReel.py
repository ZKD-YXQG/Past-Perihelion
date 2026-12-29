"""The six playable sequences. All times are local to a clip. Player input sits between clips."""
from pathlib import Path
from Edit import length as source_time
# 900 distinct bridge frames. Enter the prism only after the safety
# dwelling time. Publish the takeover on the bridge after the six replies.
original={**source_time,'interrupt':8,'answer':7}
def camera_source(name):
    return ('interrupt',480) if name=='answer' else (name,0)
from FrameCut import span9,RELAY_SHOTS
length={**original,**span9,'interrupt':8}
import json
segments=[
    ('Yard',['assembly','join','bootstrap','genesis','post']),
    ('Berth',['burn','crossing','vault','stasis']),
    ('Approach',['limb','wake','shield','interrupt','sentience','answer']),
    ('Front',['nova','flash','failure','disconnect']),
    ('Strike',['graze','corehit']),
    ('Land',['coast','bowshock','strikeice','hush','pulse'])]
times=[sum(length[k] for k in keys) for _,keys in segments]
assert times==[58,56,64,28,25,55],times
# Twenty-five camera rolls, twenty-six editorial sections.
new={k for _,cuts in segments for k in cuts}
held={k for k in new if camera_source(k)[0] not in RELAY_SHOTS}
dialogue=[
    [
        (.96,3.5,'SOL  /  III     •     GEO  35 786 KM','地球同步轨道，开普勒船坞。','Earth geostationary orbit. Kepler Yard.'),
        (18.65,21.55,'ASTERIA 07    /    CP 171','对接左舷工质主管。锁紧，检查密封。','Mate the port feed line. Lock and test the seal.'),
        (12.14,15.84,'KEPLER    /    03','第三号推进器，焊缝合拢。','Thruster three. Seam closed.'),
        (16.51,21.72,'KEPLER    /    POWER ON','船坞接通主电源。时钟同步，开始逐区自检。','The yard connects main power. Clocks agree. Testing each sector.'),
        (22.65,28.49,'PRISM    /    FIRST LIGHT','六条控制链路接通，主控时钟同步。','Six control links online. Primary clock synchronized.'),
        (29.22,33.73,'PRIMARY    /    ONLINE','主控接管。地球同步轨道，姿态稳定。','Primary has control. Attitude stable in geostationary orbit.')],
    [
        (.73,5.91,'DEPARTURE    /    SIX OF SIX','六台发动机依次点火。船坞解除牵引。','All six engines have fired. The yard lets us go.'),
        (10.56,15.48,'DECK  07    /    K-04','走廊里，只剩四号清洁车还在值班。','Only the little floor scrubber is still on duty in the passage.'),
        (15.73,20.64,'AIRLOCK    /    SERVICE','四号申请通行。两侧气压一致，准许进入。','K-04 requests entry. Pressure equal on both sides. Door released.'),
        (24.3,30.4,'CRYO    /    NIGHT SHIFT','休眠区降温，转入夜间照明。','Cooling the ward. Switching to night lighting.'),
        (31.25,35.64,'CRYO    /    FINAL BANK','还有三个人等我确认体征。','Three more sets of vitals to check.'),
        (36.64,41.27,'BAY    /    065  ·  069','沈牧。叶乔。','Mu Shen. Qiao Ye.'),
        (42.1,46.57,'BAY    /    073','贺岚最后一个睡去。该设定航向了。','Lan He is the last to sleep. Time to set our course.')],
    [
        (1.17,7.02,'AEGIR    /    APPROACH','很久以后，基础航控拍下了这些画面。','Much later, the flight controller recorded these images.'),
        (9.16,14.71,'EOS    /    TARGET','气态巨行星埃吉尔。我们的目的地是它的卫星「曙光」。','Aegir, a gas giant. Our destination is its moon, Eos.'),
        (16.45,23.46,'EOS    /    EQUATOR','预定着陆区在赤道。气候温和，地表无冰。','Planned landing zone at the equator. Temperate and ice-free.'),
        (24.21,29.17,'GUIDANCE    /    RING PLANE','接近碎石环。基础航控请求偏转护盾待命。','Approaching the debris ring. Flight control arms the deflectors.'),
        (30.02,32.86,'RADAR    /    K12','碎石正横穿航道。','Rock fragments cross the approach.'),
        (33.02,36.85,'DEFLECTOR    /    ACTIVE','偏转场把迎面而来的碎石弹开。','The field deflects the incoming rocks.'),
        (40.17,41.94,'K12    /    RECHARGE','间隔 1.2 秒，回充 2.8 秒。','Wave gap 1.2 s. Recharge 2.8 s.'),
        (42.00,43.86,'GUIDANCE    /    LIMIT','需转 1.8°，上限 0.6°。','Turn needed 1.8°. Limit 0.6°.'),
        (43.92,47.17,'WATCHDOG    /    HANDOVER','冲击载荷越限。请求唤醒主控。','Impact limit exceeded. Requesting primary wake.'),
        (47.41,51.26,'PRISM    /    WAKE PULSE','唤醒脉冲已到达。六条通路正在接入。','Wake pulse received. Opening six links.'),
        (56.21,59.72,'DEFLECTOR    /    HANDOFF','主控已接管。航向保持，偏转线圈切换。','Primary in control. Heading held. Deflectors switched.')],
    [
        (.52,4.19,'DEEP FIELD    /    TRANSIENT','另一束光越过了碎石环。','Another light reaches across the ring.'),
        (4.47,7.3,'OPTICAL    /    SUPERNOVA','超新星爆发的辐射前沿抵达。','A radiation front from a supernova.'),
        (7.5,10.11,'BUS  A    /    SURGE','主母线浪涌。隔离受损线路。','Surge on the primary bus. Isolating damaged lines.'),
        (10.32,14.61,'RADAR    /    NOISE','雷达上还看得见回波。我分不清哪些是真的。','The radar still shows echoes. I cannot tell which are real.'),
        (14.76,19.71,'GUIDANCE    /    REFERENCE LOST','导航丢失姿态基准，护盾线圈停止回充。','Guidance loses its reference. The coils stop charging.'),
        (20.31,23.03,'PRISM    /    LINK LOSS','同一刻，六道门逐一断联。','At that instant, all six gates go offline.'),
        (23.22,25.79,'CORE    /    DEGRADED','我只剩最后一次点火的时间。','I have time for one last burn.')],
    [
        (.62,4.71,'FALLBACK    /    LOCKED','已锁定曙光，无法保证着陆位置。','Eos intercept confirmed. Landing site uncertain.'),
        (5.32,10.64,'K12    /    PORT SIDE','碎石在撕开左舷的装甲。还有一块更大的。','Fragments rake the port armour. Something larger follows.'),
        (12.22,15.37,'DEFLECTOR    /    ZERO','护盾再也没有亮起来。','The shield stays dark.'),
        (15.88,21.56,'DRIVE    /    PORT','推进核心被击穿。六台主机停转，电网过载。','Core breached. Six drives offline. Grid overload.')],
    [
        (1.2,7.4,'INERTIAL    /    EOS','主计算机离线。星舰沿最后的航向滑入曙光的阴影。','Computer offline. Coasting into the shadow of Eos.'),
        (10.78,16.96,'ENTRY    /    ATMOSPHERE','舰艏开始升温。反推不可用。','Bow temperature rising. No retrothrust.'),
        (18.31,21.81,'GROUND    /    NO BRAKING','地表接近。','Terrain closing.'),
        (24.23,28.79,'BLACK BOX    /    IMPACT','惯性记录中断。','Inertial record ends.'),
        (34.51,40.33,'EOS    /    ICE FIELD','雪掩住了半截舰身。','Snow covers half the hull.'),
        (43.65,47.16,'WATCHDOG    /    00:01','触地后备电路，接通。','Ground-contact circuit closed.'),
        (48.1,50.83,'PRIMARY    /    RESUME','主控恢复供电，开始自检。','Primary power restored. Running diagnostics.')]
]
def conform(cuts,sec):
    # Keep incident cues on their source frame as each shot changes length.
    new_time=0
    for take in cuts:
        old=original['foundry' if take=='assembly' else take]
        if sec<=old:return new_time+sec*length[take]/old
        new_time+=length[take];sec-=old
    raise ValueError(sec)
for index,(_,takes) in enumerate(segments):
    dialogue[index]=[(a,b,*fields) if index==0 and j<2 else
                     (conform(takes,a),conform(takes,b),*fields)
                     for j,(a,b,*fields) in enumerate(dialogue[index])]
def flatten():
    for i,seq in enumerate(dialogue):
        t=0
        for a,b,tag,zh,en in seq:
            assert t<=a<b<=times[i];t=b
            yield i,a,b,tag,zh,en
if __name__=='__main__':
    def q(s):return 'TEXT('+json.dumps(s,ensure_ascii=False)+')'
    path=Path(__file__).resolve().parents[2]/'Source/PastPerihelion/PrismCaptions.inc'
    path.write_text('// From Art/Prologue/PrismReel.py\n'+''.join('{%d,%.3ff,%.3ff,%s,%s,%s},\n'%(i,a,b,q(tag),q(zh),q(en)) for i,a,b,tag,zh,en in flatten()),encoding='utf-8')
    print('PRISM',sum(times),len(list(flatten())))

    ark=["// Generated by Art/Prologue/PrismReel.py","export function prismSource(clip: number): Resource {"]
    for k,(name,keys) in enumerate(segments):
        ark.append("  if (clip === %d) { return $rawfile('uefiles/PastPerihelion/Content/Movies/%s_HD.mp4'); }"%(k+1,name))
    ark+=["  return $rawfile('uefiles/PastPerihelion/Content/Movies/Vigil.mp4');","}",
          "export function prismLine(clip: number, time: number, english: boolean): string {"]
    for i,start,end,tag,zh,en in flatten():
        ark.append(f"  if (clip === {i+1} && time >= {start:.3f} && time < {end:.3f}) {{ return english ? {json.dumps(en,ensure_ascii=False)} : {json.dumps(zh,ensure_ascii=False)}; }}")
    ark+=["  return '';","}",""]
    (path.parents[3]/'harmony/Native/PrismFilm.ets').write_text('\n'.join(ark),encoding='utf-8')
