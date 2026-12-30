#!/usr/bin/env python3
"""List AVFoundation cameras and grab one frame ( macOS ffmpeg ).
Usage: python tools/capture_camera.py --list
       python tools/capture_camera.py --device 1 --output captures/photos/cam.jpg
"""
import argparse, subprocess, sys
def main():
    ap=argparse.ArgumentParser(); ap.add_argument("--list",action="store_true")
    ap.add_argument("--device",default="0"); ap.add_argument("--output",default="captures/photos/cam.jpg")
    a=ap.parse_args()
    listcmd=["ffmpeg","-hide_banner","-f","avfoundation","-list_devices","true","-i",""]
    if a.list:
        print(subprocess.run(listcmd,capture_output=True,text=True).stderr); return 0
    cmd=["ffmpeg","-hide_banner","-y","-f","avfoundation","-framerate","30","-i",a.device,"-frames:v","1",a.output]
    r=subprocess.run(cmd,capture_output=True,text=True)
    print(r.stderr[-800:]); return r.returncode
if __name__=="__main__": raise SystemExit(main())
