"""Axis-aligned bounding boxes."""
from __future__ import annotations
from dataclasses import dataclass

import math


@dataclass
class BBox:
    """
    Axis-aligned bounding box with various transforms and operators,
    including union/intersection, inversion, padding, scaling, ect.
    """
    x1: float
    y1: float
    x2: float
    y2: float

    @staticmethod
    def make(x: float=None, y: float=None, width: float=None, height: float=None) -> Box:
        """Alternative bbox constructor from single point and/or dimensions"""
        x1 = x2 = x if x is not None else 0.0
        y1 = y2 = y if y is not None else 0.0

        if width is not None: x2 += width
        if height is not None: y2 += height

        return BBox(x1, y1, x2, y2)

    @property
    def min(self) -> Tuple:
        return self.x1, self.y1

    @property
    def max(self) -> Tuple:
        return self.x2, self.y2

    @property
    def size(self) -> Tuple[float, float]:
        return self.width, self.height

    @property
    def width(self) -> float:
        return abs(self.x2 - self.x1)

    @property
    def height(self) -> float:
        return abs(self.y2 - self.y1)

    @property
    def area(self) -> float:
        return max(0.0, self.width) * max(0.0, self.height)

    @property
    def empty(self) -> bool:
        return self.width <= 0 or self.height <= 0

    def union(self, bbox: BBox) -> BBox:
        """Return expanded bounding box containing both boxes."""
        return BBox(
            min(self.x1, bbox.x1),
            min(self.y1, bbox.y1),
            max(self.x2, bbox.x2),
            max(self.y2, bbox.y2),
        )

    def intersection(self, bbox: "BBox") -> "BBox":
        """Return the overlapping bounding box of both boxes."""
        return BBox(
            max(self.x1, bbox.x1),
            max(self.y1, bbox.y1),
            min(self.x2, bbox.x2),
            min(self.y2, bbox.y2),
        )

    def flip(self, x: bool|float=None, y: bool|float=None) -> BBox:
        """Flip horizontally/vertically with optional translation."""
        x1, y1, x2, y2 = self.to_tuple()

        if isinstance(x, bool): x = 0.0 if x else None
        if isinstance(y, bool): y = 0.0 if y else None

        if x is not None:
            x1 = x - x1
            x2 = x - x2

        if y is not None:
            y1 = y - y1
            y2 = y - y2

        return BBox(x1, y1, x2, y2)

    def pad(self, *padding, **kwargs) -> BBox:
        """Return expanded bounding box with padding applied."""
        left, right, top, bottom = unpack_padding(*padding, **kwargs)
        return BBox(
            self.x1 - left, self.y1 - top, 
            self.x2 + right, self.y2 + bottom,
        )

    def polar(self, angle: float, radius: float=None) -> tuple[float,float]:
        """
        Return a point in polar direction from the rectangle center.

        If `radius` is provided, return the point at that distance from the
        rectangle center along the given angle. If `radius` is None, return 
        the point where the ray from the center at the given angle intersects 
        the rectangle boundary.

        Angle is measured in degrees and reflective of the cardinal directions
        with a clockwise progession, with 0 at north, 90 at east, 180 at south,
        and 270 at west.

        Args:
            angle: Direction in degrees (cardinal directions, clockwise)
            radius: Optional distance from the center.

        Returns:
            (x, y) coordinates of the computed point.
        """
        angle = float(angle)
        cx = (self.x1 + self.x2) / 2.0
        cy = (self.y1 + self.y2) / 2.0
        th = math.radians(angle)

        th = math.radians(angle)
        dx = math.sin(th)
        dy = -math.cos(th)

        if radius is not None:
            return cx + radius * dx, cy + radius * dy

        eps = 1e-12
        candidates = []

        if abs(dx) > eps:
            candidates.append((self.x1 - cx) / dx)
            candidates.append((self.x2 - cx) / dx)

        if abs(dy) > eps:
            candidates.append((self.y1 - cy) / dy)
            candidates.append((self.y2 - cy) / dy)

        candidates = [t for t in candidates if t > 0]
        t = min(candidates)

        return cx + t * dx, cy + t * dy

    def rotate(self, angle: float, cx: float=0.0, cy: float=0.0) -> "BBox":
        """
        Return the axis-aligned bounding box rotated by `angle` degrees.
        The rotation is performed around the point (`cx`, `cy`).
        """
        theta = math.radians(angle)
        cos_t = math.cos(theta)
        sin_t = math.sin(theta)

        def rot(x: float, y: float) -> tuple[float, float]:
            x -= cx
            y -= cy
            return (cx + x * cos_t - y * sin_t,
                    cy + x * sin_t + y * cos_t)

        pts = [
            rot(self.x1, self.y1),
            rot(self.x1, self.y2),
            rot(self.x2, self.y1),
            rot(self.x2, self.y2),
        ]

        xs = [p[0] for p in pts]
        ys = [p[1] for p in pts]

        return BBox(min(xs), min(ys), max(xs), max(ys))

    def scale(self, factor: float=1.0, sx: float=None, sy: float=None) -> BBox:
        """Scale coordinates by uniform or two-dimensional scaling factors."""
        sx = factor if sx is None else sx
        sy = factor if sy is None else sy

        return BBox(self.x1 * sx, self.y1 * sy,
                    self.x2 * sx, self.y2 * sy)

    def translate(self, x: float=0.0, y: float=0.0) -> BBox:
        """Translate bounding box coordinates by an (x,y) offset."""
        return BBox(self.x1 + x, self.y1 + y,
                    self.x2 + x, self.y2 + y)

    def to_dict(self, keys='corners') -> dict:
        """Casts bbox to a dict with various key conventions."""
        if keys == 'corners':
            return dict(x1=self.x1, y1=self.y1,
                        x2=self.x2, y2=self.y2)
        elif keys == 'edges':
            return dict(left=self.x1, top=self.y1,
                        right=self.x2, bottom=self.y2)
        elif keys == 'size':
            return dict(x=min(self.x1, self.x2),
                        y=min(self.y1, self.y2),
                        width=self.width, height=self.height)
        else:
            raise ValueError(f"Invalid key convention '{keys}' for BBox.to_dict() "
                             f"(valid options are:  corners, edges, size)")

    def to_tuple(self) -> Tuple[float, float, float, float]:
        """Casts bbox to a (left, top, right, bottom) tuple"""
        return self.x1, self.y1, self.x2, self.y2

    def __repr__(self):
        """Generate string representation of bounding box"""
        return f"(x={self.x1:.2f} y={self.y1:.2f}" \
               f" w={self.width:.2f} h={self.height:.2f})"


####################################
## Padding/margin struct unpacking 
####################################
def unpack_padding(*pad, **kwargs) -> tuple[float, float, float, float]:
    """Unpack (left, top, right, bottom) padding or margin values."""
    def get(*names):
        for name in names:
            if name in kwargs:
                return float(kwargs[name])
        return None

    def to_float(value):
        if value is None: return 0.0
        return float(value)

    left = get('left', 'padding-left')
    right = get('right', 'padding-right')
    top = get('top', 'padding-top')
    bottom = get('bottom', 'padding-bottom')

    x = get('x', 'padding-x')
    y = get('y', 'padding-y')

    if len(pad) == 1:
        if isinstance(pad[0], (tuple,list,set)):
            pad = pad[0]
    if len(pad) == 1:
        p = to_float(pad[0])
        left = right = top = bottom = p
    elif len(pad) == 2:
        x_pad = to_float(pad[0])
        y_pad = to_float(pad[1])
        left = right = x_pad
        top = bottom = y_pad
    elif len(pad) == 4:
        left, top, right, bottom = map(to_float, pad)
    elif len(pad) != 0:
        raise ValueError("pad must have 1, 2, or 4 values")

    if x is not None:
        left = right = x
    if y is not None:
        top = bottom = y

    if left is None:
        left = 0.0
    if right is None:
        right = 0.0
    if top is None:
        top = 0.0
    if bottom is None:
        bottom = 0.0

    return left, top, right, bottom


__all__ = ['BBox', 'unpack_padding']