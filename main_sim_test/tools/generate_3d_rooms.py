#!/usr/bin/env python3
"""Build detailed static NOVA room meshes (NVM binary) with trimesh.

The runtime C++ application only reads the exported triangle stream; trimesh is
needed only when regenerating art assets, not to build or run the Qt application.
"""
from pathlib import Path
import struct
import numpy as np
import trimesh

ROOT = Path(__file__).resolve().parents[1]
OUT = ROOT / "assets" / "rooms"
OUT.mkdir(parents=True, exist_ok=True)

# Palette designed for a warm, realistic residential interior.
WALL = (224, 218, 205, 255)
WALL_SIDE = (202, 195, 181, 255)
WOOD = (130, 81, 48, 255)
WOOD_LIGHT = (164, 112, 68, 255)
WOOD_DARK = (83, 52, 34, 255)
TRIM = (72, 53, 39, 255)
GLASS = (65, 126, 151, 255)
METAL = (115, 130, 135, 255)
DARK = (32, 39, 43, 255)
CREAM = (236, 230, 216, 255)
TEAL = (62, 111, 118, 255)
GREEN = (46, 112, 66, 255)

class RoomBuilder:
    def __init__(self, idx):
        self.idx = idx
        self.meshes = []
        self.rng = np.random.default_rng(100 + idx)

    def add(self, mesh, color):
        if mesh is None or len(mesh.faces) == 0:
            return
        rgba = np.array(color, dtype=np.uint8)
        if rgba.shape[0] == 3:
            rgba = np.r_[rgba, 255].astype(np.uint8)
        mesh.visual.vertex_colors = np.tile(rgba, (len(mesh.vertices), 1))
        self.meshes.append(mesh)
        return mesh

    def box(self, center, size, color, bevel=0.0):
        # Slight chamfers are represented by a fine, rounded edge profile when
        # requested; the fallback keeps every shape a valid manifold box.
        s = np.asarray(size, dtype=float)
        c = np.asarray(center, dtype=float)
        mesh = trimesh.creation.box(extents=s)
        mesh.apply_translation(c)
        if bevel > 0:
            # Small edge-catching trim bars add realistic highlights without
            # inflating triangle counts excessively.
            self.add(mesh, color)
            edge = max(0.012, bevel)
            if s[2] > edge * 3:
                for sx in (-1, 1):
                    for sy in (-1, 1):
                        self.cylinder((c[0]+sx*(s[0]/2-edge), c[1]+sy*(s[1]/2-edge), c[2]), edge*0.42, s[2]*0.96, color, sections=10)
            return
        self.add(mesh, color)

    def cylinder(self, center, radius, height, color, sections=32, axis=None):
        mesh = trimesh.creation.cylinder(radius=radius, height=height, sections=sections)
        if axis is not None:
            mesh.apply_transform(trimesh.geometry.align_vectors([0,0,1], axis))
        mesh.apply_translation(center)
        self.add(mesh, color)

    def sphere(self, center, scale, color, subdivisions=2):
        mesh = trimesh.creation.icosphere(subdivisions=subdivisions, radius=1.0)
        mesh.apply_scale(scale)
        mesh.apply_translation(center)
        self.add(mesh, color)

    def torus(self, center, major, minor, color, axis=(0,0,1)):
        mesh = trimesh.creation.torus(major_radius=major, minor_radius=minor, major_sections=36, minor_sections=10)
        mesh.apply_transform(trimesh.geometry.align_vectors([0,0,1], axis))
        mesh.apply_translation(center)
        self.add(mesh, color)

    def shadow(self, center, size):
        # Soft contact shadow approximated by a very flat, dark ellipsoid.
        self.sphere((center[0], center[1], 0.018), (size[0], size[1], 0.012), (42,39,35,85), 2)

    def plank_floor(self, tiled=False):
        if tiled:
            base = (190, 202, 201, 255)
            self.box((6,4.5,-0.105),(12,9,0.22),(65,68,68,255))
            for x in range(12):
                for y in range(9):
                    shade = int(self.rng.integers(-5,6))
                    col = tuple(max(0,min(255,v+shade)) for v in base[:3])+(255,)
                    self.box((x+0.5,y+0.5,0.015),(0.965,0.965,0.035),col)
                    # dark grout lines are the spaces between slightly inset tiles
            return
        self.box((6,4.5,-0.10),(12,9,0.20),(58,44,34,255))
        for row in range(18):
            y = row*0.5 + 0.25
            xoff = 0.0 if row%2 == 0 else -1.0
            x = xoff
            while x < 12:
                start = max(0.02,x)
                end = min(11.98,x+3.0)
                if end > start:
                    c = self.rng.integers(-8,9)
                    color = tuple(max(0,min(255,int(v)+int(c))) for v in WOOD[:3])+(255,)
                    self.box(((start+end)/2,y,0.012),(end-start-0.025,0.475,0.035),color)
                    # Thin board seams and one or two fine grain streaks.
                    self.box(((start+end)/2,y-0.225,0.032),(end-start-0.025,0.009,0.004),WOOD_DARK)
                    if end-start > 1.4:
                        gx = start + (end-start)*0.48
                        self.box((gx,y+0.07,0.033),(min(0.72,end-start-0.2),0.004,0.003),(105,68,45,255))
                        if self.rng.random() < 0.28:
                            self.sphere((gx+0.22,y-0.06,0.036),(0.045,0.11,0.006),(91,57,37,255),1)
                x += 3.0
        # Perimeter skirting boards.
        self.box((6,8.78,0.13),(12,0.12,0.24),TRIM)
        self.box((0.13,4.5,0.13),(0.12,9,0.24),TRIM)

    def shell(self, tiled=False):
        self.plank_floor(tiled)
        self.box((6,8.94,1.72),(12,0.18,3.44),WALL)
        self.box((0.04,4.5,1.72),(0.18,9,3.44),WALL_SIDE)
        # Wall paneling, crown trim and baseboards.
        self.box((6,8.80,0.18),(11.8,0.09,0.16),WOOD_DARK)
        self.box((0.20,4.5,0.18),(0.09,8.6,0.16),WOOD_DARK)
        self.box((6,8.80,3.28),(12,0.12,0.15),CREAM)
        self.box((0.20,4.5,3.28),(0.12,9,0.15),CREAM)
        # Rear picture-frame window with deep trim, panes, central mullions.
        self.box((5.1,8.82,2.0),(4.25,0.09,1.47),DARK)
        self.box((5.1,8.765,2.0),(4.02,0.045,1.25),GLASS)
        self.box((5.1,8.73,2.0),(0.075,0.06,1.28),CREAM)
        self.box((5.1,8.73,2.0),(4.05,0.06,0.055),CREAM)
        # Lower window ledge.
        self.box((5.1,8.65,1.31),(4.4,0.34,0.10),(193,181,161,255))
        # Decorative framed art on left wall.
        self.box((0.18,3.15,2.0),(0.08,1.25,0.98),WOOD_DARK)
        self.box((0.12,3.15,2.0),(0.05,1.08,0.82),(32,52,61,255))
        self.box((0.085,3.15,2.0),(0.018,0.68,0.52),(103,136,130,255))
        self.sphere((0.06,3.2,2.18),(0.014,0.22,0.20),(210,171,112,255),2)
        # Small wall switch beside the entrance wall.
        self.box((0.14,1.45,1.15),(0.08,0.18,0.28),(225,222,210,255))
        self.box((0.09,1.45,1.15),(0.025,0.06,0.12),METAL)
        # Window curtains with soft folds.
        for x in (2.85,7.34):
            self.box((x,8.58,2.04),(0.48,0.10,1.52),(155,165,158,255))
            for k in range(4):
                self.box((x-0.18+k*0.12,8.50,2.05),(0.035,0.035,1.45),(183,188,176,255))
        # A small potted plant on the window side.
        self.cylinder((10.45,7.95,0.27),0.25,0.52,(119,77,48,255))
        for i in range(7):
            a=i*0.897
            self.sphere((10.45+0.30*np.cos(a),7.95+0.26*np.sin(a),0.82+(i%3)*0.12),(0.16,0.14,0.55),(45,105+4*i,63,255),2)

    def lamp(self, x, y, z=0.0):
        self.cylinder((x,y,z+0.78),0.035,1.45,METAL,20)
        self.cylinder((x,y,z+0.10),0.34,0.16,DARK,32)
        self.sphere((x,y,z+1.62),(0.30,0.30,0.24),(231,211,164,255),2)
        self.sphere((x,y,z+1.62),(0.22,0.22,0.17),(255,239,195,255),2)

    def plant(self, x, y, scale=1.0):
        self.cylinder((x,y,0.04),0.24*scale,0.48*scale,(123,79,48,255))
        self.cylinder((x,y,0.49*scale),0.26*scale,0.07*scale,(166,124,82,255))
        for i in range(9):
            a=2*np.pi*i/9
            self.sphere((x+0.23*scale*np.cos(a), y+0.23*scale*np.sin(a),0.90*scale+(i%3)*0.12*scale),
                        (0.15*scale,0.13*scale,0.50*scale),(40,105+int(i*2),60,255),2)

    def sofa(self):
        self.shadow((3.65,6.7),(2.4,1.0))
        # Low wooden support, upholstered base, soft back and split seat cushions.
        self.box((3.7,6.66,0.27),(4.35,1.24,0.28),WOOD_DARK)
        self.box((3.7,6.66,0.48),(4.25,1.18,0.48),(67,103,111,255),0.05)
        self.box((3.7,7.20,0.87),(4.12,0.28,0.95),(57,88,96,255),0.06)
        self.box((1.62,6.64,0.70),(0.42,1.36,0.95),(53,81,88,255),0.05)
        self.box((5.78,6.64,0.70),(0.42,1.36,0.95),(53,81,88,255),0.05)
        for i in range(3):
            x=2.24+i*1.42
            self.box((x,6.57,0.77),(1.28,0.92,0.16),(128,153,151,255),0.04)
            self.box((x,7.13,1.19),(1.22,0.19,0.46),(100,129,132,255),0.05)
        # Two soft accent pillows.
        self.box((2.25,7.05,1.13),(0.66,0.22,0.52),(201,181,145,255),0.05)
        self.box((5.12,7.05,1.13),(0.66,0.22,0.52),(170,133,112,255),0.05)
        for x in (1.85,5.55):
            for y in (6.20,7.08): self.cylinder((x,y,0.08),0.055,0.24,DARK,16)

    def side_table(self, x, y, color=WOOD):
        self.box((x,y,0.48),(0.78,0.72,0.12),color,0.035)
        for dx in (-0.29,0.29):
            for dy in (-0.25,0.25): self.cylinder((x+dx,y+dy,0.07),0.045,0.39,WOOD_DARK,16)

    def build_living(self):
        self.box((3.5,3.6,0.06),(6.1,4.5,0.10),(84,92,91,255))
        self.box((3.5,3.6,0.12),(5.8,4.2,0.035),(103,114,110,255))
        # Rug border and subtle pattern.
        for y in (1.55,5.65): self.box((3.5,y,0.145),(5.7,0.025,0.008),(183,158,120,255))
        for x in (0.7,6.3): self.box((x,3.6,0.145),(0.025,4.1,0.008),(183,158,120,255))
        self.sofa()
        # Coffee table, rounded top and turned legs.
        self.shadow((7.75,3.35),(1.45,0.75))
        self.box((7.65,3.35,0.66),(2.4,1.25,0.16),(126,82,52,255),0.05)
        self.box((7.65,3.35,0.55),(2.28,1.14,0.08),(158,113,71,255),0.03)
        for x in (6.70,8.60):
            for y in (2.90,3.80): self.cylinder((x,y,0.08),0.055,0.44,WOOD_DARK,16)
        self.plant(9.75,2.05,0.90)
        # Media console and TV with stand, bezel and screen inset.
        self.box((0.82,4.45,0.40),(0.65,2.15,0.72),WOOD_DARK,0.035)
        self.box((0.72,4.45,0.80),(0.25,2.02,0.08),WOOD_LIGHT)
        self.box((0.48,4.48,1.55),(0.12,1.70,1.18),DARK)
        self.box((0.40,4.48,1.55),(0.03,1.55,1.03),(15,29,37,255))
        self.box((0.35,4.48,1.02),(0.10,0.48,0.12),METAL)
        self.lamp(9.70,6.25,0.0)

    def build_kitchen(self):
        # Kitchen floor uses ceramic tiles.
        for i in range(5):
            x=1.1+i*1.12
            self.box((x,7.30,0.48),(1.05,1.16,0.92),(116,126,116,255),0.03)
            self.box((x,6.70,0.97),(1.10,0.15,0.06),(79,85,79,255))
            # cabinet door seams, knobs and handles
            self.box((x,6.69,0.51),(0.84,0.025,0.66),(138,145,130,255))
            self.cylinder((x+0.32,6.64,0.59),0.035,0.08,METAL,14,axis=(0,-1,0))
        self.box((3.35,7.20,1.02),(5.72,1.46,0.18),(225,219,205,255),0.04)
        # Sink and curved faucet.
        self.box((1.55,7.10,1.13),(1.22,0.75,0.04),(62,71,74,255))
        self.box((1.55,7.10,1.16),(1.05,0.60,0.025),(155,174,177,255))
        self.cylinder((1.55,7.10,1.18),0.04,0.48,METAL,16)
        self.cylinder((1.55,7.30,1.56),0.05,0.45,METAL,16,axis=(0,1,0))
        self.sphere((1.55,7.55,1.56),(0.08,0.08,0.08),METAL,2)
        # Hob with four metal burners and control knobs.
        self.box((4.30,7.05,1.16),(1.48,0.95,0.055),(40,44,45,255))
        for x in (3.92,4.66):
            for y in (6.80,7.28):
                self.torus((x,y,1.20),0.17,0.025,METAL)
                self.cylinder((x,y,1.205),0.10,0.025,DARK,24)
        for i in range(4): self.cylinder((3.80+i*0.32,6.44,0.80),0.06,0.08,METAL,16,axis=(0,-1,0))
        # Tall fridge with split doors and handles.
        self.box((0.82,1.75,1.15),(1.35,1.42,2.25),(182,190,190,255),0.07)
        self.box((0.82,1.00,1.55),(1.24,0.05,1.36),(205,211,209,255))
        self.box((1.35,1.05,1.80),(0.035,0.06,0.82),METAL)
        self.box((0.82,1.00,0.64),(1.24,0.05,0.76),(162,171,172,255))
        # Island counter and three stools.
        self.box((8.70,3.50,0.53),(3.4,1.45,0.96),(128,105,82,255),0.04)
        self.box((8.70,3.50,1.07),(3.62,1.62,0.13),(229,224,211,255),0.04)
        for i in range(3):
            x=7.65+i*1.05
            self.cylinder((x,2.35,0.08),0.05,0.65,DARK,16)
            self.cylinder((x,2.35,0.69),0.36,0.12,(83,102,98,255),32)
        # Hanging pendant shades.
        for x in (3.1,8.7):
            self.cylinder((x,5.1,2.55),0.018,0.65,DARK,12)
            self.sphere((x,5.1,1.98),(0.34,0.34,0.23),(231,210,157,255),2)
        self.plant(10.9,6.0,0.7)

    def build_bedroom(self):
        # Bed frame, mattress and folded duvet.
        self.shadow((5.0,6.05),(2.65,1.65))
        self.box((5.0,6.05,0.30),(4.55,2.75,0.48),WOOD_DARK,0.05)
        self.box((5.0,6.05,0.56),(4.42,2.67,0.30),(235,231,218,255),0.07)
        self.box((5.0,5.38,0.77),(4.25,1.20,0.11),(104,147,159,255),0.08)
        self.box((5.0,6.72,0.76),(4.25,1.12,0.10),(227,223,211,255),0.06)
        # Duvet seam lines and plump pillows.
        for y in (5.10,5.47,5.84): self.box((5.0,y,0.835),(3.95,0.012,0.015),(89,132,143,255))
        self.box((3.98,7.02,0.82),(1.35,0.68,0.24),(245,241,227,255),0.08)
        self.box((5.65,7.02,0.82),(1.35,0.68,0.24),(245,241,227,255),0.08)
        self.box((5.0,7.50,1.12),(4.7,0.16,1.65),(104,77,56,255),0.06)
        # Bedside tables and lamps.
        for x in (2.05,7.95):
            self.side_table(x,7.1,(121,87,60,255))
            self.lamp(x,7.1,0.58)
        # Wardrobe with door panels and brass handles.
        self.box((10.15,6.25,1.43),(1.45,1.55,2.80),(118,83,56,255),0.04)
        for x in (9.80,10.50):
            self.box((x,5.45,1.45),(0.62,0.055,2.62),(137,99,67,255))
            self.cylinder((x+0.20,5.38,1.52),0.035,0.24,(188,154,95,255),16,axis=(0,-1,0))
        # Window curtain and a cozy rug.
        self.box((5.2,3.40,0.06),(4.2,2.3,0.06),(128,139,145,255))
        for y in (2.30,4.50): self.box((5.2,y,0.10),(4.0,0.035,0.015),(202,185,150,255))
        self.plant(1.0,2.0,0.75)

    def build_bathroom(self):
        self.box((6,4.5,0.06),(12,9,0.08),(189,207,205,255))
        # grout grid on top of ceramic tiles
        for x in range(13): self.box((x,4.5,0.108),(0.018,9,0.012),(112,137,139,255))
        for y in range(10): self.box((6,y,0.108),(12,0.018,0.012),(112,137,139,255))
        # vanity basin and cabinet
        self.box((2.35,7.0,0.50),(3.6,1.25,0.90),(195,205,198,255),0.05)
        self.box((2.35,6.93,1.02),(3.8,1.44,0.15),(236,239,230,255),0.06)
        self.sphere((2.35,6.85,1.12),(0.67,0.48,0.08),(180,198,197,255),2)
        self.torus((2.35,6.85,1.15),0.31,0.025,METAL)
        self.cylinder((2.35,7.40,1.12),0.045,0.45,METAL,16)
        self.sphere((2.35,7.63,1.55),(0.16,0.09,0.10),METAL,2)
        # Shower tray, glass partition, metal supports and shower head.
        self.box((8.55,6.80,0.13),(2.7,1.65,0.22),(224,231,225,255),0.06)
        self.box((7.25,6.82,1.35),(0.055,1.65,2.5),(135,188,192,125))
        self.box((9.88,6.82,1.35),(0.055,1.65,2.5),(135,188,192,125))
        self.cylinder((9.5,7.2,2.05),0.03,1.65,METAL,16)
        self.cylinder((9.5,7.2,2.88),0.18,0.07,METAL,32)
        # Toilet: cistern, oval bowl, rim, pedestal.
        self.box((5.7,5.8,0.75),(0.82,0.55,1.15),(236,239,233,255),0.08)
        self.sphere((5.7,5.05,0.55),(0.55,0.72,0.38),(237,240,234,255),3)
        self.torus((5.7,5.05,0.84),0.44,0.07,(224,231,225,255))
        self.box((5.7,5.8,1.36),(0.70,0.10,0.10),METAL)
        # Bath tub and towel rail.
        self.box((10.7,2.0,0.35),(1.1,3.2,0.60),(224,232,226,255),0.08)
        self.box((10.7,2.0,0.65),(0.95,3.0,0.09),(246,247,240,255),0.06)
        self.cylinder((4.0,8.05,1.6),0.035,0.8,METAL,16,axis=(0,0,1))
        for z in (1.35,1.55,1.75): self.box((4.0,8.02,z),(0.55,0.035,0.08),(225,226,220,255))
        self.box((1.1,1.8,1.65),(1.25,0.10,1.15),DARK)
        self.box((1.1,1.73,1.65),(1.10,0.025,1.0),(78,135,154,255))

    def build_dining(self):
        self.shadow((6.0,4.65),(2.8,1.45))
        self.box((6.0,4.7,0.86),(4.7,2.2,0.18),(126,79,48,255),0.05)
        self.box((6.0,4.7,0.75),(4.4,2.0,0.08),(155,105,65,255),0.04)
        for x in (4.1,7.9):
            for y in (3.85,5.55):
                self.cylinder((x,y,0.08),0.085,0.68,WOOD_DARK,18)
        # Six upholstered chairs with backs, seats, legs and cross rails.
        for x in (4.35,6.0,7.65):
            for y,backy in ((3.0,2.76),(6.45,6.68)):
                self.box((x,y,0.55),(1.10,0.90,0.16),(80,91,94,255),0.06)
                self.box((x,backy,1.12),(1.08,0.16,1.10),(69,82,88,255),0.05)
                for dx in (-0.43,0.43):
                    self.cylinder((x+dx,y-0.33,0.08),0.045,0.46,WOOD_DARK,14)
                    self.cylinder((x+dx,y+0.33,0.08),0.045,0.46,WOOD_DARK,14)
        # Sideboard with drawers, handles and framed artwork.
        self.box((1.3,7.0,0.65),(2.0,1.35,1.25),(100,70,48,255),0.04)
        for z in (0.42,0.78):
            self.box((1.3,6.29,z),(1.65,0.045,0.27),(142,104,70,255))
            for x in (0.85,1.75): self.sphere((x,6.25,z),(0.045,0.03,0.045),(193,157,99,255),1)
        self.lamp(1.3,7.0,1.28)
        # Ceiling pendant: rod, shade, inner warm light.
        self.cylinder((6,4.7,2.85),0.025,0.55,DARK,16)
        self.sphere((6,4.7,2.22),(0.55,0.55,0.32),(57,63,66,255),2)
        self.sphere((6,4.7,2.18),(0.34,0.34,0.14),(239,213,158,255),2)

    def build_office(self):
        self.box((5.4,6.5,0.82),(5.8,1.08,0.18),(118,78,47,255),0.05)
        for x in (2.8,5.4,8.0):
            self.cylinder((x,6.5,0.08),0.055,0.70,WOOD_DARK,16)
        # Monitor, stand and keyboard.
        self.box((5.2,7.0,1.65),(2.5,0.16,1.55),DARK,0.04)
        self.box((5.2,6.90,1.66),(2.28,0.05,1.32),(62,104,125,255))
        self.box((5.2,6.93,0.94),(0.16,0.18,0.28),METAL)
        self.box((5.2,6.64,0.84),(0.88,0.48,0.06),(65,75,79,255))
        for i in range(13): self.box((4.83+i*0.061,6.50,0.879),(0.036,0.21,0.008),(183,192,191,255))
        self.sphere((6.15,6.55,0.88),(0.10,0.17,0.035),DARK,2)
        # Office chair with back, seat, pedestal and five feet.
        self.shadow((5.1,4.25),(0.95,0.8))
        self.box((5.1,4.25,0.72),(1.12,1.0,0.22),(57,79,82,255),0.08)
        self.box((5.1,4.66,1.35),(1.12,0.18,1.15),(50,70,74,255),0.08)
        self.cylinder((5.1,4.25,0.12),0.10,0.55,METAL,24)
        for i in range(5):
            a=2*np.pi*i/5
            ex=5.1+0.52*np.cos(a); ey=4.25+0.52*np.sin(a)
            self.box(((5.1+ex)/2,(4.25+ey)/2,0.10),(0.62,0.075,0.08),DARK)
            self.sphere((ex,ey,0.10),(0.10,0.10,0.10),DARK,2)
        # Bookcase with shelves and books in varied sizes/colors.
        self.box((10.2,6.7,1.55),(1.45,1.0,3.05),(91,63,44,255),0.04)
        for z in (0.32,0.95,1.58,2.21,2.84): self.box((10.2,6.15,z),(1.33,0.92,0.07),(143,101,67,255))
        palette=[(55,102,122,255),(155,94,63,255),(79,119,88,255),(188,157,108,255),(81,83,116,255)]
        for shelf in range(4):
            x=9.68
            for j in range(4):
                h=0.36+0.11*((j+shelf)%3)
                col=palette[(j+shelf)%len(palette)]
                self.box((x,6.14,0.38+shelf*0.63+h/2),(0.18,0.58,h),col)
                x += 0.28
        self.plant(8.4,2.0,0.85)
        self.lamp(2.1,6.8,0.0)

    def build(self):
        self.shell(tiled=(self.idx==3 or self.idx==1))
        if self.idx==0: self.build_living()
        elif self.idx==1: self.build_kitchen()
        elif self.idx==2: self.build_bedroom()
        elif self.idx==3: self.build_bathroom()
        elif self.idx==4: self.build_dining()
        elif self.idx==5: self.build_office()
        combined = trimesh.util.concatenate(self.meshes)
        # Remove degenerate faces, recalculate consistent normals, and export
        # unindexed triangles to the tiny runtime NVM format.
        combined.remove_unreferenced_vertices()
        tri = combined.triangles
        normals = np.repeat(combined.face_normals[:,None,:], 3, axis=1)
        colors = combined.visual.vertex_colors[combined.faces]
        colors = colors[:,:,:3].astype(np.float32)/255.0
        vertices = np.concatenate((tri.astype(np.float32), normals.astype(np.float32), colors), axis=2)
        flat = vertices.reshape(-1,9).astype('<f4')
        path=OUT/f"room_{self.idx}.nvm"
        with path.open('wb') as f:
            f.write(b'NOVA3D1\0')
            f.write(struct.pack('<I',len(flat)))
            flat.tofile(f)
        print(f"{path.name}: {len(flat)//3:,} triangles, {path.stat().st_size/1024/1024:.2f} MB")
        return combined

if __name__ == '__main__':
    for i in range(6): RoomBuilder(i).build()
