"""Assemble UE frames with the game's original one-shot sounds, 24 fps."""
from pathlib import Path
import bpy
root=Path(__file__).resolve().parents[1]
frames=sorted((root/'Saved'/'Sequence').glob('Shot*.png'))
assert len(frames)==816 and all(f.name==f"Shot{n:04d}.png" for n,f in enumerate(frames)),len(frames)
s=bpy.context.scene
ed=s.sequence_editor_create()
s.render.resolution_x=1920
s.render.resolution_y=1080
s.render.resolution_percentage=100
s.render.fps=24
s.view_settings.view_transform='Standard'
s.frame_start=1
s.frame_end=len(frames)
v=ed.strips.new_image('Flight data',str(frames[0]),channel=1,frame_start=1)
for f in frames[1:]:v.elements.append(f.name)
v.frame_final_duration=len(frames)
track=ed.strips.new_sound("Descent",str(root/'Audio'/'Descent-mix.wav'),channel=2,frame_start=1)
assert abs(track.frame_final_duration-len(frames))<=1
s.render.image_settings.media_type='VIDEO'
s.render.image_settings.file_format='FFMPEG'
s.render.ffmpeg.format='MPEG4'
s.render.ffmpeg.codec='H264'
s.render.ffmpeg.audio_codec='AAC'
s.render.ffmpeg.audio_bitrate=256
s.render.ffmpeg.constant_rate_factor='HIGH'
s.render.filepath=str(root/'PastPerihelion-0.0.3-Opening.mp4')
s.render.use_file_extension=False
bpy.ops.render.render(animation=True)
