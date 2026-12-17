"""Validate rendered viewport bounds and character pixels on the desktop capture.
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
for y in range(reference.height):
 for x in range(reference.width):
  r,g,b,a=reference.getpixel((x,y))
  if a>100 and max(r,g,b)>30:
   expected+=1;nr,ng,nb,na=native.getpixel((x,y));visible+=max(nr,ng,nb)>20
coverage=visible/max(1,expected);assert expected>100 and coverage>.98,(expected,coverage)
result={'frames':len(frames),'allInsideViewport':True,'characterPixelsChecked':expected,'characterVisibleFraction':coverage}
(root/'coverage-validation.json').write_text(json.dumps(result,indent=2))
print(f'PASS: 180 frames inside viewport; {visible}/{expected} expected character pixels visible on native desktop capture')
