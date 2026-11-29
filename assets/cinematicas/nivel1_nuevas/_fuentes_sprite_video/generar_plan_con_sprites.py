#!/usr/bin/env python3
"""Render local sprite animation for the Level 1 planning scene."""
import argparse
import json
import math
import subprocess
import wave
import audioop
from pathlib import Path
from PIL import Image, ImageDraw, ImageFont, ImageFilter
import imageio_ffmpeg

HERE = Path(__file__).resolve().parent
ASSETS = HERE.parents[2]
OUT = HERE.parent
W, H, FPS, COUNT = 768, 432, 20, 578
FONT = '/System/Library/Fonts/Supplemental/Georgia.ttf'
FONT_BOLD = '/System/Library/Fonts/Supplemental/Georgia Bold.ttf'
DATA = json.loads((ASSETS/'audio/SINCRONIA_NIVEL1_NUEVO.json').read_text())['plan_n1']
CUES = DATA['cues']
BG_BARN = Image.open(HERE/'granero_vacio.png').convert('RGB').resize((W,H),Image.Resampling.LANCZOS)
BG_ROAD = Image.open(HERE/'camino_vacio.png').convert('RGB').resize((W,H),Image.Resampling.LANCZOS)
SHEETS = {}
for name in ('bola_de_nieve','napoleon','boxer','vaca','oveja','gallina'):
    im=Image.open(ASSETS/'animaciones'/f'{name}_8x8.png').convert('RGBA')
    cw,ch=im.width//8,im.height//8
    SHEETS[name]={'front':[], 'right':[]}
    for direction, rows in (('front',(0,1)),('right',(6,7))):
        for row in rows:
            for col in range(8):
                cell=im.crop((col*cw,row*ch,(col+1)*cw,(row+1)*ch))
                bbox=cell.getbbox()
                SHEETS[name][direction].append(cell.crop(bbox) if bbox else cell)

with wave.open(str(ASSETS/'audio/plan_n1_voz.wav')) as wf:
    RATE, WIDTH, CHANNELS = wf.getframerate(), wf.getsampwidth(), wf.getnchannels()
    VOICE = wf.readframes(wf.getnframes())

def volume_at(t):
    start=max(0,int((t-.025)*RATE))*WIDTH*CHANNELS
    end=min(len(VOICE),int((t+.025)*RATE)*WIDTH*CHANNELS)
    return audioop.rms(VOICE[start:end],WIDTH) if end>start else 0

def sprite(name, direction, step, height, mouth=0):
    cell=SHEETS[name][direction][step%16]
    width=max(1,round(cell.width*height/cell.height))
    im=cell.resize((width,height),Image.Resampling.LANCZOS)
    # A restrained dark mouth opening makes the current speaker readable.
    if mouth>.1 and direction=='front' and name in ('bola_de_nieve','napoleon','boxer'):
        d=ImageDraw.Draw(im)
        x=width*.50; y=height*(.43 if name!='boxer' else .39)
        mw=max(4,int(width*.075)); mh=max(2,int(height*(.012+.020*mouth)))
        d.ellipse((x-mw,y-mh,x+mw,y+mh),fill=(44,23,25,190))
    return im

def put(img,name,direction,step,x,foot,height,mouth=0,glow=False,tilt=0):
    sp=sprite(name,direction,step,height,mouth)
    if tilt:
        sp=sp.rotate(tilt,resample=Image.Resampling.BICUBIC,expand=True)
    px=round(x-sp.width/2); py=round(foot-sp.height)
    shadow=Image.new('RGBA',(sp.width+30,24))
    sd=ImageDraw.Draw(shadow)
    sd.ellipse((15,7,sp.width+15,20),fill=(0,0,0,65))
    shadow=shadow.filter(ImageFilter.GaussianBlur(5))
    img.paste(shadow,(px-15,round(foot-15)),shadow)
    if glow:
        halo=Image.new('RGBA',(sp.width+18,sp.height+18))
        halo.alpha_composite(sp,(9,9))
        alpha=halo.getchannel('A').filter(ImageFilter.GaussianBlur(10)).point(lambda a:int(a*.28))
        hl=Image.new('RGBA',halo.size,(242,198,92,0));hl.putalpha(alpha)
        img.alpha_composite(hl,(px-9,py-9))
    img.alpha_composite(sp,(px,py))

def text_center(draw,xy,s,font,fill,stroke=0):
    draw.text(xy,s,font=font,fill=fill,anchor='mm',stroke_width=stroke,stroke_fill=(20,13,12,255))

def cue_at(t):
    for cue in CUES:
        if cue['start']<=t<cue['end']: return cue
    return None

def caption(img,cue):
    if not cue: return
    if 'BOLA_DE_NIEVE' in cue['id']: name,color='BOLA DE NIEVE',(206,223,235,255)
    elif 'NAPOLEON' in cue['id']: name,color='NAPOLEÓN',(229,169,129,255)
    else: name,color='BOXER',(227,199,141,255)
    overlay=Image.new('RGBA',(W,103))
    od=ImageDraw.Draw(overlay)
    for y in range(103): od.line((0,y,W,y),fill=(5,9,14,int(215*y/103)))
    img.alpha_composite(overlay,(0,H-103))
    d=ImageDraw.Draw(img)
    f_name=ImageFont.truetype(FONT_BOLD,15)
    f_text=ImageFont.truetype(FONT,19)
    d.text((W//2,H-79),name,font=f_name,fill=color,anchor='mm')
    words=cue['text'].split(); lines=[]; line=''
    for word in words:
        test=(line+' '+word).strip()
        if d.textlength(test,font=f_text)>690 and line:
            lines.append(line);line=word
        else: line=test
    if line: lines.append(line)
    if len(lines)>2:
        f_text=ImageFont.truetype(FONT,17)
        words=cue['text'].split();lines=[];line=''
        for word in words:
            test=(line+' '+word).strip()
            if d.textlength(test,font=f_text)>710 and line:lines.append(line);line=word
            else:line=test
        lines.append(line)
    for j,line in enumerate(lines):text_center(d,(W//2,H-53+j*25),line,f_text,(252,249,239,255),1)

def barn_frame(t):
    img=BG_BARN.convert('RGBA')
    cue=cue_at(t); speaker=cue['id'] if cue else ''
    amp=min(1,max(0,(volume_at(t)-550)/2700))
    # Animal placements remain stable throughout the debate.
    put(img,'vaca','front',0,64,271,93)
    put(img,'oveja','front',0,700,274,77)
    put(img,'gallina','front',0,125,314,48)
    put(img,'bola_de_nieve','front',int(t*2)%16,221+math.sin(t*2)*2,305,131,
        amp if 'BOLA_DE_NIEVE' in speaker else 0,'BOLA_DE_NIEVE' in speaker,
        3*math.sin(t*3) if 'BOLA_DE_NIEVE' in speaker else 0)
    put(img,'napoleon','front',int(t*1.4)%16,550+math.sin(t*1.4),305,134,
        amp if 'NAPOLEON' in speaker else 0,'NAPOLEON' in speaker,
        -2*math.sin(t*3.2) if 'NAPOLEON' in speaker else 0)
    # Boxer comes forward when he speaks and physically separates the pigs.
    bx=384; by=270 if t<15.8 else 270+min(40,(t-15.8)*28)
    put(img,'boxer','front',int(t*2.2)%16,bx,by,148,
        amp if 'BOXER' in speaker else 0,'BOXER' in speaker)
    d=ImageDraw.Draw(img)
    # Their rival plans are anchored to the physical map, not to an abstract graphic.
    if 1.4<t<16.5:
        q=min(1,(t-1.4)/1.5)
        pts=[(208,313),(282,290),(360,300),(437,276),(506,289)]
        for a,b in zip(pts,pts[1:]):
            x2=a[0]+(b[0]-a[0])*q;y2=a[1]+(b[1]-a[1])*q
            d.line((a,(x2,y2)),fill=(103,198,221,195),width=4)
        for p in pts[:max(1,int(len(pts)*q))]:d.ellipse((p[0]-4,p[1]-4,p[0]+4,p[1]+4),fill=(203,242,239,235))
    if 9.4<t<21:
        q=min(1,(t-9.4)/.7)
        d.line((510,300,510-105*q,300-33*q),fill=(223,111,69,230),width=5)
        d.ellipse((501,291,519,309),fill=(225,111,69,220))
    if 16.1<t<26.3:
        d.ellipse((352,287,376,311),outline=(248,219,133,240),width=3)
    if 20.1<t<24:
        # Napoleon's lowered gaze after the decision.
        d.arc((520,180,573,210),15,165,fill=(219,158,110,180),width=2)
    # Distinct camera shots follow the exchange; the decision returns to a wider view.
    if cue and t<16:
        z=1.16+min(.07,(t-cue['start'])*.012)
        crop_w=int(W/z);crop_h=int(H/z)
        left=0 if 'BOLA_DE_NIEVE' in speaker else W-crop_w
        top=25
        img=img.crop((left,top,left+crop_w,top+crop_h)).resize((W,H),Image.Resampling.BICUBIC)
    elif cue and 20.6<t<23.6:
        z=1.18;crop_w=int(W/z);crop_h=int(H/z)
        img=img.crop((W-crop_w,20,W,20+crop_h)).resize((W,H),Image.Resampling.BICUBIC)
    caption(img,cue)
    return img.convert('RGB')

def road_frame(t):
    img=BG_ROAD.convert('RGBA')
    u=max(0,min(1,(t-26.3)/2.6))
    travel=90*u
    # Every atlas uses its RIGHT walk rows; no actor walks backward.
    actors=[('gallina',80,352,45,0),('vaca',142,350,111,2),('oveja',228,352,73,4),
            ('napoleon',292,352,91,6),('bola_de_nieve',377,348,91,8),('boxer',470,347,123,10)]
    for name,x,foot,h,phase in actors:
        step=int((u*45+phase))%16
        put(img,name,'right',step,x+travel,foot,h)
    shade=Image.new('RGBA',(W,H),(5,10,21,int(u*48)))
    img.alpha_composite(shade)
    d=ImageDraw.Draw(img)
    if u>.15:
        overlay=Image.new('RGBA',(W,65),(5,9,14,175))
        img.alpha_composite(overlay,(0,H-65))
        d=ImageDraw.Draw(img)
        text_center(d,(W//2,H-33),'Al amanecer, hacia la cabaña.',ImageFont.truetype(FONT,21),(248,238,213,255),1)
    return img.convert('RGB')

def frame(i):
    t=i/FPS
    return barn_frame(t) if t<26.3 else road_frame(t)

def main():
    ap=argparse.ArgumentParser();ap.add_argument('--still',type=float);args=ap.parse_args()
    if args.still is not None:
        p=HERE/f'prueba_{args.still:.1f}s.png';frame(round(args.still*FPS)).save(p);print(p);return
    ff=imageio_ffmpeg.get_ffmpeg_exe()
    silent=HERE/'plan_n1_sin_audio.mp4'
    proc=subprocess.Popen([ff,'-y','-loglevel','error','-f','rawvideo','-pix_fmt','rgb24','-s',f'{W}x{H}',
        '-r',str(FPS),'-i','-','-c:v','libx264','-preset','fast','-crf','19','-pix_fmt','yuv420p',str(silent)],stdin=subprocess.PIPE)
    gif_frames=[]
    for i in range(COUNT):
        im=frame(i)
        proc.stdin.write(im.tobytes())
        # Game GIF: 10 fps and 640x360 keep GDI memory reasonable.
        # The 20 fps MP4 is the high quality version with synchronized audio.
        if i%2==0:
            gif_frames.append(im.resize((640,360),Image.Resampling.LANCZOS).quantize(
                colors=64,method=Image.Quantize.FASTOCTREE))
        if i%100==0:print('frame',i,'/',COUNT,flush=True)
    proc.stdin.close()
    if proc.wait():raise RuntimeError('MP4 encoding failed')
    gif=OUT/'plan_n1.gif'
    gif_frames[0].save(gif,save_all=True,append_images=gif_frames[1:],duration=100,loop=0,optimize=True,disposal=2)
    preview=OUT/'previsualizaciones/plan_n1_con_audio.mp4'
    preview.parent.mkdir(exist_ok=True)
    cmd=[ff,'-y','-loglevel','error','-i',str(silent),'-i',str(ASSETS/'audio/plan_n1_voz.wav'),
         '-stream_loop','-1','-i',str(ASSETS/'audio/juego.wav'),
         '-filter_complex','[1:a]volume=1.0[v];[2:a]volume=0.20[m];[v][m]amix=inputs=2:duration=first:dropout_transition=0[a]',
         '-map','0:v:0','-map','[a]','-c:v','copy','-c:a','aac','-b:a','160k','-t','28.9',str(preview)]
    subprocess.run(cmd,check=True)
    print(gif);print(preview)

if __name__=='__main__':main()
