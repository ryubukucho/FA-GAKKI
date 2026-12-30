#!/usr/bin/env python3
"""Turn a short video into asset.zip for FA-gakki.

Usage: make_pack.py input.mp4 [output.zip] [--fps 30] [--width 640] [--root 57] [--cents 0] [--crop W:H:X:Y]
Pack contents: meta.json, audio.wav (48kHz stereo), frame0000.jpg ...
"""
import argparse, json, subprocess, sys, tempfile, zipfile
from pathlib import Path

def run(cmd):
    r = subprocess.run(cmd, capture_output=True, text=True)
    if r.returncode != 0:
        print(r.stderr[-2000:], file=sys.stderr); sys.exit(1)
    return r.stdout

def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('input')
    ap.add_argument('output', nargs='?', default='asset.zip')
    ap.add_argument('--fps', type=int, default=30)
    ap.add_argument('--width', type=int, default=640)
    ap.add_argument('--root', type=int, default=57, help='root MIDI note of the source audio')
    ap.add_argument('--cents', type=float, default=0.0, help='source pitch offset from root note, in cents')
    ap.add_argument('--crop', default=None, help='ffmpeg crop spec W:H:X:Y, applied before scaling')
    a = ap.parse_args()

    probe = json.loads(run(['ffprobe', '-v', 'error', '-show_entries',
                            'format=duration', '-show_entries', 'stream=width,height,r_frame_rate',
                            '-of', 'json', a.input]))
    duration = float(probe['format']['duration'])

    with tempfile.TemporaryDirectory() as td:
        td = Path(td)
        run(['ffmpeg', '-v', 'error', '-y', '-i', a.input,
             '-vn', '-ar', '48000', '-ac', '2', str(td / 'audio.wav')])
        run(['ffmpeg', '-v', 'error', '-y', '-i', a.input,
             '-vf', (f'crop={a.crop},' if a.crop else '') + f'fps={a.fps},scale={a.width}:-2', '-q:v', '5',
             str(td / 'frame%04d.jpg')])
        frames = sorted(td.glob('frame*.jpg'))
        if not frames:
            print('no frames extracted', file=sys.stderr); sys.exit(1)
        meta = {'fps': a.fps, 'frameCount': len(frames), 'duration': duration,
                'rootNote': a.root, 'rootCents': a.cents, 'sampleRate': 48000}
        with zipfile.ZipFile(a.output, 'w', zipfile.ZIP_DEFLATED) as z:
            z.writestr('meta.json', json.dumps(meta))
            z.write(td / 'audio.wav', 'audio.wav')
            for f in frames:
                z.write(f, f.name)
        print(f'{a.output}: {len(frames)} frames @ {a.fps}fps, {duration:.2f}s, root={a.root} cents={a.cents:+.0f}')

if __name__ == '__main__':
    main()
