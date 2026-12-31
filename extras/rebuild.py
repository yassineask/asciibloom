from PIL import Image,ImageFont,ImageDraw
from pygments import lex
from pygments.lexers import CppLexer
from pygments.token import Token as T
from pathlib import Path

root = Path(__file__).resolve().parent.parent
assets = root / "assets"
font = str(root / "extras/fonts/DejaVuSansMono.ttf")
bold = str(root / "extras/fonts/DejaVuSansMono-Bold.ttf")
with open(assets/'atlas.raw','wb') as f:
    for n in range(6,41):
        ft=ImageFont.truetype(bold if n<24 else font,4*n)
        for i in range(32,127):
            im=Image.new("L",(n*4,n*4))
            d=ImageDraw.Draw(im)
            d.text((2*n,1.88*n),chr(i),font=ft,anchor='mm',fill=255)
            f.write(im.resize((n,n),Image.Resampling.LANCZOS).tobytes())
src=(root/"src/garden.cpp").read_text(encoding="utf-8")
src=src[src.index('// Rosa'):src.index('// End garden')].replace('    ','  ')
ft=ImageFont.truetype(font,17)
im=Image.new('RGB',(1080,24*(src.count('\n')+2)))
d=ImageDraw.Draw(im)
x,y=110,0
for k,v in lex(src,CppLexer()):
    col=('#849ca5' if k in T.Comment else '#ffc38e' if k in T.Literal.Number else '#a3efcc' if k in T.Literal.String else '#ff98bf' if k in T.Keyword else '#9bdbf0' if k in T.Name.Function else '#a0a4bf' if k in T.Punctuation else '#dfdbea')
    for i,s in enumerate(v.split('\n')):
        if i:
            x,y=110,y+24
        if s:
            d.text((x,y),s,font=ft,fill=col)
            x+=ft.getlength(s)
for i in range(im.height//24):d.text((42,24*i),str(i+1).rjust(3),font=ft,fill='#747483')
d.line((93,0,93,im.height),fill='#403341')
(assets/'code.raw').write_bytes(im.tobytes())
print('Updated ASCII glyphs and scrolling source.')
