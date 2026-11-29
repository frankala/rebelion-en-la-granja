#!/usr/bin/env python3
"""Join generated moving shots with the existing Spanish dialogue and game music."""
import json
import subprocess
from pathlib import Path
import imageio_ffmpeg

HERE=Path(__file__).resolve().parent
ASSETS=HERE.parents[2]
OUT=HERE.parent/'previsualizaciones/plan_n1_video_fluido_con_audio.mp4'
OUT.parent.mkdir(exist_ok=True)
FF=imageio_ffmpeg.get_ffmpeg_exe()

def stamp(s):
    ms=round(s*1000)
    h,ms=divmod(ms,3600000);m,ms=divmod(ms,60000);sec,ms=divmod(ms,1000)
    return f'{h:02d}:{m:02d}:{sec:02d},{ms:03d}'

cues=json.loads((ASSETS/'audio/SINCRONIA_NIVEL1_NUEVO.json').read_text())['plan_n1']['cues']
names={'BOLA_DE_NIEVE':'Bola de Nieve','NAPOLEON':'Napoleón','BOXER':'Boxer'}
srt=HERE/'plan_n1_subtitulos.srt'
with srt.open('w') as f:
    for i,c in enumerate(cues,1):
        who=next(v for k,v in names.items() if k in c['id'])
        f.write(f"{i}\n{stamp(c['start'])} --> {stamp(c['end'])}\n{who}: {c['text']}\n\n")

silent=HERE/'plan_n1_video_sin_audio.mp4'
# Advance the first shot by 1.5 s, then slow it slightly. Snowball's first
# visible mouth movement now lines up with his 0.5 s voice entrance, and
# Napoleon's close-up lands around his 9.43 s entrance.
# The second shot is lengthened by 14% without a frozen image.
filter_video=(
    '[0:v]trim=start=1.5:duration=13.5,setpts=1.111111*(PTS-STARTPTS),scale=1280:720,fps=24[v0];'
    '[1:v]trim=start=0:duration=12.2,setpts=1.139344*(PTS-STARTPTS),scale=1280:720,fps=24[v1];'
    '[v0][v1]concat=n=2:v=1:a=0,trim=duration=28.9,setpts=PTS-STARTPTS[v]'
)
subprocess.run([FF,'-y','-loglevel','error','-i',str(HERE/'toma_01_referenciada.mp4'),
    '-i',str(HERE/'toma_02_referenciada.mp4'),'-filter_complex',filter_video,
    '-map','[v]','-c:v','libx264','-preset','medium','-crf','19','-pix_fmt','yuv420p',str(silent)],check=True)

subprocess.run([FF,'-y','-loglevel','error','-i',str(silent),
    '-i',str(ASSETS/'audio/plan_n1_voz.wav'),'-stream_loop','-1','-i',str(ASSETS/'audio/juego.wav'),
    '-filter_complex','[1:a]volume=1.0[v];[2:a]volume=0.20[m];[v][m]amix=inputs=2:duration=first:dropout_transition=0[a]',
    '-vf',f"subtitles={srt}:force_style='FontName=Georgia,FontSize=15,PrimaryColour=&H00FFFFFF,OutlineColour=&H0013120C,Outline=1,Shadow=1,MarginV=20'",
    '-map','0:v:0','-map','[a]','-c:v','libx264','-preset','medium','-crf','20','-pix_fmt','yuv420p',
    '-c:a','aac','-b:a','192k','-t','28.9',str(OUT)],check=True)
print(OUT)
