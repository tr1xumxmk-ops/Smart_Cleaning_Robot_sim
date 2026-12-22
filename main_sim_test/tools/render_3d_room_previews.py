from pathlib import Path
import struct, numpy as np, trimesh
import vtk
from vtk.util import numpy_support
from PIL import Image, ImageDraw, ImageFont
ROOT=Path(__file__).resolve().parents[1]
AS=ROOT/'assets'
ROOMS=AS/'rooms'
NAMES=['Living Room','Kitchen','Bedroom','Bathroom','Dining Room','Home Office']

def read_nvm(path):
    with open(path,'rb') as f:
        magic=f.read(8); count=struct.unpack('<I',f.read(4))[0]
        if magic != b'NOVA3D1\0': raise ValueError(path)
        data=np.fromfile(f,dtype='<f4',count=count*9).reshape((-1,9))
    return data.reshape((-1,3,9))

def poly_from_triangles(tris):
    pts=vtk.vtkPoints(); pts.SetData(numpy_support.numpy_to_vtk(tris[:,:,:3].reshape(-1,3),deep=True))
    cells=vtk.vtkCellArray()
    for i in range(len(tris)):
        cells.InsertNextCell(3)
        cells.InsertCellPoint(i*3);cells.InsertCellPoint(i*3+1);cells.InsertCellPoint(i*3+2)
    poly=vtk.vtkPolyData();poly.SetPoints(pts);poly.SetPolys(cells)
    colors=np.clip(tris[:,0,6:9]*255,0,255).astype(np.uint8)
    arr=numpy_support.numpy_to_vtk(colors,deep=True,array_type=vtk.VTK_UNSIGNED_CHAR);arr.SetNumberOfComponents(3);arr.SetName('colors')
    poly.GetCellData().SetScalars(arr)
    return poly

def make_actor(poly):
    mapper=vtk.vtkPolyDataMapper(); mapper.SetInputData(poly); mapper.SetScalarModeToUseCellData(); mapper.SetColorModeToDirectScalars()
    a=vtk.vtkActor();a.SetMapper(mapper)
    p=a.GetProperty();p.SetAmbient(0.28);p.SetDiffuse(0.78);p.SetSpecular(0.20);p.SetSpecularPower(26);p.SetInterpolationToPhong()
    return a

def sphere_mesh(center,scale,color,subdiv=2):
    m=trimesh.creation.icosphere(subdivisions=subdiv)
    m.apply_scale(scale);m.apply_translation(center);m.visual.vertex_colors=np.tile(np.array([*color,255],dtype=np.uint8),(len(m.vertices),1));return m

def cylinder_mesh(center,r,h,color,sections=32):
    m=trimesh.creation.cylinder(radius=r,height=h,sections=sections);m.apply_translation(center);m.visual.vertex_colors=np.tile(np.array([*color,255],dtype=np.uint8),(len(m.vertices),1));return m

def add_robot(renderer):
    meshes=[]
    meshes.append(cylinder_mesh((5.3,1.1,0.13),0.52,.15,(35,42,46),48))
    meshes.append(cylinder_mesh((5.3,1.1,.28),.47,.28,(48,69,78),48))
    meshes.append(cylinder_mesh((5.3,1.1,.47),.405,.055,(189,202,198),48))
    meshes.append(cylinder_mesh((5.35,1.12,.56),.12,.13,(28,36,41),32))
    meshes.append(cylinder_mesh((5.35,1.12,.68),.105,.025,(46,202,187),32))
    meshes.append(sphere_mesh((5.3,.64,.29),(.075,.075,.075),(55,222,203),2))
    for center,rad,shade in [((1.5,1.1,.06),.15,.68),((3.8,1.2,.06),.12,.42),((6.0,1.2,.06),.17,.76),((8.7,1.4,.06),.11,.31)]:
        c=(int(66+120*shade),int(42+50*shade),int(18+30*shade))
        meshes.append(cylinder_mesh(center,rad,.035,c,24))
        meshes.append(sphere_mesh((center[0]+.03,center[1]-.02,.08),(rad*.45,rad*.45,rad*.5),c,1))
    mesh=trimesh.util.concatenate(meshes)
    tri=mesh.triangles; colors=mesh.visual.vertex_colors[mesh.faces][:,:,:3].astype(np.float32)/255
    normals=np.repeat(mesh.face_normals[:,None,:],3,axis=1)
    t=np.concatenate([tri,normals,colors],axis=2).astype(np.float32).reshape(-1,3,9)
    renderer.AddActor(make_actor(poly_from_triangles(t)))

def render_room(idx, out_path, size=(1600,1000)):
    tris=read_nvm(ROOMS/f'room_{idx}.nvm')
    renderer=vtk.vtkRenderer();renderer.SetBackground(0.035,0.055,0.073);renderer.SetBackground2(0.08,0.12,0.15);renderer.SetGradientBackground(True)
    renderer.AddActor(make_actor(poly_from_triangles(tris)))
    add_robot(renderer)
    ren=vtk.vtkRenderWindow();ren.SetOffScreenRendering(1);ren.SetSize(*size);ren.AddRenderer(renderer);ren.SetMultiSamples(8)
    camera=renderer.GetActiveCamera();target=np.array([6.0,4.55,0.8]);yaw=np.deg2rad(-56);pitch=np.deg2rad(33);dist=16.5
    pos=target+np.array([dist*np.cos(pitch)*np.cos(yaw),dist*np.cos(pitch)*np.sin(yaw),dist*np.sin(pitch)])
    camera.SetFocalPoint(*target);camera.SetPosition(*pos);camera.SetViewUp(0,0,1);camera.SetViewAngle(42);camera.ParallelProjectionOff()
    renderer.ResetCameraClippingRange();ren.Render()
    w2i=vtk.vtkWindowToImageFilter();w2i.SetInput(ren);w2i.SetInputBufferTypeToRGB();w2i.ReadFrontBufferOff();w2i.Update()
    img=vtk.util.numpy_support.vtk_to_numpy(w2i.GetOutput().GetPointData().GetScalars()).reshape(size[1],size[0],3)[::-1]
    Image.fromarray(img).save(out_path)
    ren.Finalize()

for i,n in enumerate(NAMES):
    out=AS/f'room_{i}.png'; render_room(i,out)
    print(out)
# room gallery
thumbs=[]
for i,n in enumerate(NAMES):
    im=Image.open(AS/f'room_{i}.png').convert('RGB');im.thumbnail((560,350))
    thumbs.append(im.copy())
W,H=1800,810; canvas=Image.new('RGB',(W,H),(9,20,31)); draw=ImageDraw.Draw(canvas)
try: font=ImageFont.truetype('/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf',18)
except: font=None
for i,im in enumerate(thumbs):
    x=30+(i%3)*590;y=25+(i//3)*380
    canvas.paste(im,(x,y));draw.rectangle((x,y+350,x+560,y+385),fill=(20,41,57));draw.text((x+14,y+358),f'{i+1:02d}  /  {NAMES[i].upper()}',font=font,fill=(223,240,240))
canvas.save(AS/'room_gallery.png')
# refresh menu/dashboard design previews using new 3D frame
room=Image.open(AS/'room_0.png').convert('RGB')
# Menu composition
W,H=1600,1000; menu=Image.new('RGB',(W,H),(7,18,29));d=ImageDraw.Draw(menu)
try:
    fsmall=ImageFont.truetype('/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf',18)
    fmed=ImageFont.truetype('/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf',25)
    fbig=ImageFont.truetype('/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf',76)
    fbtn=ImageFont.truetype('/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf',20)
except: fsmall=fmed=fbig=fbtn=None
d.rounded_rectangle((53,55,575,945),radius=28,fill=(10,25,38),outline=(45,75,91),width=2)
d.rounded_rectangle((612,55,1548,945),radius=28,fill=(10,25,38),outline=(45,75,91),width=2)
# marks
uni=Image.open(AS/'university_logo.png').convert('RGB');eng=Image.open(AS/'engineering_logo.png').convert('RGB')
uni.thumbnail((86,86));eng.thumbnail((86,86));menu.paste(uni,(90,88));menu.paste(eng,(194,88))
d.text((440,116),'A-G02',font=fmed,fill=(111,220,207))
d.text((90,264),'N O V A',font=fbig,fill=(243,247,245));d.text((95,360),'THE LIVING SANCTUARY',font=fmed,fill=(116,216,204))
d.line((90,420,535,420),fill=(49,90,104),width=3)
d.text((90,474),'A CLEANER WORLD.',font=fmed,fill=(232,241,241));d.text((90,514),'ONE ROOM AT A TIME.',font=fmed,fill=(232,241,241))
for i,t in enumerate(['Deploy NOVA R1 into a modern home, scan each','environment, and restore every room with','autonomous dirt-priority cleaning.']):d.text((90,588+i*34),t,font=fsmall,fill=(157,181,190))
d.rounded_rectangle((88,730,535,795),radius=12,fill=(104,218,201));d.text((115,750),'▶  DEPLOY NOVA  /  START MISSION',font=fbtn,fill=(6,23,31))
d.text((91,852),'06       GREEDY       R1',font=fmed,fill=(116,218,205))
d.text((91,896),'ROOMS     STRATEGY     ROBOT',font=fsmall,fill=(125,155,166))
d.text((650,90),'ENVIRONMENT PREVIEW',font=fmed,fill=(234,243,244));d.text((1335,92),'● ENGINE READY',font=fsmall,fill=(113,219,203))
room.thumbnail((895,730));menu.paste(room,(635,155))
d.text((652,892),'LIVING ROOM / 01',font=fmed,fill=(224,239,241));d.text((1240,896),'OPENGL 3.3  •  REAL-TIME 3D',font=fsmall,fill=(123,164,174))
menu.save(AS/'menu_preview.png')
# dashboard
W,H=1600,1000;dash=Image.new('RGB',(W,H),(7,18,29));d=ImageDraw.Draw(dash)
d.rounded_rectangle((28,26,1572,974),radius=26,fill=(11,25,37),outline=(46,78,95),width=2)
d.rounded_rectangle((50,48,1550,130),radius=16,fill=(18,35,49),outline=(45,75,91),width=1)
d.text((82,73),'NOVA  /  SMART CLEANING ROBOT',font=fmed,fill=(239,247,248));d.text((1280,82),'● SIMULATION ONLINE',font=fsmall,fill=(122,224,204))
d.rounded_rectangle((50,150,1168,920),radius=16,fill=(13,28,41),outline=(45,75,91),width=1)
d.text((75,176),'LIVE ENVIRONMENT',font=fmed,fill=(229,242,243));d.text((830,180),'REAL-TIME 3D • ORBIT • ZOOM',font=fsmall,fill=(115,197,195))
room=Image.open(AS/'room_0.png').convert('RGB');room.thumbnail((1068,670));dash.paste(room,(74,228))
d.rounded_rectangle((1188,150,1550,920),radius=16,fill=(18,32,46),outline=(45,75,91),width=1)
d.text((1220,180),'MISSION CONSOLE',font=fmed,fill=(238,246,246));d.text((1220,245),'SELECT ENVIRONMENT',font=fsmall,fill=(121,153,168))
d.rounded_rectangle((1220,280,1518,335),radius=10,fill=(27,48,64),outline=(53,83,100));d.text((1240,298),'Living Room  ▼',font=fmed,fill=(231,240,241))
d.text((1220,380),'ROBOT STATUS',font=fsmall,fill=(121,153,168));d.rounded_rectangle((1220,411,1518,464),radius=10,fill=(18,49,48),outline=(42,94,86));d.text((1242,426),'●  CLEANING',font=fmed,fill=(119,223,203))
d.text((1220,500),'CLEANING COMPLETION',font=fsmall,fill=(121,153,168));d.text((1220,535),'68%',font=fbig,fill=(236,245,246));d.rounded_rectangle((1220,633,1518,650),radius=8,fill=(39,57,72));d.rounded_rectangle((1220,633,1423,650),radius=8,fill=(99,207,191))
for boxx,boxy,title,val in [(1220,685,'BATTERY','86%'),(1372,685,'CLEANING STEPS','34'),(1220,770,'DIRT REMAINING','42'),(1372,770,'TARGET PATCH','P-05')]:
    d.rounded_rectangle((boxx,boxy,boxx+146,boxy+70),radius=9,fill=(23,42,57),outline=(46,73,91));d.text((boxx+12,boxy+10),title,font=fsmall,fill=(123,153,166));d.text((boxx+12,boxy+37),val,font=fmed,fill=(231,241,242))
dash.save(AS/'dashboard_preview.png')
