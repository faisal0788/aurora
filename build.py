"""Build the Aurora presentation mod against the user's existing native-api objects.

Use the exact compile and link flags recorded by CMake. Only the display
backend and voxel compositor are recompiled. No writes to the game, toolkit or either worktree.
"""
import json, os, pathlib, re, shlex, shutil, subprocess, sys
P = pathlib.Path
src = P(__file__).resolve().parent
base = P(os.environ.get('YR_NATIVE', P.home()/'Games/yuri-api-test/native-api')).resolve()
obj = base/'build-linux'
test = '--test' in sys.argv
work = P(os.environ.get('AURORA_BUILD_ROOT',src/'work')).resolve()
windows = os.environ.get('AURORA_WINDOWS')
portable = os.environ.get('AURORA_APPDIR')
out = work/('qa' if test else 'aurora')
out.mkdir(exist_ok=True, parents=True)
name = 'check' if test else 'aurora'
if windows or portable:
    cc = [P(os.environ['PCRECOMP'])/'runtime/win32hle/screen.c']
else:
    commands = subprocess.check_output(['ninja','-t','commands','ra2'], cwd=obj, text=True).splitlines()
    cc = shlex.split(next(s for s in commands if s.endswith('/win32hle/screen.c')))
    link = shlex.split(commands[-1])
    if link[:2] != [':','&&'] or link[-2:] != ['&&',':'] or '-m32' not in cc:
        sys.exit('Expected the native Linux i386 Ninja build.')
    link = link[2:-2]
screen = P(cc[-1]).read_text()
def hook(anchor, code):
    global screen
    if screen.count(anchor) != 1:
        sys.exit('Unsupported screen.c version at '+anchor)
    screen = screen.replace(anchor, code)
hook('static void to_game(int x, int y, int *gx, int *gy) {','#include "aurora.h"\nstatic void to_game(int x, int y, int *gx, int *gy) {')
hook('static void to_game(int x, int y, int *gx, int *gy)', 'static void to_game(int x, int y, int *gx, int *gy, int hover)')
hook('to_game(e.motion.x, e.motion.y, &gx, &gy);', 'to_game(e.motion.x, e.motion.y, &gx, &gy, !e.motion.state);')
hook('to_game(e.button.x, e.button.y, &gx, &gy);', 'to_game(e.button.x, e.button.y, &gx, &gy, 0);')
hook('    if (*gx < 0) *gx = 0;', '    cameraPoint(gx,gy,w,h,0,(x-g_dst.x+.5f)*w/g_dst.w,(y-g_dst.y+.5f)*h/g_dst.h,hover);\n    if (*gx < 0) *gx = 0;')
if test:
    mouse_button = '            to_game(e.button.x, e.button.y, &gx, &gy, 0);'
    hook(mouse_button,mouse_button+'\n            if(down && page==0xffff)fprintf(stderr,"[sent] %d,%d\\n",gx,gy);')
hook('    present();\n}\n\n/* The guest moved', '''    int ax,ay;
    int button=fieldClick(!g_menu_depth,&ax,&ay);
    if(button){
        hle_input_mouse(WM_MOUSEMOVE,ax,ay);
        hle_input_mouse(button==SDL_BUTTON_LEFT?WM_LBUTTONDOWN:WM_RBUTTONDOWN,ax,ay);
        hle_input_mouse(button==SDL_BUTTON_LEFT?WM_LBUTTONUP:WM_RBUTTONUP,ax,ay);
    }
    present();
}

/* The guest moved''')
hook('    SDL_WarpMouseInWindow(g_win, g_dst.x', '    cameraPoint(&x,&y,w,h,1,0,0,0);\n    SDL_WarpMouseInWindow(g_win, g_dst.x')
hook('static void present(void) {', '''#include "aurora.h"
static void present(void) {''')
hook('if (seq == g_shown_seq && now - g_last_present < 250)', 'if (seq == g_shown_seq && now - g_last_present < 250 && !aurora_moving())')
hook('    if (g_menu_depth) menu_draw();', '''    aurora_draw(g_ren, g_dst, ww, wh, px, w, h, pitch, bpp);
    if (activeField && !g_menu_depth) refreshPointer(g_win,g_dst);
    if (g_menu_depth) menu_draw();
#ifdef AU_TEST
    test_frame(g_ren,ww,wh,px,w,h,pitch,bpp);
#endif''')
hook('        switch (e.type) {','''        if (!g_menu_depth && e.type==SDL_MOUSEMOTION) batchMotion(&e);
        if (!g_menu_depth && aurora_event(&e, g_win, g_ren, g_dst)) continue;
        switch (e.type) {''')
qa_size = '3840, 2160,' if '--4k' in sys.argv else '2560, 1440,' if '--1440p' in sys.argv else '1920, 1080,'
hook('1280, 960,',qa_size if test else '1280, 720,')
hook('    if (g_win) update_cursor();','''    if (g_win) update_cursor();
#ifdef AU_TEST
    if (g_win) test_input();
#endif''')
hook('if (bpp == 16 && hle_screen_compose_hook) {','''int detail=1,reuseField=0,economy=0;
    static int resolved,oldMesh,oldDetail,oldW,oldH,oldVox,countSnapshot;
    static unsigned lastSeq,lastComplete;
    static int oldSceneX,oldSceneY,oldVehicleCount;
    static Visible previousVehicles[MAX_VIS];
    static Actor snapshot[DRAW_LIST];
    int activeField=bpp==16 && playing() && enabled && !referenceView && w>=640 && h>=480;
    if(!activeField)resolved=0;
    if (activeField) {
        int outW,outH;
        SDL_GetRendererOutputSize(g_ren,&outW,&outH);
        prepare_world(g_mode<2?outW:0,outH);
        economy=economyMode();
        detail=!economy && !nativeBacking() && ra2_vox_hd_show && ra2_vox_hd_on && outW>w && outH>h && w<=2048 && h<=1080 ? 2:1;
        size_t need=(size_t)w*h*detail*detail;
        if (g_hd_n<need) {free(g_hd);g_hd=(uint32_t*)malloc(need*4);g_hd_n=g_hd?need:0;}
        if(g_hd){
            int vox=ra2_vox_hd_show&&ra2_vox_hd_on;
            reuseField=resolved&&g_tex&&lastSeq==seq&&oldMesh==mesh_ready&&oldDetail==detail&&oldW==w&&oldH==h&&oldVox==vox;
            if(reuseField){
                live_count=countSnapshot;
                memcpy(live,snapshot,countSnapshot*sizeof(Actor));
            }else{
                aurora_resolve(px,pitch,w,h,g_hd,detail);
                // A partial copy can arrive between two halves of a group.
                // In that case present the last complete texture and its exact
                // draw list once. Never paste missing actors onto a new view.
                if(resolved && mesh_ready && oldMesh && oldDetail==detail && oldW==w && oldH==h &&
                   vox && oldVox && g_tex && sceneX==oldSceneX && sceneY==oldSceneY &&
                   now-lastComplete<=34 && live_count<countSnapshot &&
                   (oldVehicleCount>vehicle_count || lostSelection(snapshot,countSnapshot))){
                    reuseField=1;resolved=0;
                    live_count=countSnapshot;vehicle_count=oldVehicleCount;
                    memcpy(live,snapshot,countSnapshot*sizeof(Actor));
                    memcpy(vehicles,previousVehicles,vehicle_count*sizeof(Visible));
                }else{
                    countSnapshot=live_count;
                    oldSceneX=sceneX;oldSceneY=sceneY;oldVehicleCount=vehicle_count;
                    memcpy(previousVehicles,vehicles,vehicle_count*sizeof(Visible));
                    memcpy(snapshot,live,live_count*sizeof(Actor));
                    lastComplete=now;lastSeq=seq;oldMesh=mesh_ready;oldDetail=detail;oldW=w;oldH=h;oldVox=vox;resolved=1;
                }
            }
            hd=2;
        }
    } else if (bpp == 16 && hle_screen_compose_hook && !enabled) {''')
hook('        SDL_UpdateTexture(g_tex, NULL, g_hd, tw * 4);','        if(!reuseField)SDL_UpdateTexture(g_tex, NULL, g_hd, tw * 4);')
hook('int fmt = bpp == 16 && !hd ?', 'int fmt = hd==2 ? SDL_PIXELFORMAT_ARGB8888 : bpp == 16 && !hd ?')
hook('int tw = hd ? 2 * w : w, th = hd ? 2 * h : h;', 'int tw = hd==2 ? w*detail : hd ? 2*w : w, th=hd==2 ? h*detail : hd ? 2*h : h;')
hook('g_tex_w = tw, g_tex_h = th, g_tex_fmt = fmt;', '''g_tex_w = tw, g_tex_h = th, g_tex_fmt = fmt;
        if (hd==2 && g_tex) SDL_SetTextureBlendMode(g_tex,SDL_BLENDMODE_NONE);''')
hook('    SDL_RenderPresent(g_ren);','''    SDL_RenderPresent(g_ren);
    if(economy){
        // The host presents on the game thread. Reserve at least 6 ms of
        // its 15 ms interval for input and simulation after a slow draw.
        uint32_t done=hle_ticks_ms();
        if(done-now>9u)g_last_present=done-9u;
    }''')
hook('    aurora_draw(g_ren,','''    if(hd==2 && g_tex && g_mode<2) {renderer=g_ren; light_scene(g_tex,detail,g_dst,ww,wh,w,h);groundMarks(g_dst,px,w,h,pitch);render_world(w,h,detail,ww,wh,g_dst,g_tex);}
    aurora_draw(g_ren,''')
if test:
    # Diagnose long frames without synchronising the GPU. The timings are
    # elapsed CPU-side intervals, including any wait inside a graphics call.
    hook('int detail=1,reuseField=0,economy=0;', '''static Uint32 previousSwap;
    Uint32 beforeField=SDL_GetTicks(),beforeWorld=0,afterWorld=0;
    int detail=1,reuseField=0,economy=0;''')
    hook('renderer=g_ren; light_scene(', 'beforeWorld=SDL_GetTicks();renderer=g_ren; light_scene(')
    hook('    aurora_draw(g_ren,', '    afterWorld=SDL_GetTicks();\n    aurora_draw(g_ren,')
    hook('    test_frame(g_ren,', '''    Uint32 afterUI=SDL_GetTicks();
    test_frame(g_ren,''')
    hook('    SDL_RenderPresent(g_ren);', '''    Uint32 beforeSwap=SDL_GetTicks();
    SDL_RenderPresent(g_ren);
    Uint32 swapped=SDL_GetTicks();
    if(previousSwap && beforeWorld && swapped-previousSwap>=80)
        fprintf(stderr,"[frame-lag] %u gap %u prepare %u world %u ui %u tests %u swap %u\\n",
            swapped,beforeField-previousSwap,beforeWorld-beforeField,afterWorld-beforeWorld,
            afterUI-afterWorld,beforeSwap-afterUI,swapped-beforeSwap);
    previousSwap=swapped;''')
hdvox=(base/'src/runtime/hdvox.c').read_text().replace('g_used[g_build] = 0;', 'g_used[g_build] = 0; clear_draw_list(g_build);')
if windows:  # This port uses SDL surfaces on both operating systems.
    hdvox=hdvox.replace('#ifndef _WIN32', '#if 1\n#include "win32hle.h"')
hdvox=hdvox.replace('if (!g_arena[0]) return;', 'if (!g_arena[0] && !have_draws(g_build)) return;').replace('if (!g_used[g_build]) return;', 'if (!g_used[g_build] && !have_draws(g_build)) return;')
(out/'voxel.c').write_text('#include "aurora.h"\nstatic int have_draws(int);static void clear_draw_list(int);\n'+hdvox+'\n#include "resolve.inc"\n')
(out/'terrain.h').write_text('static const char *terrainVertex='+json.dumps((src/'terrain.vert').read_text())+';\nstatic const char *fragment='+json.dumps((src/'terrain.frag').read_text())+';\n')

studio=src/'studio'
mesh=out/'fleet.dat'
edits=work/'mesh-edits'
files=sorted(edits.glob('*.aumesh'))
deps=sorted(p for p in studio.rglob('*') if p.suffix in ('.h','.hpp','.inc','.cpp'))
stamp=out/'model-inputs.txt'
sources=''.join(f'{p.name} {p.stat().st_size} {p.stat().st_mtime_ns}\n' for p in deps+files)
if portable:
    if not mesh.is_file():
        sys.exit('Missing AppImage model library.')
elif not mesh.is_file() or not stamp.exists() or stamp.read_text()!=sources:
    binary=work/('mesh-compiler.exe' if os.name=='nt' else 'mesh-compiler')
    if not binary.exists() or any(p.stat().st_mtime>binary.stat().st_mtime for p in deps):
        subprocess.run(['g++','-O2','-std=c++17',studio/'export.cpp','-o',binary],check=True)
    with (out/'mesh.tmp').open('wb') as f:subprocess.run([binary,edits],stdout=f,check=True)
    (out/'mesh.tmp').replace(mesh)
    stamp.write_text(sources)
def write_shaders():
    with (out/'programs.h').open('a') as header:
        header.write('static const char *skySource='+json.dumps((src/'tempest.frag').read_text())+';\n')
        for suffix in ('vert','frag'):
            header.write('static const char *land_'+suffix+'='+json.dumps((src/('land.'+suffix)).read_text())+';\n')
def asset(file):
    return json.dumps(('Z:' if windows and os.name!='nt' else '')+file.as_posix())
(out/'programs.h').write_text('#define AU_WORKS '+asset(src/'works.png')+'\n#define AU_BUFFER '+asset(mesh)+'\n#define AU_TILES '+asset(work/'tiles.dat')+'\n#define AU_EARTH '+asset(src/'earth.png')+'\nstatic const char *vertex3d='+json.dumps((src/'world.vert').read_text())+';\nstatic const char *pixel3d='+json.dumps((src/'world.frag').read_text())+';\nstatic const char *cavitySource='+json.dumps((src/'cavity.frag').read_text())+';\n')
write_shaders()
folder=out.parent/'mods/yr'/('QA' if test else 'Aurora')
folder.mkdir(exist_ok=True,parents=True)
for asset in (src/'models').iterdir():
    if asset.suffix in ('.vxl','.hva'):shutil.copyfile(asset,folder/asset.name)
# Reuse the host keyboard layout for binding and playing.
screen += '\nint auroraVirtualKey(SDL_Scancode sc){return vk_of(sc); }\n'
(out/'screen-aurora.c').write_text(screen)
# Import the same field declarations used by the installed local API.
if not test:
    # Set a closer initial view only in the new profile.
    config=folder/'RA2MD.INI'
    if not config.exists():
        ini=base/'game/RA2MD.INI'
        original=ini.read_bytes() if ini.is_file() else b'[Video]\nScreenWidth=1280\nScreenHeight=720\n[Intro]\nPlay=no\n'
        original=re.sub(rb'(?im)^ScreenWidth=\d+',b'ScreenWidth=1280',original)
        original=re.sub(rb'(?im)^ScreenHeight=\d+',b'ScreenHeight=720',original)
        config.write_bytes(original)
names = 'TACTICAL_INSTANCE CURRENT_PLAYER MAP_INSTANCE MAP_CELLS OBJ_LOCATION HOUSE_TYPE UNIT_TYPE_ARRAY BUILDING_TYPE_ARRAY INFANTRY_TYPE_ARRAY TYPE_COST TYPE_NAME HOUSE_ARRAY HOUSE_POWER_OUT HOUSE_POWER_DRAIN HOUSE_BALANCE DVC_COUNT DVC_ITEMS TECHNO_ARRAY TECHNO_OWNER OBJ_IS_SELECTED OBJ_IS_ALIVE OBJ_IN_LIMBO OBJ_HEALTH VT_UNIT VT_INFANTRY VT_AIRCRAFT VT_BUILDING UNIT_TYPE INFANTRY_TYPE AIRCRAFT_TYPE BUILDING_TYPE TYPE_STRENGTH TYPE_ID HOUSE_COLOR INFANTRY_SEQUENCE CELL_OVERLAY OVERLAY_TYPE_ARRAY CELL_OVERLAY_DATA OBJ_IS_ON_MAP MISSION_CURRENT HOUSE_DEFEATED HOUSE_INDEX'.split()
api = (base/'src/runtime/gameapi.c').read_text().splitlines()
defs = [line for line in api if line.startswith('#define ') and line.split()[1] in names]
if len(defs)!=len(names):
    sys.exit('Incompatible local game API')
(out/'fields.h').write_text('\n'.join(defs)+'\n')
user32=P(cc[-1]).with_name('user32.c')
(out/'user-aurora.c').write_text(user32.read_text()+'\n'+(src/'widgets.inc').read_text())
# Go straight to the main menu: the first movie the game opens is the
# publisher logo. Report it as a single frame so it ends at once.
bink=P(cc[-1]).with_name('bink.c').read_text()
mark='    b->FrameNum = 1, b->LastFrameNum = 0;'
if bink.count(mark)!=1:
    sys.exit('Unsupported bink.c version')
# The radar movie player drains due frames until BinkWait yields. The
# host clamps NextFrame to Frames, so after the final decode the same
# frame otherwise stays due forever. Yield to the host for end-of-clip
# handling, and allow a seek (including a one-frame loop) to decode again.
pause='if (b->paused) RET(1, 1);'
seek='b->done = 0, b->FrameNum = 1;'
if bink.count(pause)!=1 or bink.count(seek)!=1:
    sys.exit('Unsupported video wait/seek implementation')
bink=bink.replace(pause,'if (b->paused || (b->FrameNum >= b->Frames && b->LastFrameNum == b->FrameNum)) RET(1, 1);')
bink=bink.replace(seek,seek+' b->LastFrameNum = 0;')
(out/'bink-aurora.c').write_text(bink.replace(mark,mark+'\n    { static int opened; if (!opened++ && !getenv("AURORA_LOGO")) b->Frames = 1; }'))
wraps = ['-Wl,--wrap=win32hle_register,--wrap=hle_ws_poll']
for cls in ['Anim','Bullet','VoxelAnim','Particle','ParticleSystem','Wave']:
    wraps.append('-Wl,--wrap='+cls+'Class__virtual_69')
for cls in ['Unit','Infantry','Building','Aircraft','Terrain']:
    wraps.append('-Wl,--wrap='+cls+'Class__virtual_91')
wraps.append('-Wl,--wrap=TechnoClass__virtual_68,--wrap=TechnoClass__virtual_278,--wrap=WWMouseClass__virtual_15')
wraps.append('-Wl,--wrap=BuildingClass__virtual_70,--wrap=TerrainClass__virtual_70')
for cls in ['Unit','Infantry','Building','Aircraft','Terrain']:
    wraps.append('-Wl,--wrap='+cls+'Class__virtual_69')
wraps.append('-Wl,--wrap=script_start,--wrap=ra2_api_frame')
if windows:
    from packaging.windows import compile_windows
    compile_windows(src,base,out,P(windows),wraps)
    sys.exit(0)
if portable:
    from packaging.appimage.native import compile_linux
    compile_linux(src,base,out,P(portable)/'usr',wraps)
    if not (out/'ra2.ini').exists():
        (out/'ra2.ini').write_text('[present]\nscale=sharp\nfullscreen=1\nhdvoxels=1\n')
    sys.exit(0)
flags = cc[:cc.index('-MD')] + ['-I'+str(src),'-I'+str(out),'-O3','-msse2','-Wall','-Wextra','-Wno-missing-field-initializers']
if test:
    flags += ['-DAU_TEST', '-I'+str(src/'tests')]
def compile_unit(f):
    o = out/(name+'-'+f.stem+'.o')
    ignore=['-Wno-unused-function'] if f.name=='user-aurora.c' else []
    subprocess.run(flags+ignore+['-c',f,'-o',o],cwd=obj,check=True)
    return str(o)
link[link.index(cc[cc.index('-o')+1])] = compile_unit(out/'screen-aurora.c')
link[link.index('CMakeFiles/ra2.dir/src/runtime/hdvox.c.o')]=compile_unit(out/'voxel.c')
link[link.index('-o')+1] = str(out/(name+'.new'))
slot=next(i for i,a in enumerate(link) if a.endswith('/win32hle/user32.c.o'))
link[slot]=compile_unit(out/'user-aurora.c')
slot=next(i for i,a in enumerate(link) if a.endswith('/win32hle/bink.c.o'))
link[slot]=compile_unit(out/'bink-aurora.c')
link[1:1] = [compile_unit(src/'aurora.c'),compile_unit(src/'battle.c'),compile_unit(src/'room.c')]
if test:
    link.insert(1,compile_unit(src/'tests'/'test.c'))
subprocess.run(link+wraps+['-lpng','-lGL','-s'],cwd=obj,check=True)
(out/(name+'.new')).replace(out/name)
if not test and not (out/'ra2.ini').exists():
    (out/'ra2.ini').write_text('[present]\nscale=sharp\nfullscreen=1\nhdvoxels=1\n')
print(out/name)
