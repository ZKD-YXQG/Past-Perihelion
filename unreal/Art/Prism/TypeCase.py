"""Make static, renamed SIL OFL subsets for UCanvas + Slate. Rerun after text changes."""
from pathlib import Path
from fontTools import subset
from fontTools.ttLib import TTFont
from fontTools.varLib.instancer import instantiateVariableFont
from argparse import ArgumentParser
p=ArgumentParser()
p.add_argument('--path',type=Path,default=Path('C:/Windows/Fonts'))
p.add_argument('--check',action='store_true')
a=p.parse_args()
project=Path(__file__).resolve().parents[2]
folder=project/'Content/Typography'

def possessive_advance(font):
    # The SC family supplies a full-em closing quote. In the English
    # copy this glyph marks possession (ship’s, Lina’s). Keep the actual
    # outline and left bearing, reserving at least as much trailing space
    # as leading space and at least the advance of the ASCII apostrophe.
    cmap=font.getBestCmap()
    name=cmap[0x2019]
    glyph=font['glyf'][name]
    left=font['hmtx'][name][1]
    width=max(font['hmtx'][cmap[0x27]][0],glyph.xMax+left)
    assert 0<=left and glyph.xMin>=0 and width<font['head'].unitsPerEm*.45
    return name,(width,left)

alphabet='近日点之后 棱镜 晨光 曙光 埃吉尔 原点 灰烬 主控 核心 调度 界面 苏醒 回声 档案 轨迹 英文 中文 ABCDEFGHIJKLMNOPQRSTUVWXYZ abcdefghijklmnopqrstuvwxyz · — – / ￥ № · ° °C ℃ % ¹ ² ³ × ≤ ≥ → ↓ ← ↑ + − ± ′ 。「」【】（）《》，、？！…：；'
# Preserve the pre-release set for existing labels in earlier saves.
alphabet+='虚腾副’'+''.join(chr(i) for i in range(32,127))
letters=alphabet
for f in (project/'Source/PastPerihelion').glob('*'):
    if f.suffix in ['.h','.inc','.cpp']:letters+=f.read_text(encoding='utf-8-sig')
for face,weight,stem in [('Sans',469,'Deck'),('Sans',673,'DeckStrong'),('Serif',521,'Display')]:
    src=TTFont(a.path/('Noto'+face+'SC-VF.ttf'))
    assert 'SIL Open Font License' in src['name'].getDebugName(13)
    cps=sorted(set(map(ord,letters))&set(src.getBestCmap()))
    where=folder/('Prism'+stem+'.ttf')
    if a.check:
        built=TTFont(where)
        stale=set(cps)-set(built.getBestCmap())
        assert not stale,''.join(map(chr,sorted(stale)))
        name,spacing=possessive_advance(built)
        assert built['hmtx'][name]==spacing,where
    else:
        src.recalcTimestamp=False
        opts=subset.Options()
        opts.name_IDs=['*'];opts.name_languages=['*'];opts.hinting=False
        sub=subset.Subsetter(options=opts);sub.populate(unicodes=cps);sub.subset(src)
        instantiateVariableFont(src,{'wght':weight},inplace=True)
        fontname='Prism '+stem
        for record in src['name'].names:
            if record.nameID in (1,3,4,6,16,17):
                key=record.nameID
                text=fontname.replace(' ','') if key==6 else 'Regular' if key==17 else fontname
                record.string=text.encode(record.getEncoding())
        name,spacing=possessive_advance(src)
        src['hmtx'][name]=spacing
        src.save(where)
    print('FONT7',stem,weight,len(cps),where.stat().st_size)
