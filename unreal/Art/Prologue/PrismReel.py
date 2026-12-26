"""The six playable sequences. All times are local to a clip. Player input sits between clips."""
from pathlib import Path
from Edit import length,prism_takes,pickups
import json
segments=[
    ('Yard',['foundry','join','post']),
    ('Berth',['burn','crossing','vault','stasis']),
    ('Approach',['limb','wake','shield','interrupt','sentience']),
    ('Front',['nova','flash','failure','disconnect']),
    ('Strike',['graze','corehit']),
    ('Land',['coast','bowshock','strikeice','hush','pulse'])]
times=[sum(length[k] for k in keys) for _,keys in segments]
assert times==[21,47,60,26,22,51],times
new={k for k,_,_ in prism_takes+pickups}
dialogue=[
    [
        (1.1,5.7,'SOL  /  III     •     GEO  35 786 KM','地球同步轨道，开普勒船坞。','Earth geostationary orbit. Kepler Yard.'),
        (6.27,11.67,'ASTERIA    /    FRAME  007','在我醒来之前，船坞的摄像机记下了这一切。','The shipyard cameras saw this before I did.'),
        (12.14,15.84,'KEPLER    /    03','第三号推进器，焊缝合拢。','Thruster three. Seam closed.'),
        (16.62,20.78,'PRIMARY    /    SELF-TEST','自检通过。我是星舰主控。第一次睁眼，我看见了地球。','Self-test passed. I am the ship’s core. The first thing I see is Earth.')],
    [
        (.73,5.91,'DEPARTURE    /    SIX OF SIX','六台发动机依次点火。船坞解除牵引。','All six engines have fired. The yard lets us go.'),
        (10.86,16.2,'DECK  07    /    LAST WATCH','最后一班值勤结束，过道里的脚步声渐渐少了。','The last watch ends. Footsteps fade from the passage.'),
        (17.08,21.76,'TRANSFER    /    02','他们走进各自的休眠区，把清醒的时间留给我。','They enter their berths. The waking hours are mine.'),
        (24.3,30.4,'CRYO    /    96%','我按顺序关掉了八层甲板的照明。','One by one I turn off the lights on eight decks.'),
        (31.25,35.64,'CRYO    /    FINAL BANK','只剩最后一排。','One row left.'),
        (36.64,41.27,'LIFE    /    017  ·  026','沈牧。叶乔。','Mu Shen. Qiao Ye.'),
        (42.1,46.57,'LIFE    /    003','贺岚最后一个睡去。该设定航向了。','Lan He is the last to sleep. Time to set our course.')],
    [
        (1.17,7.02,'AEGIR    /    APPROACH','很久以后，基础航控拍下了这些画面。','Much later, the flight controller recorded these images.'),
        (9.16,14.71,'EOS    /    00° 18′ N','气态巨行星埃吉尔。我们的目的地是它的卫星「曙光」。','Aegir, a gas giant. Our destination is its moon, Eos.'),
        (16.45,23.46,'EOS    /    EQUATOR','两极冰封。赤道附近有一条狭长的宜居带。','Ice caps cover both poles. A narrow strip at the equator is habitable.'),
        (24.21,29.17,'GUIDANCE    /    RING PLANE','接近碎石环。基础航控请求偏转护盾待命。','Approaching the debris ring. Flight control arms the deflectors.'),
        (30.02,32.86,'RADAR    /    K12','碎石正横穿航道。','Rock fragments cross the approach.'),
        (33.02,36.85,'DEFLECTOR    /    ACTIVE','偏转场把迎面而来的碎石弹开。','The field deflects the incoming rocks.'),
        (37.41,39.73,'FIELD    /    LOAD  01','冲击传到了驾驶舱。','A shock reaches the bridge.'),
        (39.97,44.44,'WATCHDOG    /    INTERRUPT','第二次冲击。值守程序开始恢复我的记忆。','A second shock. The watchdog starts restoring my memory.'),
        (45.29,51.32,'MAIN CORE    /    WAKE','我醒来时，撞击计数已经跳到了五。','By the time I wake, the impact counter reads five.'),
        (52.4,56.01,'PRISM    /    06 CONNECTED','六道门都亮着。舰桥、供电、屏障……','Six gates aglow. Navigation, power, shields…'),
        (56.44,59.73,'DEFLECTOR    /    HANDOFF','我接过护盾，开始分配线圈。','I take the field and start assigning coils.')],
    [
        (.52,4.19,'DEEP FIELD    /    TRANSIENT','另一束光越过了碎石环。','Another light reaches across the ring.'),
        (4.47,7.3,'OPTICAL    /    SUPERNOVA','超新星爆发的辐射前沿抵达。','A radiation front from a supernova.'),
        (7.5,10.11,'BUS  A    /    SURGE','主母线过载。','The main bus overloads.'),
        (10.32,14.61,'RADAR    /    NOISE','雷达上还看得见回波。我分不清哪些是真的。','The radar still shows echoes. I cannot tell which are real.'),
        (14.76,19.71,'GUIDANCE    /    REFERENCE LOST','导航丢失姿态基准，护盾线圈停止回充。','Guidance loses its reference. The coils stop charging.'),
        (20.31,23.03,'PRISM    /    LINK LOSS','一扇，又一扇。','One gate, then another.'),
        (23.22,25.79,'CORE    /    DEGRADED','我只剩最后一次点火的时间。','I have time for one last burn.')],
    [
        (.62,4.71,'FALLBACK    /    LOCKED','惯性平台已锁定曙光。','Inertial guidance is locked on Eos.'),
        (5.32,10.64,'K12    /    PORT SIDE','碎石在撕开左舷的装甲。还有一块更大的。','Fragments rake the port armour. Something larger follows.'),
        (12.22,15.37,'DEFLECTOR    /    ZERO','护盾再也没有亮起来。','The shield stays dark.'),
        (15.88,21.56,'DRIVE    /    PORT','推进核心被击穿。六台发动机，全部停机。','The drive core is breached. All six engines cut out.')],
    [
        (1.2,7.4,'INERTIAL    /    EOS','主计算机离线。惯性平台保持最后一次航向。','Main computer offline. Holding the last inertial vector.'),
        (10.78,16.96,'ENTRY    /    ATMOSPHERE','进入曙光大气层。反推不可用。','Entering the atmosphere of Eos. No retrothrust.'),
        (18.31,21.81,'GROUND    /    NO BRAKING','地表接近。','Terrain closing.'),
        (24.23,28.79,'BLACK BOX    /    IMPACT','惯性记录中断。','Inertial record ends.'),
        (34.51,40.33,'EOS    /    ICE FIELD','雪掩住了半截舰身。','Snow covers half the hull.'),
        (43.65,47.16,'WATCHDOG    /    00:01','触地后备电路，接通。','Ground-contact circuit closed.'),
        (48.1,50.83,'PRIMARY    /    RESUME','我又听见了自己的时钟。','I hear my clock again.')]
]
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
