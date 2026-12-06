"""Validate rendered viewport bounds and the seal on the actual desktop capture.
Usage: python tools/validate_visual.py /path/to/visual-results
Requires Pillow, used only by tests, not by the application.
"""
from pathlib import Path
import json,sys
from PIL import Image
root=Path(sys.argv[1]);frames=json.loads((root/'viewport-validation.json').read_text())
assert len(frames)==180 and all(frame['insideViewport']for frame in frames)
reference=Image.open(root/'exorcise/frame-024.png').convert('RGBA');native=Image.open(root/'native-exorcise.png').convert('RGBA')
assert reference.size==native.size
expected=visible=0
for y in range(int(reference.height*.66),reference.height):
 for x in range(reference.width):
  r,g,b,a=reference.getpixel((x,y))
  if b>140 and b-r>50 and a>100:
   expected+=1;nr,ng,nb,na=native.getpixel((x,y));visible+=nb>60 and nb-nr>25
coverage=visible/max(1,expected);assert expected>1000 and coverage>.98,(expected,coverage)
result={'frames':len(frames),'allInsideViewport':True,'sealPixelsChecked':expected,'sealVisibleFraction':coverage}
(root/'coverage-validation.json').write_text(json.dumps(result,indent=2))
print(f'PASS: 180 frames inside viewport; {visible}/{expected} expected seal pixels visible on native desktop capture')
