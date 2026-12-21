"""Shared colour and normal sheet tools for the station and the fitted seat ship."""

import io

import numpy as np
from PIL import Image


def Fade(_low, _high, _value):
  t = np.clip((_value - _low) / (_high - _low), 0, 1)
  return t * t * (3 - 2 * t)


def Noise(_x, _y, _columns, _rows, _seed):
  """Smooth, repeatable patches on a cylinder, periodic around the circumference."""
  grid = np.random.default_rng(_seed).uniform(-1, 1, (_rows, _columns))
  u, v = _x * _columns, _y * _rows
  x, y = np.floor(u).astype(int), np.floor(v).astype(int)
  across, down = Fade(0, 1, u - x), Fade(0, 1, v - y)

  def Row(_row):
    return grid[_row % _rows, x % _columns] * (1 - across) + grid[_row % _rows, (x + 1) % _columns] * across

  return Row(y) * (1 - down) + Row(y + 1) * down


def Sheet(_image):
  # Retain the station's normalized tile coordinates at half resolution.
  with Image.open(io.BytesIO(_image)) as image:
    return np.array(image.resize((1024, 1024), Image.Resampling.LANCZOS))


def Store(_part, _name, _pixels):
  buffer = io.BytesIO()
  Image.fromarray(np.clip(np.rint(_pixels), 0, 255).astype(np.uint8)).save(buffer, format='PNG')
  document = _part.document
  document['textures'].append({'source': len(_part.images)})
  document['images'].append({'name': _name, 'mimeType': 'image/png'})
  _part.images.append(buffer.getvalue())
  return {'index': len(document['textures']) - 1}
