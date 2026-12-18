"""Crop a software-preview frame to the box of one or more placed models, at native pixels.

usage: python3 CropPart.py PREVIEW_DIR METRICS_CSV FRAME OUT.png [--part NAME ...] [--margin PX] [--instance N]

Review tooling. The box comes from Metrics/ApparentSizes.csv (PixelSizes.py over the frame's draw list); the pixels are
the frame's own, uncropped data is never altered. Prints the crop box so a citation can name it.
"""

import argparse
import csv
from pathlib import Path

from PIL import Image


def Main():
  parser = argparse.ArgumentParser()
  parser.add_argument('preview')
  parser.add_argument('metrics')
  parser.add_argument('frame')
  parser.add_argument('out')
  parser.add_argument('--part', nargs='*')
  parser.add_argument('--instance', type=int)
  parser.add_argument('--margin', type=int, default=24)
  arguments = parser.parse_args()
  found = list(Path(arguments.preview).glob(f'*/{arguments.frame}.png'))
  image = Image.open(found[0])
  boxes = []
  with open(arguments.metrics, newline='') as file:
    for row in csv.DictReader(file):
      if row['frame'] != arguments.frame or not row['boxWidthPixels'] or row['onFrame'] != 'True':
        continue
      if arguments.part and row['part'] not in arguments.part:
        continue
      if arguments.instance is not None and int(row['instance']) != arguments.instance:
        continue
      left, top = float(row['boxLeft']), float(row['boxTop'])
      boxes.append((left, top, left + float(row['boxWidthPixels']), top + float(row['boxHeightPixels'])))
  if not boxes:
    raise SystemExit('no such model on that frame')
  box = (max(0, int(min(b[0] for b in boxes)) - arguments.margin), max(0, int(min(b[1] for b in boxes)) - arguments.margin),
         min(image.width, int(max(b[2] for b in boxes)) + arguments.margin), min(image.height, int(max(b[3] for b in boxes)) + arguments.margin))
  Path(arguments.out).parent.mkdir(parents=True, exist_ok=True)
  image.crop(box).save(arguments.out)
  print(f'CROP {arguments.frame} box={box} size={box[2] - box[0]}x{box[3] - box[1]} -> {arguments.out}')


if __name__ == '__main__':
  Main()
