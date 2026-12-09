#!/usr/bin/env python3
"""Generate deterministic large decoder fixtures outside the measured cgroup."""
from pathlib import Path
import sys
from PIL import Image, ImageDraw

out=Path(sys.argv[1])
out.mkdir(parents=True,exist_ok=True)
size=(3072,2048)
image=Image.new("RGB",size)
draw=ImageDraw.Draw(image)
colors=((224,32,48),(32,192,80),(48,64,224),(224,208,32))
for i,color in enumerate(colors):
    x=(i%2)*1536;y=(i//2)*1024
    draw.rectangle((x,y,x+1535,y+1023),fill=color)
for fmt,ext in (("JPEG","jpg"),("WEBP","webp"),("PNG","png")):
    options={"quality":95} if fmt!="PNG" else {}
    image.save(out/("large."+ext),fmt,**options)
