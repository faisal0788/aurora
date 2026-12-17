#include "view.hpp"
#include "net.hpp"
#include <filesystem>
#include <fstream>
#include <sstream>
#include <iostream>
#include <utility>
#include <stdexcept>
#include <functional>
#include <cstring>
namespace tide {
namespace fs=std::filesystem;
using std::string;
using std::to_string;
constexpr unsigned Teal=0x68f0cc, Sky=0x72bcff, Gold=0xf3bc58, Red=0xff7962, Light=0xedf5f9,
 Dim=0x91aab9, Panel=0x0d1c28, Deck=0x142938, Shade=0x07141e, Edge=0x294251;
enum Page{Menu,Game,Pause,Options,Editor,Connect,Waiting,Finished};
enum Action{Play=1,Resume,Continue,PauseGame,Workshop,Back,Quit,Settings,Multiplayer,ConnectNow,SaveGame,QuitMatch,MapSelect,AiSelect,
 ToggleAudio,ToggleFullscreen,ToggleScroll,ToggleDetail,Speed,ResetMap,SaveMap,TestMap,LoadMap,Undo,SelectTab,Buy,OrderMode,GoHome,ShowRange,Paint,CenterQueue};
struct Button{float x,y,w,h;int action,param;bool contains(float u,float v)const{return u>=x&&v>=y&&u<x+w&&v<y+h;}};
struct Sound{
 SDL_AudioDeviceID dev=0;bool on=true;
 void init(){
  SDL_AudioSpec spec{};spec.freq=24000;spec.format=AUDIO_F32;spec.channels=1;spec.samples=512;
  dev=SDL_OpenAudioDevice(nullptr,0,&spec,nullptr,0);if(dev)SDL_PauseAudioDevice(dev,0);
 }
 void play(int note){
  if(!dev||!on||SDL_GetQueuedAudioSize(dev)>17000)return;
  unsigned state=777;int n=note<0?3700:1470;float audio[3700];
  for(int i=0;i<n;i++){
   float u=float(i)/n;
   state=state*1664525u+1013904223u;float noise=(int(state>>16)-32768)/32768.f;
   float tone=note<0?(.49f*noise+.54f*sinf(i*.027f*(1.7f-u))):.57f*sinf(i*note*2*Pi/24000);
   audio[i]=tone*(1-u)*(1-u)*.22f;
  }
  SDL_QueueAudio(dev,audio,sizeof(float)*n);
 }
};
string load(const fs::path& path){
 std::ifstream f(path,std::ios::binary);if(!f)return "";
 if(fs::file_size(path)>8000000)return "";
 std::ostringstream t;t<<f.rdbuf();return t.str();
}
bool storeFile(const fs::path& path,const string& text){
 fs::path temp=path;temp+=".writing";
 {std::ofstream f(temp,std::ios::binary);if(!f)return false;f<<text;f.close();if(!f)return false;}
 std::error_code ec;
 if(fs::exists(path)){auto prior=path;prior+=".bak";fs::remove(prior,ec);fs::rename(path,prior,ec);if(ec)return false;}
 fs::rename(temp,path,ec);return !ec;
}
struct GameApp{
 SDL_Window* window=nullptr;SDL_GLContext context=nullptr;
 fs::path profile;Scene scene;Painter ui;Sound sound;
 World g; Map custom=Map::coast(),draft=custom;std::deque<Map> history;
 std::unique_ptr<Client> link;
 Page page=Menu,previous=Menu;bool running=true,fullscreen=false,scroll=true,customOn=false,customValid=false;
 bool dragging=false,pan=false,rotate=false,draw=false,minidrag=false;
 int ai=1,tab=0,tool=Grass,mode=-1,speed=1,lastGroup=0;
 std::set<int> groups[10];
 float x=0,y=0,downX=0,downY=0,w=1440,h=810,sidebar=264,ux=1,ratioX=1,ratioY=1;
 int px=0,py=0;
 float clock=0,acc=0,messageEnd=0,lastGroupTime=0,lastBang=0,velX=0,velY=0;
 string message,endpoint="127.0.0.1:48900",desc;
 std::vector<Button> buttons;
 int me()const{return scene.me;}
 bool field()const{return page==Game||page==Editor;}
 int team()const{return scene.me;}
 auto &selection(){return scene.selected;}
 int pointerCell()const{
  if(x<0||x>=w-sidebar||y<0||y>=h)return -1;
  auto p=scene.cam.ground(x,y);return cell((int)floorf(p.x),(int)floorf(p.y));
 }
 void note(string text){message=std::move(text);messageEnd=clock+2.4f;}
 void settings(){
  std::ostringstream out;out<<sound.on<<' '<<scene.detail<<' '<<scroll<<' '<<fullscreen<<' '<<speed<<'\n';storeFile(profile/"settings.cfg",out.str());
 }
 void dimensions(){
  int width,height;SDL_GetWindowSize(window,&width,&height);SDL_GL_GetDrawableSize(window,&px,&py);
  ux=std::max(.5f,std::min(px/1100.f,py/810.f));
  w=px/ux;h=py/ux;
  ratioX=w/std::max(1,width);ratioY=h/std::max(1,height);
  scene.cam.w=w;scene.cam.h=h;glViewport(0,0,px,py);
 }
 void init(bool hidden,int width,int height,string dataPath,string profilePath){
  SDL_SetMainReady();if(SDL_Init(SDL_INIT_VIDEO|SDL_INIT_TIMER)<0||TTF_Init())throw std::runtime_error(SDL_GetError());
  if(!SDL_InitSubSystem(SDL_INIT_AUDIO))sound.init();
  char* base=SDL_GetBasePath();char* prefs=SDL_GetPrefPath("Aurora","Tideline");
  if(!base||!prefs)throw std::runtime_error("No installation or profile directory");
  ui.assets=dataPath.empty()?string(base)+"assets":dataPath;
  profile=fs::u8path(profilePath.empty()?string(prefs):profilePath);SDL_free(prefs);SDL_free(base);
  fs::create_directories(profile);
  std::istringstream saved(load(profile/"settings.cfg"));saved>>sound.on>>scene.detail>>scroll>>fullscreen>>speed;
  speed=std::clamp(speed,0,2);
  customValid=custom.decode(load(profile/"coast.tide"));draft=custom;
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION,2);SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION,1);
  SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE,24);SDL_GL_SetAttribute(SDL_GL_STENCIL_SIZE,8);SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER,1);
  for(int aa:{4,0}){
   SDL_GL_SetAttribute(SDL_GL_MULTISAMPLEBUFFERS,aa?1:0);SDL_GL_SetAttribute(SDL_GL_MULTISAMPLESAMPLES,aa);
   window=SDL_CreateWindow("Aurora 2.0  /  Tideline",SDL_WINDOWPOS_CENTERED,SDL_WINDOWPOS_CENTERED,width,height,
     SDL_WINDOW_OPENGL|SDL_WINDOW_RESIZABLE|SDL_WINDOW_ALLOW_HIGHDPI|(hidden?SDL_WINDOW_HIDDEN:0));
   if(window&&(context=SDL_GL_CreateContext(window)))break;
   if(window)SDL_DestroyWindow(window);window=nullptr;
  }
  if(!window)throw std::runtime_error(SDL_GetError());
  SDL_SetWindowMinimumSize(window,960,640);if(fullscreen&&!hidden)SDL_SetWindowFullscreen(window,SDL_WINDOW_FULLSCREEN_DESKTOP);
  SDL_GL_SetSwapInterval(hidden?0:1);SDL_ShowCursor(SDL_DISABLE);
  dimensions();scene.init();scene.build(g.map);
  std::cout<<"Tideline x64 | "<<glGetString(GL_RENDERER)<<" | "<<px<<" x "<<py<<"\n";
 }
 ~GameApp(){
  if(sound.dev)SDL_CloseAudioDevice(sound.dev);
  if(context){ui.clear();SDL_GL_DeleteContext(context);}
  if(window)SDL_DestroyWindow(window);TTF_Quit();SDL_Quit();
 }
 void cancel(){
  scene.ghost=mode=-1;dragging=draw=rotate=pan=minidrag=false;
  velX=velY=0;
 }
 void switchPage(Page p){
  cancel();buttons.clear();
  if(page==Connect)SDL_StopTextInput();
  page=p;if(p==Connect)SDL_StartTextInput();
 }
 void home(){
  auto p=center(g.map.home[me()]);
  scene.cam.x=p.x;scene.cam.y=p.y+.84f;
  scene.cam.turn=me()?.42f:-.42f;scene.cam.zoom=1;scene.cam.tilt=.82f;
  velX=velY=0;
 }
 void start(World next,Page dest=Game,int s=0){
  g=std::move(next);scene.me=s;switchPage(dest);tab=0;acc=0;
  selection().clear();for(auto& group:groups)group.clear();
  scene.signal=-1;scene.hover=0;scene.range=false;message.clear();
  scene.cam.side=sidebar;scene.build(g.map);home();
  if(dest==Editor){scene.cam.x=Width/2;scene.cam.y=Height/2;scene.cam.turn=0;scene.cam.tilt=1.35;scene.cam.zoom=.28f;}
 }
 void menu(){
  link.reset();start(World(Map::coast(),0),Menu);scene.cam.side=0;
 }
 void problem(const string& what){menu();note(what);}
 int producer(int k){
  for(int i:selection())if(auto e=g.find(i);e&&e->kind==spec[k].producer&&e->ready()&&e->side==me())return i;
  int best=7,id=0;
  for(auto& [i,e]:g.units)if(e.kind==spec[k].producer&&e.side==me()&&e.ready()&&int(e.queue.size())<best){best=e.queue.size();id=i;}
  return id;
 }
 bool send(Order o){
  if(link)return link->send(o);
  return g.command(me(),o);
 }
 void buy(int k){
  cancel();
  if(g.players[me()].money<spec[k].cost){note("Need more credits");return;}
  if(k<Miner){scene.ghost=k;note("Choose a green site near your base");return;}
  int i=producer(k);
  if(!i){note(string("Build a ")+spec[spec[k].producer].name+" first");return;}
  if(send({Train,i,0,k})){note(string(spec[k].name)+" queued");selection()={i};}
  else note("Production queue full");
 }
 void applyTool(){
  int i=pointerCell();if(!valid(i))return;
  if(tool<TileCount){
   if(draft.tile[i]==tool)return;
   draft.tile[i]=tool;draft.amount[i]=tool==Ore?3600:0;
  }else draft.home[tool-TileCount]=i;
  g.map=draft;scene.build(draft);
 }
 void action(int a,int v=0){
  sound.play(730);
  switch(a){
   case Play:start(World(customOn?custom:Map::coast(),ai));break;
   case Resume:switchPage(Game);break;
   case Continue:{
    World old;
    if(!old.restore(load(profile/"skirmish.save"))){note("No valid local save yet");return;}
    start(std::move(old));note("Skirmish restored");break;}
   case SaveGame:
    if(!link&&g.tick<=360000&&g.journal.size()<=120000&&storeFile(profile/"skirmish.save",g.save()))note("Skirmish saved");
    else note("Could not save this match");break;
   case PauseGame:if(link)note("Online match continues  /  Esc to leave");else switchPage(Pause);break;
   case QuitMatch:menu();break;
   case Quit:running=false;break;
   case Settings:previous=page;switchPage(Options);break;
   case Back:if(page==Options){settings();switchPage(previous);}else menu();break;
   case Multiplayer:switchPage(Connect);break;
   case ConnectNow:{
    auto p=endpoint.find(':');if(p==string::npos){note("Enter an IPv4 address and port");break;}
    auto client=std::make_unique<Client>();client->join(endpoint.substr(0,p),std::stoi(endpoint.substr(p+1)));
    link=std::move(client);switchPage(Waiting);break;
   }
   case Workshop:
    draft=customValid?custom:Map::coast();start(World(draft,0),Editor);history.clear();break;
   case LoadMap:if(customValid){draft=custom;start(World(draft,0),Editor);history.clear();}else note("No saved map");break;
   case ResetMap:history.push_back(draft);draft=Map::coast();start(World(draft,0),Editor);break;
   case SaveMap:case TestMap:{
    if(!draft.playable()){note("Check bases, nearby crystals and a clear land route");break;}
    if(a==TestMap)start(World(draft,ai));
    else if(storeFile(profile/"coast.tide",draft.encode())){custom=draft;customOn=customValid=true;note("Map saved to Custom coast");}
    else note("Map write failed");break;
   }
   case Undo:if(!history.empty()){draft=history.back();history.pop_back();g.map=draft;scene.build(draft);}break;
   case MapSelect:if(customValid)customOn=!customOn;else note("Save a map in the editor to unlock this option");break;
   case AiSelect:ai=(ai+1)%3;break;
   case ToggleAudio:sound.on=!sound.on;break;
   case ToggleScroll:scroll=!scroll;break;
   case ToggleDetail:scene.detail=!scene.detail;break;
   case ToggleFullscreen:if(SDL_SetWindowFullscreen(window,fullscreen?0:SDL_WINDOW_FULLSCREEN_DESKTOP)==0)fullscreen=!fullscreen;dimensions();break;
   case Speed:speed=(speed+1)%3;break;
   case SelectTab:cancel();tab=v;break;
   case GoHome:home();break;
   case ShowRange:scene.range=!scene.range;break;
   case Buy:buy(v);break;
   case Paint:tool=v;break;
   case OrderMode:
    cancel();
    if(v==Boost){note(send({Boost})?"Overdrive engaged":"Overdrive needs power and charge");}
    else if(v==Stop||v==Cancel){for(int id:selection())send({v,id});}
    else {mode=v;note(v==Sweep?"Choose an attack-move destination":v==Repair?"Choose a repair zone":"Choose a visible strike zone");}
    break;
  }
 }
 void minimap(){
  scene.cam.x=(x-w+sidebar-14)*Width/(sidebar-28);
  scene.cam.y=(y-64)*Height/158;scene.cam.clamp();velX=velY=0;
 }
 void order(bool explicitMode){
  int c=pointerCell();if(!valid(c))return;
  int who=scene.pick(g,x,y),n=0;bool ok=false;
  auto& f=g.players[me()];
  auto enemy=g.find(who);
  if(scene.ghost>=0){
   if(g.canBuild(me(),scene.ghost,c))ok=send({Build,0,c,scene.ghost});
   if(!ok){note(scene.ghost==Pier?"Place on open water next to a beach":"Blocked site or insufficient credits");return;}
   scene.ghost=-1;
  }else if(mode==Repair||mode==Salvo)ok=send({mode,0,c});
  else for(int id:selection()){
   auto* u=g.find(id);if(!u||u->side!=me())continue;
   if(enemy&&enemy->side!=me()&&mode!=Sweep){ok|=send({Attack,id,c,who});continue;}
   if(u->building()){ok|=send({Rally,id,c});continue;}
   if(u->kind==Miner&&g.map.tile[c]==Ore&&f.sight[c]){ok|=send({Harvest,id,c});continue;}
   int dest=c;
   if(selection().size()>1){
    int span=int(std::ceil(std::sqrt(selection().size())));
    int k=cell(cx(c)+n%span-span/2,cy(c)+n/span-span/2);
    if(g.pass(u->kind,k))dest=k;n++;
   }
   ok|=send({mode==Sweep?Sweep:Move,id,dest});
  }
  if(ok){scene.signal=c;scene.signalTime=clock;sound.play(470);}
  else if(explicitMode||!selection().empty())note("Order unavailable here");
  mode=-1;
 }
 void select(bool add){
  auto& set=selection();if(!add)set.clear();
  if(fabsf(x-downX)+fabsf(y-downY)<6){
   auto e=g.find(scene.pick(g,x,y));
   if(e&&e->side==me()){if(add&&set.count(e->id))set.erase(e->id);else set.insert(e->id);}
  }else for(auto &[id,e]:g.units)if(e.side==me()&&!e.building()){
   Point p=scene.cam.screen(scene.at(e));
   if(p.x>=std::min(downX,x)&&p.x<=std::max(downX,x)&&p.y>=std::min(downY,y)&&p.y<=std::max(downY,y))set.insert(id);
  }
  if(!set.empty())sound.play(870);
 }
 void key(SDL_Keycode k,SDL_Keymod mods){
  bool ctrl=mods&KMOD_CTRL;
  if(k==SDLK_F11){action(ToggleFullscreen);settings();return;}
  if(k==SDLK_ESCAPE){
   if(page==Game){
    if(mode!=-1||scene.ghost>=0||dragging)cancel();
    else switchPage(Pause);
   }else if(page==Pause)action(Resume);
   else if(page!=Menu)action(Back);
   return;
  }
  if(page==Connect){
   if(k==SDLK_BACKSPACE&&!endpoint.empty())endpoint.pop_back();
   if(k==SDLK_RETURN)action(ConnectNow);
   if(k==SDLK_a&&ctrl)endpoint.clear();
  }
  if(page==Menu&&k==SDLK_RETURN)action(Play);
  if(page==Editor&&ctrl&&k==SDLK_z)action(Undo);
  if(page==Editor&&ctrl&&k==SDLK_s)action(SaveMap);
  if(page!=Game)return;
  if(k==SDLK_F5&&!link)action(SaveGame);
  if(k==SDLK_F9&&!link)action(Continue);
  if(k==SDLK_HOME||k==SDLK_SPACE)home();
  if(k==SDLK_r)action(ShowRange);
  if(k==SDLK_a)action(OrderMode,Sweep);
  if(k==SDLK_x)action(OrderMode,Stop);
  if(k==SDLK_p)action(PauseGame);
  if(k==SDLK_TAB)action(SelectTab,(tab+1)%3);
  if(k>=SDLK_1&&k<=SDLK_9){
   int n=k-SDLK_0;
   if(ctrl){groups[n]=selection();note("Group "+to_string(n)+" assigned");}
   else{
    selection().clear();
    for(int id:groups[n])if(g.find(id))selection().insert(id);
    if(lastGroup==n&&clock-lastGroupTime<.36f&&!selection().empty()){
     auto p=scene.at(*g.find(*selection().begin()));scene.cam.x=p.x;scene.cam.y=p.y;
    }
    lastGroup=n;lastGroupTime=clock;
   }
  }
 }
 void event(SDL_Event e){
  if(e.type==SDL_QUIT){running=false;return;}
  if(e.type==SDL_WINDOWEVENT){
   if(e.window.event==SDL_WINDOWEVENT_SIZE_CHANGED)dimensions();
   if(e.window.event==SDL_WINDOWEVENT_FOCUS_LOST){cancel();if(page==Game&&!link)switchPage(Pause);}
  }
  if(e.type==SDL_KEYDOWN&&!e.key.repeat)key(e.key.keysym.sym,SDL_Keymod(e.key.keysym.mod));
  if(e.type==SDL_TEXTINPUT&&page==Connect){
   for(char ch:string(e.text.text))if(((ch>='0'&&ch<='9')||ch=='.'||ch==':')&&endpoint.size()<22)endpoint+=ch;
  }
  auto& cam=scene.cam;
  if(e.type==SDL_MOUSEMOTION){
   x=e.motion.x*ratioX;y=e.motion.y*ratioY;
   if(pan)cam.pan(-e.motion.xrel*ratioX,-e.motion.yrel*ratioY);
   if(rotate){cam.turn+=e.motion.xrel*.008f;cam.tilt=std::clamp(cam.tilt+e.motion.yrel*.006f,.39f,1.45f);}
   if(draw)applyTool();if(minidrag)minimap();
  }
  if(e.type==SDL_MOUSEWHEEL&&field()&&x<w-sidebar){
   auto pre=cam.ground(x,y);
   cam.zoom=std::clamp(cam.zoom*powf(1.16f,std::clamp(e.wheel.y,-4,4)),.22f,3.2f);
   auto post=cam.ground(x,y);cam.x+=pre.x-post.x;cam.y+=pre.y-post.y;cam.clamp();
  }
  if(e.type!=SDL_MOUSEBUTTONDOWN&&e.type!=SDL_MOUSEBUTTONUP)return;
  x=e.button.x*ratioX;y=e.button.y*ratioY;
  int b=e.button.button;
  if(e.type==SDL_MOUSEBUTTONUP){
   if(b==SDL_BUTTON_MIDDLE)pan=rotate=false;
   if(b==SDL_BUTTON_LEFT){if(dragging&&page==Game)select(SDL_GetModState()&KMOD_SHIFT);dragging=draw=minidrag=false;}
   return;
  }
  if(b==SDL_BUTTON_LEFT){
   for(auto hit:buttons)if(hit.contains(x,y)){action(hit.action,hit.param);return;}
  }
  if(!field())return;
  if(b==SDL_BUTTON_MIDDLE){rotate=(SDL_GetModState()&KMOD_CTRL);pan=!rotate;return;}
  if(b==SDL_BUTTON_RIGHT&&(scene.ghost!=-1||mode!=-1)){cancel();return;}
  if(x>=w-sidebar){
   if(page==Game&&x>w-sidebar+14&&x<w-14&&y>=64&&y<222&&b==SDL_BUTTON_LEFT){minidrag=true;minimap();}
   return;
  }
  if(page==Editor&&b==SDL_BUTTON_LEFT){draw=true;if(history.size()>=32)history.pop_front();history.push_back(draft);applyTool();return;}
  if(page!=Game)return;
  if(b==SDL_BUTTON_LEFT){
   if(mode>=0||scene.ghost>=0)order(true);
   else{dragging=true;downX=x;downY=y;}
  }else if(b==SDL_BUTTON_RIGHT)order(false);
 }
 void update(float dt){
  clock+=dt;scene.time=clock;
  if(link&&page!=Finished){
   bool before=link->started;link->poll(g);
   if(!before&&link->started){
    World loaded=std::move(g);start(std::move(loaded),Game,link->side);note("Connected  /  Destroy the opposing command");
   }
  }
  if(page==Menu||page==Connect||page==Waiting||(page==Options&&previous==Menu)){
   scene.cam.side=0;scene.cam.x=9;scene.cam.y=13.35;scene.cam.zoom=1.24;scene.cam.turn=-.52f+.145f*sinf(clock*.15f);scene.cam.tilt=.76f;
  }else scene.cam.side=sidebar;
  if(field()&&!pan&&!rotate&&!dragging&&!draw){
   auto keys=SDL_GetKeyboardState(nullptr);
   bool edge=scroll&&(SDL_GetWindowFlags(window)&SDL_WINDOW_MOUSE_FOCUS);
   int mx=(keys[SDL_SCANCODE_D]||keys[SDL_SCANCODE_RIGHT]||(edge&&x>=w-2))-(keys[SDL_SCANCODE_LEFT]||(edge&&x<=1));
   int my=(keys[SDL_SCANCODE_S]||keys[SDL_SCANCODE_DOWN]||(edge&&y>=h-2))-(keys[SDL_SCANCODE_W]||keys[SDL_SCANCODE_UP]||(edge&&y<=1));
   float rate=(370+speed*220)*(keys[SDL_SCANCODE_LSHIFT]?2.f:1.f);
   velX+=(mx*rate-velX)*std::min(1.f,dt*14);velY+=(my*rate-velY)*std::min(1.f,dt*14);
   scene.cam.pan(velX*dt,velY*dt);
   scene.cam.turn+=(keys[SDL_SCANCODE_E]-keys[SDL_SCANCODE_Q])*dt*1.53f;
  }
  if(page==Game&&!link){
   acc+=dt;
   while(acc>=1.f/Hz){g.step();acc-=1.f/Hz;}
  }
  scene.blend=link?1:acc*Hz;
  for(auto i=selection().begin();i!=selection().end();){if(!g.find(*i))i=selection().erase(i);else ++i;}
  if((page==Game||link)&&g.winner>=0&&page!=Finished)switchPage(Finished);
  if(page==Game&&clock-lastBang>.18f){
   for(auto& e:g.effects)if(!e.age&&(e.type==1||e.type==5)&&g.players[me()].sight[cell(e.x/U,e.y/U)]==2){sound.play(-1);lastBang=clock;break;}
  }
  scene.target=pointerCell();scene.hover=page==Game&&valid(scene.target)?scene.pick(g,x,y):0;
  scene.reveal=(page==Menu||page==Connect||page==Waiting||page==Editor||(page==Options&&previous==Menu));
 }
#include "hud.inc"
};


static void grab(const GameApp& a,const fs::path& file){
 auto b=SDL_CreateRGBSurfaceWithFormat(0,a.px,a.py,24,SDL_PIXELFORMAT_RGB24);
 if(!b)throw std::runtime_error(SDL_GetError());
 glReadPixels(0,0,a.px,a.py,GL_RGB,GL_UNSIGNED_BYTE,b->pixels);
 for(int y=0;y<a.py/2;y++){
  auto p=(unsigned char*)b->pixels+y*b->pitch;
  std::swap_ranges(p,p+b->pitch,(unsigned char*)b->pixels+(a.py-1-y)*b->pitch);
 }
 if(SDL_SaveBMP(b,file.u8string().c_str()))throw std::runtime_error(SDL_GetError());
 SDL_FreeSurface(b);
}
void smoke(GameApp& a){
 auto check=[](bool ok,const char* label){if(!ok)throw std::runtime_error(string("Failed UI check: ")+label);};
 auto render=[&](string name=""){
  a.update(.015);a.frame();
  if(!name.empty())grab(a,a.profile/(name+".bmp"));
  check(glGetError()==GL_NO_ERROR,"OpenGL");SDL_GL_SwapWindow(a.window);
 };
 auto button=[&](Point q,int b=SDL_BUTTON_LEFT,bool up=true){
  SDL_Event e{};e.type=SDL_MOUSEBUTTONDOWN;e.button.button=b;e.button.x=lroundf(q.x/a.ratioX);e.button.y=lroundf(q.y/a.ratioY);
  a.event(e);
  if(up){e.type=SDL_MOUSEBUTTONUP;a.event(e);}
 };
 auto hit=[&](int code,int value=0){
  for(auto u:a.buttons)if(u.action==code&&u.param==value){button({u.x+u.w/2,u.y+u.h/2});return;}
  check(false,"Missing button");
 };
 a.x=40;a.y=200;render("menu");hit(Settings);render();hit(ToggleScroll);hit(Back);render();
 check(fs::is_regular_file(a.profile/"settings.cfg"),"preferences");
 hit(Workshop);render();
 int spot=cell(23,32);hit(Paint,Forest);
 button(a.scene.cam.screen(center(spot)));check(a.draft.tile[spot]==Forest,"editor brush");hit(SaveMap);check(a.customValid,"save map");
 render("editor");hit(Back);render();hit(Play);render();check(a.page==Game&&a.g.map.tile[spot]==Forest,"custom skirmish");
 auto& g=a.g;int id=g.closest(0,Tank,0);
 auto project=[&](int i){return a.scene.cam.screen(a.scene.at(*a.g.find(i))+Point{0,0,.36});};
 button(project(id));check(a.selection().count(id),"select tank");hit(ShowRange);
 auto q=a.scene.cam.screen(center(cell(16,16)));button(q,SDL_BUTTON_RIGHT);check(g.find(id)->moveTo>=0,"ground order");
 a.x=175;a.y=160;render("battle");
 int dest=g.find(id)->moveTo;
 for(int i=0;i<135;i++)g.step();check(g.find(id)->pos()==dest,"ground arrival");
 check(g.players[0].banked>=300,"income");
 hit(SelectTab,1);render();hit(Buy,Scout);render("queue");
 check(!g.find(g.closest(0,Camp,0))->queue.empty(),"queue");
 hit(SelectTab,0);render();hit(Buy,Reactor);
 int site=-1;
 for(int i=0;i<Cells;i++){
  auto p=a.scene.cam.screen(center(i));
  if(p.x>70&&p.x<a.w-a.sidebar-60&&p.y>170&&p.y<a.h-170&&g.canBuild(0,Reactor,i)){site=i;break;}
 }
 check(valid(site),"building site");
 button(a.scene.cam.screen(center(site)));check(g.walls[site]>0,"building order");
 for(int i=0;i<112;i++)g.step();
 check(g.find(g.walls[site])->ready(),"construction");
 hit(PauseGame);render();hit(SaveGame);auto sum=g.hash();hit(QuitMatch);render();hit(Continue);
 check(a.page==Game&&a.g.hash()==sum,"restored simulation");
 a.scene.cam.turn=1.37f;a.scene.cam.zoom=1.24f;render("rotated");
 for(int i=0;i<6200&&a.g.winner<0;i++)a.g.step();
 render("results");check(a.page==Finished,"finished match");
 std::cout<<"PASS menu, settings, editor, selection, movement, income, queue, placement, save, load, outcome at tick "<<a.g.tick<<std::endl;
}
}
int main(int argc,char** argv){
 using namespace tide;
 try{
  bool test=false,bench=false;int width=1440,height=810;string profile,assets,server;
  for(int i=1;i<argc;i++){
   string k=argv[i];
   if(k=="--smoke")test=true;
   else if(k=="--benchmark")bench=true;
   else if(k=="--help"){std::cout<<"tideline [--size 1440x810] [--profile folder] [--connect IPv4:port] [--smoke | --benchmark]\n";return 0;}
   else{
    if(++i>=argc)throw std::runtime_error("Missing option value");
    string v=argv[i];
    if(k=="--profile")profile=v;
    else if(k=="--assets")assets=v;
    else if(k=="--connect")server=v;
    else if(k=="--size"){if(sscanf(v.c_str(),"%dx%d",&width,&height)!=2||width<960||height<640||width>7680||height>4320)throw std::runtime_error("Invalid size");}
    else throw std::runtime_error("Unknown option");
   }
  }
  GameApp a;
  if(test&&(profile.empty()||fs::exists(fs::u8path(profile)/"skirmish.save")))throw std::runtime_error("Run --smoke with a fresh --profile directory");
  a.init(test||bench,width,height,assets,profile);
  if(test){smoke(a);return 0;}
  if(bench){
   a.start(World(Map::coast(),0));
   for(int i=0;i<Cells&&a.g.units.size()<1000;i++)if(cy(i)>=15&&a.g.pass(Tank,i))a.g.create(cx(i)<32?0:1,i%3?Scout:Tank,i);
   a.scene.cam.zoom=.28;a.scene.cam.tilt=1.34;a.scene.cam.x=32;a.scene.cam.y=23;a.scene.cam.turn=0;
   for(auto& v:a.g.players[0].sight)v=2;
   std::vector<double> dt;
   for(int i=0;i<100;i++){
    auto t=SDL_GetPerformanceCounter();a.scene.time=i*.033f;a.scene.cam.turn=.05f*sinf(i*.04f);
    a.frame();glFinish();if(i>=10)dt.push_back(1000.*(SDL_GetPerformanceCounter()-t)/SDL_GetPerformanceFrequency());
   }
   grab(a,a.profile/"benchmark.bmp");
   std::sort(dt.begin(),dt.end());double total=0;for(auto ms:dt)total+=ms;
   std::cout<<a.g.units.size()<<" entities, "<<dt.size()*1000/total<<" FPS, p95 "<<dt[85]<<" ms\n";return 0;
  }
  if(!server.empty()){a.endpoint=server;a.action(ConnectNow);}
  auto last=SDL_GetPerformanceCounter();
  while(a.running){
   auto now=SDL_GetPerformanceCounter();float dt=std::min(.2,double(now-last)/SDL_GetPerformanceFrequency());last=now;
   try{
    SDL_Event event;while(SDL_PollEvent(&event))a.event(event);
    a.update(dt);
   }catch(std::exception& e){a.problem(e.what());}
   a.frame();SDL_GL_SwapWindow(a.window);
   double ms=1000.*(SDL_GetPerformanceCounter()-now)/SDL_GetPerformanceFrequency();
   if(ms<7)SDL_Delay(Uint32(7-ms));
  }
  a.settings();
  return 0;
 }catch(const std::exception& e){std::cerr<<"Tideline: "<<e.what()<<"\n";
#ifdef _WIN32
  if(!std::getenv("TIDELINE_CI"))SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR,"Tideline",e.what(),nullptr);
#endif
  return 1;}
}
