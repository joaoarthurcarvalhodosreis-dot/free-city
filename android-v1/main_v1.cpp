// Cidade Livre V1 (primeira versao) -- APK Android, reconstrucao fiel.
// O codigo-fonte exato da v1 (26/12/2026) nao existe mais; restaram o
// default.xex e o README do pacote cidade-livre-xbox360-rgh.zip. Este
// arquivo reconstroi o jogo a partir dessa especificacao: cidade aberta
// 12x12, carros/motos e transito, rivais, policia com estrelas, 5 armas
// (pistola, metralhadora, escopeta, granada, molotov), lojas simples de
// comida/armas com RB, civis, dinheiro no chao, HUD, minimapa, sons
// sintetizados e save. Fora, como na v1: garagem, corrida, helicoptero,
// aliados, tanque, mapa grande, interiores, campanha e online.
// Controles: layout touch estilo Xbox 360 da 1.0 (android/platform.cpp),
// mapeado para as funcoes da v1 (A pular/freio de mao, X entrar/sair,
// Y trocar arma, B agachar/buzina, LB correr, RB comprar, LT mirar/freio,
// RT atirar/acelerar, Start pausa, Back+Start sair).
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include "xex_video.h"
#include "xex_input.h"
#include "xex_audio.h"
#include "xex_runtime.h"

static const float PI = 3.14159265358979323846f;
static float clampf(float v,float a,float b){return v<a?a:(v>b?b:v);}
static int clampi(int v,int a,int b){return v<a?a:(v>b?b:v);}
static float lerpf(float a,float b,float t){return a+(b-a)*t;}
static float wrap(float a){while(a>PI)a-=2*PI;while(a<-PI)a+=2*PI;return a;}
static uint32_t g_rng=0x1616cafeu;
static uint32_t rnd_u32(){g_rng^=g_rng<<13;g_rng^=g_rng>>17;g_rng^=g_rng<<5;return g_rng;}
static float rnd_f(){return (rnd_u32()>>8)*(1.0f/16777216.0f);}
static float rnd_r(float a,float b){return a+(b-a)*rnd_f();}
static uint32_t hash2(int x,int y){uint32_t h=(uint32_t)x*374761393u+(uint32_t)y*668265263u;h=(h^(h>>13))*1274126177u;return h^(h>>16);}

// ---------------- cidade 12x12 (como na v1) ----------------
static const int GRID=12;
static const float PITCH=48.0f, BLOCK=34.0f;
static const float CITY_HALF=GRID*PITCH*0.5f; // 288
struct Building{float x,z,hw,hd,h;int r,g,b;bool park;};
static Building g_bld[GRID*GRID];
static void city_init(){
  static const int pal[][3]={{196,170,140},{170,150,130},{150,160,180},{190,140,120},
    {140,170,150},{205,190,160},{160,140,170},{180,180,190}};
  for(int gz=0;gz<GRID;gz++)for(int gx=0;gx<GRID;gx++){
    Building &b=g_bld[gz*GRID+gx];
    b.x=-CITY_HALF+PITCH*(gx+0.5f); b.z=-CITY_HALF+PITCH*(gz+0.5f);
    uint32_t h=hash2(gx*7+1,gz*13+3);
    b.park=(h%9)==0;
    b.hw=b.hd=BLOCK*0.5f-2.0f-(h%3);
    b.h=12.0f+(h%28);
    const int*c=pal[h%8]; b.r=c[0];b.g=c[1];b.b=c[2];
  }
}
static bool inside_building(float x,float z,float rad){
  for(int i=0;i<GRID*GRID;i++){const Building&b=g_bld[i]; if(b.park)continue;
    if(x>b.x-b.hw-rad&&x<b.x+b.hw+rad&&z>b.z-b.hd-rad&&z<b.z+b.hd+rad)return true;}
  return false;
}
static void collide_buildings(float&x,float&z,float rad){
  for(int i=0;i<GRID*GRID;i++){const Building&b=g_bld[i]; if(b.park)continue;
    float dx=x-b.x,dz=z-b.z,px=b.hw+rad-fabsf(dx),pz=b.hd+rad-fabsf(dz);
    if(px>0&&pz>0){ if(px<pz)x=b.x+(dx>=0?b.hw+rad:-(b.hw+rad));
                    else z=b.z+(dz>=0?b.hd+rad:-(b.hd+rad)); }}
  x=clampf(x,-CITY_HALF-30,CITY_HALF+30); z=clampf(z,-CITY_HALF-30,CITY_HALF+30);
}

// ---------------- render software 640x360 (como na v1) ----------------
static const int RW=640,RH=360;
static uint32_t g_fb[RW*RH];
static float g_zb[RW*RH];
static float cam_x=0,cam_y=8,cam_z=-10,cam_yaw=0,cam_pitch=0.25f;
static float csy,ccy,csp,ccp;
static uint32_t pack(int r,int g,int b){
  return 0xff000000u|((uint32_t)clampi(b,0,255)<<16)|((uint32_t)clampi(g,0,255)<<8)|(uint32_t)clampi(r,0,255);}
struct V3{float x,y,z;};
static V3 v3(float x,float y,float z){V3 v={x,y,z};return v;}
// mundo -> camera (z para frente)
static V3 to_cam(V3 p){
  float dx=p.x-cam_x,dy=p.y-cam_y,dz=p.z-cam_z;
  float rx=dx*ccy-dz*csy, rz=dx*csy+dz*ccy;
  float ry=dy*ccp+rz*csp, fz=-dy*csp+rz*ccp; // pitch positivo = olhar para baixo
  return v3(rx,ry,fz);
}
static void tri_cam(V3 a,V3 b,V3 c,int r,int g,int bl){
  // recorte no near plane (z>=0.3), poligono convexo
  V3 in[3]={a,b,c}, out[4]; int n=0;
  for(int i=0;i<3;i++){V3 cur=in[i],nxt=in[(i+1)%3];
    bool ci=cur.z>=0.3f, ni=nxt.z>=0.3f;
    if(ci)out[n++]=cur;
    if(ci!=ni){float t=(0.3f-cur.z)/(nxt.z-cur.z);
      out[n++]=v3(lerpf(cur.x,nxt.x,t),lerpf(cur.y,nxt.y,t),0.3f);}}
  if(n<3)return;
  float focal=RH*0.9f;
  for(int t=1;t+1<n;t++){
    V3 p[3]={out[0],out[t],out[t+1]};
    float sx[3],sy[3],iz[3];
    for(int i=0;i<3;i++){iz[i]=1.0f/p[i].z;
      sx[i]=RW*0.5f+p[i].x*focal*iz[i]; sy[i]=RH*0.5f-p[i].y*focal*iz[i];}
    float area=(sx[1]-sx[0])*(sy[2]-sy[0])-(sx[2]-sx[0])*(sy[1]-sy[0]);
    if(area<=0.01f)return; // backface (ordem CCW vista de fora)
    int x0=clampi((int)floorf(fminf(sx[0],fminf(sx[1],sx[2]))),0,RW-1);
    int x1=clampi((int)ceilf(fmaxf(sx[0],fmaxf(sx[1],sx[2]))),0,RW-1);
    int y0=clampi((int)floorf(fminf(sy[0],fminf(sy[1],sy[2]))),0,RH-1);
    int y1=clampi((int)ceilf(fmaxf(sy[0],fmaxf(sy[1],sy[2]))),0,RH-1);
    float dist=1.0f/((iz[0]+iz[1]+iz[2])/3.0f);
    float fog=clampf((dist-70.0f)/190.0f,0,0.85f);
    uint32_t col=pack((int)lerpf(r,150,fog),(int)lerpf(g,180,fog),(int)lerpf(bl,205,fog));
    for(int y=y0;y<=y1;y++)for(int x=x0;x<=x1;x++){
      float w0=((sx[1]-x)*(sy[2]-y)-(sx[2]-x)*(sy[1]-y))/area;
      float w1=((sx[2]-x)*(sy[0]-y)-(sx[0]-x)*(sy[2]-y))/area;
      float w2=1.0f-w0-w1;
      if(w0<0||w1<0||w2<0)continue;
      float z=w0*iz[0]+w1*iz[1]+w2*iz[2];
      int idx=y*RW+x;
      if(z>g_zb[idx]){g_zb[idx]=z;g_fb[idx]=col;}
    }
  }
}
static void quad(V3 a,V3 b,V3 c,V3 d,int r,int g,int bl){
  tri_cam(to_cam(a),to_cam(b),to_cam(c),r,g,bl);
  tri_cam(to_cam(a),to_cam(c),to_cam(d),r,g,bl);
}
// caixa orientada por yaw, centro na base
static void box(float cx,float cy,float cz,float hw,float hh,float hd,float yaw,
                int r,int g,int b){
  float s=sinf(yaw),c=cosf(yaw);
  V3 p[8];
  for(int i=0;i<8;i++){
    float lx=(i&1)?hw:-hw, ly=(i&2)?hh:0.0f, lz=(i&4)?hd:-hd;
    p[i]=v3(cx+lx*c+lz*s,cy+ly,cz-lx*s+lz*c);
  }
  // faces: topo, frente(+z), tras, direita(+x), esquerda
  quad(p[2],p[3],p[7],p[6],r,g,b);
  quad(p[4],p[5],p[7],p[6],(int)(r*0.82f),(int)(g*0.82f),(int)(b*0.82f));
  quad(p[1],p[0],p[2],p[3],(int)(r*0.70f),(int)(g*0.70f),(int)(b*0.70f));
  quad(p[5],p[1],p[3],p[7],(int)(r*0.90f),(int)(g*0.90f),(int)(b*0.90f));
  quad(p[0],p[4],p[6],p[2],(int)(r*0.62f),(int)(g*0.62f),(int)(b*0.62f));
}
static void rect2d(int x,int y,int w,int h,int r,int g,int b,int a=255){
  uint32_t col=pack(r,g,b);
  for(int yy=y;yy<y+h;yy++){if(yy<0||yy>=RH)continue;
    for(int xx=x;xx<x+w;xx++){if(xx<0||xx>=RW)continue;
      if(a>=255)g_fb[yy*RW+xx]=col;
      else{uint32_t d=g_fb[yy*RW+xx];
        int dr=(int)(d&255),dg=(int)((d>>8)&255),db=(int)((d>>16)&255);
        g_fb[yy*RW+xx]=pack((r*a+dr*(255-a))/255,(g*a+dg*(255-a))/255,(b*a+db*(255-a))/255);}}}
}
// fonte 3x5
static const uint8_t* glyph(char c){
  static const uint8_t A[5]={2,5,7,5,5},B[5]={6,5,6,5,6},C[5]={3,4,4,4,3},D[5]={6,5,5,5,6},
   E[5]={7,4,6,4,7},F[5]={7,4,6,4,4},G[5]={3,4,5,5,3},H[5]={5,5,7,5,5},I[5]={7,2,2,2,7},
   J[5]={1,1,1,5,2},K[5]={5,6,4,6,5},L[5]={4,4,4,4,7},M[5]={5,7,7,5,5},N[5]={5,7,7,7,5},
   O[5]={2,5,5,5,2},P[5]={6,5,6,4,4},Q[5]={2,5,5,6,3},R[5]={6,5,6,5,5},S[5]={3,4,2,1,6},
   T[5]={7,2,2,2,2},U[5]={5,5,5,5,7},V[5]={5,5,5,5,2},W[5]={5,5,7,7,5},X[5]={5,5,2,5,5},
   Y[5]={5,5,2,2,2},Z[5]={7,1,2,4,7},D0[5]={7,5,5,5,7},D1[5]={2,6,2,2,7},D2[5]={7,1,7,4,7},
   D3[5]={7,1,3,1,7},D4[5]={5,5,7,1,1},D5[5]={7,4,7,1,7},D6[5]={7,4,7,5,7},D7[5]={7,1,2,2,2},
   D8[5]={7,5,7,5,7},D9[5]={7,5,7,1,7},DA[5]={0,0,7,0,0},SL[5]={1,1,2,4,4},DT[5]={0,0,0,0,2},
   PL[5]={0,2,7,2,0},EX[5]={2,2,2,0,2},SP[5]={0,0,0,0,0};
  if(c>='a'&&c<='z')c=(char)(c-'a'+'A');
  switch(c){case 'A':return A;case 'B':return B;case 'C':return C;case 'D':return D;
   case 'E':return E;case 'F':return F;case 'G':return G;case 'H':return H;case 'I':return I;
   case 'J':return J;case 'K':return K;case 'L':return L;case 'M':return M;case 'N':return N;
   case 'O':return O;case 'P':return P;case 'Q':return Q;case 'R':return R;case 'S':return S;
   case 'T':return T;case 'U':return U;case 'V':return V;case 'W':return W;case 'X':return X;
   case 'Y':return Y;case 'Z':return Z;case '0':return D0;case '1':return D1;case '2':return D2;
   case '3':return D3;case '4':return D4;case '5':return D5;case '6':return D6;case '7':return D7;
   case '8':return D8;case '9':return D9;case '-':return DA;case '/':return SL;case '.':return DT;
   case '+':return PL;case '$':return S;case '!':return EX;default:return SP;}
}
static void text(int x,int y,const char*s,int scale,int r,int g,int b){
  for(;*s;s++,x+=4*scale){const uint8_t*gl=glyph(*s);
    for(int row=0;row<5;row++)for(int col=0;col<3;col++)
      if(gl[row]&(4>>col))rect2d(x+col*scale,y+row*scale,scale,scale,r,g,b);}
}
static int text_w(const char*s,int scale){return (int)strlen(s)*4*scale;}

// ---------------- som sintetizado ----------------
struct Snd{float freq,dur,vol,t;bool noise;};
static Snd g_snd[24]; static int g_nsnd=0;
static void beep(float f,float d,float v,bool noise=false){
  if(g_nsnd<24)g_snd[g_nsnd++]={f,d,v,0,noise};}
static void audio_fill(){
  float*fr;
  while((fr=xex_audio_next())!=nullptr){
    for(int i=0;i<XEX_AUDIO_FRAME_SAMPLES;i++){
      float s=0;
      for(int k=0;k<g_nsnd;k++){Snd&e=g_snd[k];
        if(e.t<e.dur){float env=1.0f-e.t/e.dur;
          s+=e.vol*env*(e.noise?(rnd_f()*2-1):sinf(2*PI*e.freq*e.t));}}
      s=clampf(s,-0.9f,0.9f);
      for(int ch=0;ch<XEX_AUDIO_CHANNELS;ch++)
        fr[ch*XEX_AUDIO_FRAME_SAMPLES+i]=(ch<2)?s:s*0.5f;
      for(int k=0;k<g_nsnd;k++)g_snd[k].t+=1.0f/48000.0f;
    }
    xex_audio_queue();
    int w=0; for(int k=0;k<g_nsnd;k++)if(g_snd[k].t<g_snd[k].dur)g_snd[w++]=g_snd[k];
    g_nsnd=w;
    if(g_nsnd==0){ // silencio: um frame e sai
      float*f2=xex_audio_next(); if(f2){memset(f2,0,sizeof(float)*XEX_AUDIO_FRAME_SAMPLES*XEX_AUDIO_CHANNELS);xex_audio_queue();}
      break;}
  }
}

// ---------------- entidades ----------------
struct Vehicle{float x,z,yaw,speed,hp;int r,g,b;bool moto,dead,traffic;int dir;float smoke_t;};
static const int MAXV=42; static Vehicle g_veh[MAXV]; static int g_nveh=0;
struct Ped{float x,z,yaw,hp,speed;int kind; //0 civil 1 rival 2 policia
  float shoot_t,walk_t;bool dead;int r,g,b;};
static const int MAXP=60; static Ped g_ped[MAXP]; static int g_nped=0;
struct Drop{float x,z;int money;bool on;};
static Drop g_drop[40];
struct Proj{float x,y,z,vx,vy,vz;int kind;bool on;}; //0 granada 1 molotov
static Proj g_proj[16];
struct Fire{float x,z,t;bool on;};
static Fire g_fire[24];

static float pl_x=0,pl_z=20,pl_y=0,pl_vy=0,pl_yaw=0;
static float pl_hp=100,pl_armor=0; static int pl_money=150;
static int pl_weapon=0; static int pl_ammo[5]={60,120,24,5,5};
static const char* WNAME[5]={"PISTOLA","METRALHADORA","ESCOPETA","GRANADA","MOLOTOV"};
static int g_stars=0; static float g_star_t=0,g_crime_t=0;
static int g_car=-1; static bool g_paused=false,g_title=true;
static float g_msg_t=0; static char g_msg[64]="";
static void msg(const char*s){snprintf(g_msg,sizeof g_msg,"%s",s);g_msg_t=3.0f;}
// lojas: comida (verde) e armas (roxo), compra com RB por perto
static const float SHOP_FOOD[2][2]={{-120,-72},{120,72}};
static const float SHOP_GUN[2][2]={{72,-120},{-72,120}};

static void spawn_world(){
  g_nveh=0;g_nped=0;
  static const int vc[][3]={{200,60,60},{60,90,200},{230,200,60},{80,190,90},
    {220,220,225},{40,40,48},{200,120,40},{140,70,180}};
  for(int i=0;i<MAXV;i++){
    Vehicle&v=g_veh[g_nveh++];
    v.moto=(i%5)==4; v.dead=false; v.hp=100; v.speed=0; v.smoke_t=0;
    const int*c=vc[i%8]; v.r=c[0];v.g=c[1];v.b=c[2];
    v.traffic=i<18;
    int lane=(int)(rnd_f()* (GRID+1));
    float road=-CITY_HALF+PITCH*lane;
    v.dir=(int)(rnd_f()*4);
    if(v.traffic){ // nasce numa rua
      if(v.dir%2==0){v.x=road+ (v.dir==0?3.5f:-3.5f); v.z=rnd_r(-CITY_HALF,CITY_HALF);}
      else{v.z=road+(v.dir==1?3.5f:-3.5f); v.x=rnd_r(-CITY_HALF,CITY_HALF);}
      v.yaw=v.dir*PI/2;
    }else{ // estacionado na beira da rua
      v.x=road+6.5f; v.z=rnd_r(-CITY_HALF+10,CITY_HALF-10); v.yaw=0;
      if(inside_building(v.x,v.z,2))v.x=road-6.5f;
    }
  }
  for(int i=0;i<MAXP;i++){
    Ped&p=g_ped[g_nped++];
    p.kind=i<10?1:0; p.dead=false; p.hp=60; p.shoot_t=rnd_r(0.5f,2);
    p.walk_t=rnd_r(0,6); p.yaw=rnd_r(0,2*PI); p.speed=rnd_r(1.2f,2.0f);
    do{p.x=rnd_r(-CITY_HALF,CITY_HALF);p.z=rnd_r(-CITY_HALF,CITY_HALF);}
    while(inside_building(p.x,p.z,1));
    if(p.kind==1){p.r=200;p.g=50;p.b=50;}
    else{int c=(int)(rnd_f()*5);static const int pc[][3]={{90,140,220},{220,190,90},{120,200,140},{200,130,190},{230,230,230}};
      p.r=pc[c][0];p.g=pc[c][1];p.b=pc[c][2];}
  }
  for(auto&d:g_drop)d.on=false;
  for(auto&p:g_proj)p.on=false;
  for(auto&f:g_fire)f.on=false;
}
static void drop_money(float x,float z,int m){
  for(auto&d:g_drop)if(!d.on){d.x=x;d.z=z;d.money=m;d.on=true;return;}}
static void explode(float x,float z,float radius,float dmg){
  beep(60,0.6f,0.7f,true); beep(45,0.8f,0.6f);
  float dx=pl_x-x,dz=pl_z-z,d=sqrtf(dx*dx+dz*dz);
  if(d<radius){float hurt=dmg*(1-d/radius);
    float ab=fminf(pl_armor,hurt*0.6f);pl_armor-=ab;pl_hp-=hurt-ab;}
  for(int i=0;i<g_nped;i++){Ped&p=g_ped[i];if(p.dead)continue;
    float ex=p.x-x,ez=p.z-z;if(ex*ex+ez*ez<radius*radius){p.hp-=dmg;
      if(p.hp<=0&&!p.dead){p.dead=true;drop_money(p.x,p.z,15+(int)(rnd_f()*30));}}}
  for(int i=0;i<g_nveh;i++){Vehicle&v=g_veh[i];if(v.dead)continue;
    float ex=v.x-x,ez=v.z-z;if(ex*ex+ez*ez<radius*radius)v.hp-=dmg*1.4f;}
}
static void crime(int stars){
  if(stars>g_stars)g_stars=stars;
  g_crime_t=0;
}
static void respawn(bool arrested){
  if(arrested){pl_money/=2;pl_ammo[0]=pl_ammo[1]=pl_ammo[2]=pl_ammo[3]=pl_ammo[4]=0;
    msg("PRESO! PERDEU AS ARMAS E METADE DO DINHEIRO");}
  else msg("VOCE ACORDOU NO HOSPITAL");
  pl_hp=100;pl_armor=0;g_stars=0;g_car=-1;
  pl_x=24;pl_z=CITY_HALF-24;pl_y=0;pl_vy=0;
  for(int i=0;i<g_nped;i++)if(g_ped[i].kind==2)g_ped[i].dead=true;
}
// ---------------- save ----------------
static char g_save_path[512]="";
static void save_game(){
  if(!g_save_path[0])return;
  FILE*f=fopen(g_save_path,"w"); if(!f)return;
  fprintf(f,"money %d\narmor %.0f\nweapon %d\nammo %d %d %d %d %d\npos %.1f %.1f\n",
    pl_money,pl_armor,pl_weapon,pl_ammo[0],pl_ammo[1],pl_ammo[2],pl_ammo[3],pl_ammo[4],pl_x,pl_z);
  fclose(f);
}
static void load_game(){
  const char*env=getenv("CIDADE_LIVRE_SAVE");
  if(env)snprintf(g_save_path,sizeof g_save_path,"%s",env);
  if(!g_save_path[0])return;
  FILE*f=fopen(g_save_path,"r"); if(!f)return;
  char line[128];
  while(fgets(line,sizeof line,f)){
    sscanf(line,"money %d",&pl_money);
    sscanf(line,"armor %f",&pl_armor);
    sscanf(line,"weapon %d",&pl_weapon);
    sscanf(line,"ammo %d %d %d %d %d",&pl_ammo[0],&pl_ammo[1],&pl_ammo[2],&pl_ammo[3],&pl_ammo[4]);
    sscanf(line,"pos %f %f",&pl_x,&pl_z);
  }
  fclose(f);
  pl_weapon=clampi(pl_weapon,0,4);
  if(inside_building(pl_x,pl_z,1)){pl_x=0;pl_z=20;}
}

// ---------------- logica ----------------
static uint16_t g_prev_btn=0;
static float g_shoot_t=0,g_save_t=0;
static bool pressed(const xex_pad&p,uint16_t b){return (p.buttons&b)&&!(g_prev_btn&b);}

static void player_shoot(){
  if(pl_ammo[pl_weapon]<=0){beep(1200,0.05f,0.15f);msg("SEM MUNICAO - COMPRE NA LOJA ROXA COM RB");return;}
  float fx=sinf(cam_yaw),fz=cosf(cam_yaw);
  if(pl_weapon==3||pl_weapon==4){ // granada/molotov arremessados
    pl_ammo[pl_weapon]--;
    for(auto&pr:g_proj)if(!pr.on){pr.on=true;pr.kind=pl_weapon-3;
      pr.x=pl_x+fx;pr.y=1.6f;pr.z=pl_z+fz;
      pr.vx=fx*14;pr.vz=fz*14;pr.vy=6.5f;break;}
    beep(500,0.15f,0.2f); crime(2); return;
  }
  int pellets=pl_weapon==2?6:1;
  pl_ammo[pl_weapon]--;
  beep(pl_weapon==2?150:900,pl_weapon==2?0.25f:0.08f,0.35f,true);
  crime(1);
  for(int pel=0;pel<pellets;pel++){
    float spread=pl_weapon==2?rnd_r(-0.06f,0.06f):rnd_r(-0.012f,0.012f);
    float dx=fx+spread*fz,dz=fz-spread*fx;
    float best=70; int hit_ped=-1,hit_veh=-1;
    for(int i=0;i<g_nped;i++){Ped&p=g_ped[i];if(p.dead)continue;
      float ex=p.x-pl_x,ez=p.z-pl_z,t=ex*dx+ez*dz;
      if(t<1||t>best)continue;
      float px=ex-dx*t,pz=ez-dz*t;
      if(px*px+pz*pz<0.45f){best=t;hit_ped=i;hit_veh=-1;}}
    for(int i=0;i<g_nveh;i++){Vehicle&v=g_veh[i];if(v.dead)continue;
      float ex=v.x-pl_x,ez=v.z-pl_z,t=ex*dx+ez*dz;
      if(t<1||t>best)continue;
      float px=ex-dx*t,pz=ez-dz*t,rr=v.moto?0.8f:1.6f;
      if(px*px+pz*pz<rr*rr){best=t;hit_veh=i;hit_ped=-1;}}
    if(hit_ped>=0){Ped&p=g_ped[hit_ped];
      p.hp-=pl_weapon==2?16:34;
      if(p.hp<=0&&!p.dead){p.dead=true;drop_money(p.x,p.z,15+(int)(rnd_f()*35));
        if(p.kind==2)crime(3); else if(p.kind==0)crime(2);}
      else if(p.kind==0){p.yaw=atan2f(p.x-pl_x,p.z-pl_z);p.speed=4.5f;}
    }else if(hit_veh>=0){g_veh[hit_veh].hp-=pl_weapon==2?7:12;}
  }
}
static void enemy_shoot(Ped&p,float dist){
  beep(700,0.07f,0.12f,true);
  float hit=clampf(0.55f-dist*0.008f,0.12f,0.5f);
  if(g_car>=0)hit*=0.6f;
  if(rnd_f()<hit){
    float dmg=rnd_r(4,9);
    float ab=fminf(pl_armor,dmg*0.6f);pl_armor-=ab;pl_hp-=dmg-ab;
  }
}
static void update(float dt,const xex_pad&pad){
  if(g_msg_t>0)g_msg_t-=dt;
  // camera analogo direito
  cam_yaw+=pad.rx/32768.0f*2.6f*dt;
  cam_pitch=clampf(cam_pitch-pad.ry/32768.0f*1.8f*dt,-0.15f,1.0f);
  bool aiming=pad.left_trigger>40&&g_car<0;
  if(pressed(pad,XEX_PAD_Y)){pl_weapon=(pl_weapon+1)%5;beep(800,0.05f,0.15f);}
  // entrar/sair veiculo com X
  if(pressed(pad,XEX_PAD_X)){
    if(g_car>=0){Vehicle&v=g_veh[g_car];
      pl_x=v.x+cosf(v.yaw)*2.2f;pl_z=v.z-sinf(v.yaw)*2.2f;g_car=-1;}
    else{float best=4.5f;
      for(int i=0;i<g_nveh;i++){Vehicle&v=g_veh[i];if(v.dead)continue;
        float dx=v.x-pl_x,dz=v.z-pl_z,d=sqrtf(dx*dx+dz*dz);
        if(d<best){best=d;g_car=i;}}
      if(g_car>=0){g_veh[g_car].traffic=false;beep(300,0.12f,0.2f);}}
  }
  // comprar com RB perto de loja
  if(pressed(pad,XEX_PAD_RB)&&g_car<0){
    for(auto&s:SHOP_FOOD){float dx=pl_x-s[0],dz=pl_z-s[1];
      if(dx*dx+dz*dz<36){
        if(pl_money>=20&&pl_hp<100){pl_money-=20;pl_hp=fminf(100,pl_hp+55);
          beep(1000,0.15f,0.25f);msg("REFEICAO +55 DE VIDA (-$20)");save_game();}
        else msg(pl_hp>=100?"VIDA CHEIA":"SEM DINHEIRO ($20)");
        goto bought;}}
    for(auto&s:SHOP_GUN){float dx=pl_x-s[0],dz=pl_z-s[1];
      if(dx*dx+dz*dz<36){
        if(pl_armor<50&&pl_money>=60){pl_money-=60;pl_armor=100;
          beep(1000,0.15f,0.25f);msg("COLETE CHEIO (-$60)");}
        else if(pl_money>=40){pl_money-=40;
          pl_ammo[0]+=60;pl_ammo[1]+=120;pl_ammo[2]+=24;pl_ammo[3]+=3;pl_ammo[4]+=3;
          beep(1000,0.15f,0.25f);msg("MUNICAO COMPRADA (-$40)");}
        else msg("SEM DINHEIRO");
        save_game();goto bought;}}
    bought:;
  }
  if(g_car>=0){
    Vehicle&v=g_veh[g_car];
    float thr=pad.right_trigger/255.0f, brk=pad.left_trigger/255.0f;
    v.speed+=thr*16*dt; v.speed-=brk*(v.speed>0.5f?22:8)*dt;
    v.speed-=v.speed*0.55f*dt;
    if(pad.buttons&XEX_PAD_A)v.speed-=v.speed*3.2f*dt; // freio de mao
    v.speed=clampf(v.speed,-11,v.moto?34:28);
    float steer=-pad.lx/32768.0f;
    if(fabsf(v.speed)>0.3f)
      v.yaw+=steer*dt*1.7f*clampf(fabsf(v.speed)/8,0,1)*(v.speed<0?-1:1);
    float nx=v.x+sinf(v.yaw)*v.speed*dt, nz=v.z+cosf(v.yaw)*v.speed*dt;
    if(inside_building(nx,nz,v.moto?0.7f:1.3f)){
      if(fabsf(v.speed)>9){v.hp-=fabsf(v.speed)*1.6f;beep(90,0.3f,0.5f,true);crime(1);}
      v.speed*=-0.25f;
    }else{v.x=nx;v.z=nz;}
    pl_x=v.x;pl_z=v.z;pl_yaw=v.yaw;
    if(pressed(pad,XEX_PAD_B))beep(420,0.35f,0.3f); // buzina
    // atropelar
    for(int i=0;i<g_nped;i++){Ped&p=g_ped[i];if(p.dead)continue;
      float dx=p.x-v.x,dz=p.z-v.z;
      if(dx*dx+dz*dz<2.6f&&fabsf(v.speed)>4){
        p.hp-=fabsf(v.speed)*4;
        if(p.hp<=0){p.dead=true;drop_money(p.x,p.z,15+(int)(rnd_f()*30));
          crime(p.kind==2?3:2);}}}
  }else{
    float mx=pad.lx/32768.0f,my=pad.ly/32768.0f;
    float mag=sqrtf(mx*mx+my*my);
    bool run=(pad.buttons&XEX_PAD_LB)!=0;
    bool crouch=(pad.buttons&XEX_PAD_B)!=0;
    float speed=crouch?2.0f:(run?8.5f:4.6f);
    if(aiming)speed=2.4f;
    if(mag>0.18f){
      float fx=sinf(cam_yaw),fz=cosf(cam_yaw),rx=fz,rz=-fx;
      float vx=(fx*my+rx*mx),vz=(fz*my+rz*mx);
      float vl=sqrtf(vx*vx+vz*vz);vx/=vl;vz/=vl;
      pl_x+=vx*speed*fminf(mag,1)*dt; pl_z+=vz*speed*fminf(mag,1)*dt;
      if(!aiming)pl_yaw=atan2f(vx,vz); else pl_yaw=cam_yaw;
      collide_buildings(pl_x,pl_z,0.55f);
    }else if(aiming)pl_yaw=cam_yaw;
    if(pressed(pad,XEX_PAD_A)&&pl_y<=0.01f)pl_vy=6.2f; // pular
    pl_vy-=17*dt; pl_y+=pl_vy*dt;
    if(pl_y<0){pl_y=0;pl_vy=0;}
    g_shoot_t-=dt;
    if(pad.right_trigger>60&&g_shoot_t<=0){
      player_shoot();
      g_shoot_t=pl_weapon==1?0.11f:(pl_weapon==2?0.85f:(pl_weapon>=3?0.7f:0.32f));
    }
  }
  // projeteis e fogo
  for(auto&pr:g_proj){if(!pr.on)continue;
    pr.vy-=16*dt;pr.x+=pr.vx*dt;pr.y+=pr.vy*dt;pr.z+=pr.vz*dt;
    if(pr.y<=0.1f){pr.on=false;
      if(pr.kind==0)explode(pr.x,pr.z,7,70);
      else{beep(200,0.4f,0.4f,true);
        for(auto&f:g_fire)if(!f.on){f.on=true;f.x=pr.x;f.z=pr.z;f.t=6;break;}}}}
  for(auto&f:g_fire){if(!f.on)continue;f.t-=dt;if(f.t<=0)f.on=false;
    float dx=pl_x-f.x,dz=pl_z-f.z;
    if(dx*dx+dz*dz<5&&g_car<0)pl_hp-=14*dt;
    for(int i=0;i<g_nped;i++){Ped&p=g_ped[i];if(p.dead)continue;
      float ex=p.x-f.x,ez=p.z-f.z;
      if(ex*ex+ez*ez<5){p.hp-=20*dt;if(p.hp<=0){p.dead=true;drop_money(p.x,p.z,20);}}}}
  // dinheiro no chao
  for(auto&d:g_drop){if(!d.on)continue;
    float dx=pl_x-d.x,dz=pl_z-d.z;
    if(dx*dx+dz*dz<2.2f){d.on=false;pl_money+=d.money;beep(1400,0.09f,0.2f);}}
  // transito
  for(int i=0;i<g_nveh;i++){Vehicle&v=g_veh[i];
    if(v.dead||i==g_car)continue;
    if(v.hp<=0&&!v.dead){v.dead=true;explode(v.x,v.z,8,60);continue;}
    if(v.traffic){
      float sp=9;
      float nx=v.x+sinf(v.yaw)*sp*dt,nz=v.z+cosf(v.yaw)*sp*dt;
      float dx=pl_x-v.x,dz=pl_z-v.z;
      bool blocked=dx*dx+dz*dz<30&&g_car<0;
      if(!blocked&&!inside_building(nx,nz,1.2f)){v.x=nx;v.z=nz;}
      // vira em cruzamentos
      float gx=fmodf(v.x+CITY_HALF,PITCH),gz=fmodf(v.z+CITY_HALF,PITCH);
      if((gx<1.2f||gx>PITCH-1.2f)&&(gz<1.2f||gz>PITCH-1.2f)&&rnd_f()<dt*0.8f){
        v.dir=(v.dir+((rnd_f()<0.5f)?1:3))%4;v.yaw=v.dir*PI/2;}
      if(v.x<-CITY_HALF-20)v.x=CITY_HALF+20; if(v.x>CITY_HALF+20)v.x=-CITY_HALF-20;
      if(v.z<-CITY_HALF-20)v.z=CITY_HALF+20; if(v.z>CITY_HALF+20)v.z=-CITY_HALF-20;
    }
  }
  if(g_car>=0&&g_veh[g_car].hp<=0){Vehicle&v=g_veh[g_car];
    explode(v.x,v.z,8,55);v.dead=true;g_car=-1;pl_hp-=25;}
  // policia nasce conforme estrelas
  g_crime_t+=dt; g_star_t+=dt;
  if(g_stars>0&&g_crime_t>28){g_stars--;g_crime_t=0;
    if(g_stars==0)msg("VOCE DESPISTOU A POLICIA");}
  int cops=0; for(int i=0;i<g_nped;i++)if(g_ped[i].kind==2&&!g_ped[i].dead)cops++;
  if(g_stars>0&&cops<g_stars+1){
    for(int i=0;i<g_nped;i++){Ped&p=g_ped[i];
      if(p.dead){p.kind=2;p.dead=false;p.hp=80;p.r=50;p.g=80;p.b=210;
        float a=rnd_r(0,2*PI);
        p.x=clampf(pl_x+sinf(a)*55,-CITY_HALF,CITY_HALF);
        p.z=clampf(pl_z+cosf(a)*55,-CITY_HALF,CITY_HALF);
        if(inside_building(p.x,p.z,1)){p.x=pl_x+40;p.z=pl_z;}
        break;}}
  }
  // pedestres / rivais / policia
  for(int i=0;i<g_nped;i++){Ped&p=g_ped[i];if(p.dead)continue;
    float dx=pl_x-p.x,dz=pl_z-p.z,dist=sqrtf(dx*dx+dz*dz);
    p.walk_t+=dt*6;
    if(p.kind==0){
      p.x+=sinf(p.yaw)*p.speed*dt;p.z+=cosf(p.yaw)*p.speed*dt;
      if(inside_building(p.x,p.z,0.6f)||rnd_f()<dt*0.15f)p.yaw=rnd_r(0,2*PI);
      collide_buildings(p.x,p.z,0.6f);
      if(p.speed>2.2f)p.speed-=dt;
    }else{
      float want=p.kind==1?16.0f:(g_stars>=2?15.0f:1.2f);
      if(dist>want){p.yaw=atan2f(dx,dz);
        p.x+=sinf(p.yaw)*3.6f*dt;p.z+=cosf(p.yaw)*3.6f*dt;
        collide_buildings(p.x,p.z,0.6f);}
      else if(dist<7&&p.kind==1){p.yaw=atan2f(-dx,-dz);
        p.x+=sinf(p.yaw)*2.4f*dt;p.z+=cosf(p.yaw)*2.4f*dt;}
      p.shoot_t-=dt;
      bool hostile=p.kind==1||g_stars>=2;
      if(hostile&&dist<42&&p.shoot_t<=0){
        p.shoot_t=rnd_r(0.7f,1.6f);enemy_shoot(p,dist);}
      if(p.kind==2&&g_stars>0&&g_stars<2&&dist<1.6f&&g_car<0){respawn(true);return;}
    }
    // renasce longe se morreu ha muito / mantem populacao
    if(dist>260){p.x=clampf(pl_x+rnd_r(-120,120),-CITY_HALF,CITY_HALF);
      p.z=clampf(pl_z+rnd_r(-120,120),-CITY_HALF,CITY_HALF);
      if(inside_building(p.x,p.z,1)){p.x=0;p.z=0;}}
  }
  for(int i=0;i<g_nped;i++){Ped&p=g_ped[i];
    if(p.dead&&rnd_f()<dt*0.05f){p.dead=false;p.hp=60;
      if(p.kind==2){p.kind=0;p.r=90;p.g=140;p.b=220;}
      p.x=rnd_r(-CITY_HALF,CITY_HALF);p.z=rnd_r(-CITY_HALF,CITY_HALF);
      if(inside_building(p.x,p.z,1)){p.x=24;p.z=24;}}}
  if(pl_hp<=0){respawn(false);save_game();}
  g_save_t+=dt;
  if(g_save_t>25){g_save_t=0;save_game();}
}

// ---------------- desenho ----------------
static void person(float x,float y,float z,float yaw,int r,int g,int b,float walk,bool crouch){
  float sw=sinf(walk)*0.22f;
  float s=sinf(yaw),c=cosf(yaw);
  float hip=crouch?0.55f:0.85f;
  box(x+c*0.16f,y,z-s*0.16f,0.11f,hip,0.11f,yaw,45,45,60);
  box(x-c*0.16f,y,z+s*0.16f,0.11f,hip,0.11f,yaw,45,45,60);
  (void)sw;
  box(x,y+hip,z,0.30f,crouch?0.5f:0.62f,0.17f,yaw,r,g,b);
  box(x,y+hip+(crouch?0.5f:0.62f),z,0.17f,0.34f,0.17f,yaw,232,190,150);
  box(x+c*0.42f,y+hip+0.05f,z-s*0.42f,0.09f,0.55f,0.09f,yaw,r,g,b);
  box(x-c*0.42f,y+hip+0.05f,z+s*0.42f,0.09f,0.55f,0.09f,yaw,r,g,b);
}
static void draw_world(bool aiming){
  csy=sinf(cam_yaw);ccy=cosf(cam_yaw);csp=sinf(cam_pitch);ccp=cosf(cam_pitch);
  // ceu
  for(int y=0;y<RH;y++){float t=y/(float)RH;
    uint32_t col=pack((int)lerpf(90,170,t),(int)lerpf(150,205,t),(int)lerpf(220,235,t));
    for(int x=0;x<RW;x++){g_fb[y*RW+x]=col;g_zb[y*RW+x]=0;}}
  float fx=sinf(cam_yaw),fz=cosf(cam_yaw);
  // agua + areia + chao da cidade
  quad(v3(-900,0,900),v3(900,0,900),v3(900,0,-900),v3(-900,0,-900),40,110,190);
  float S=CITY_HALF+26;
  quad(v3(-S,0.02f,S),v3(S,0.02f,S),v3(S,0.02f,-S),v3(-S,0.02f,-S),225,205,160);
  quad(v3(-CITY_HALF-7,0.05f,CITY_HALF+7),v3(CITY_HALF+7,0.05f,CITY_HALF+7),
       v3(CITY_HALF+7,0.05f,-CITY_HALF-7),v3(-CITY_HALF-7,0.05f,-CITY_HALF-7),70,72,78);
  // calcadas dos quarteiroes
  for(int gz=0;gz<GRID;gz++)for(int gx=0;gx<GRID;gx++){
    float cx=-CITY_HALF+PITCH*(gx+0.5f),cz=-CITY_HALF+PITCH*(gz+0.5f);
    float dx=cx-cam_x,dz=cz-cam_z;
    if(dx*dx+dz*dz>240*240)continue;
    float h=BLOCK*0.5f+1.5f;
    quad(v3(cx-h,0.08f,cz+h),v3(cx+h,0.08f,cz+h),v3(cx+h,0.08f,cz-h),v3(cx-h,0.08f,cz-h),
         150,150,155);
  }
  // predios e parques
  for(int i=0;i<GRID*GRID;i++){const Building&b=g_bld[i];
    float dx=b.x-cam_x,dz=b.z-cam_z;
    if(dx*dx+dz*dz>260*260)continue;
    if(b.park){
      float h=BLOCK*0.5f;
      quad(v3(b.x-h,0.12f,b.z+h),v3(b.x+h,0.12f,b.z+h),v3(b.x+h,0.12f,b.z-h),v3(b.x-h,0.12f,b.z-h),
           80,165,85);
      uint32_t hh=hash2(i,7);
      for(int t=0;t<6;t++){
        float tx=b.x-12+(hh>>(t*4))%24, tz=b.z-12+(hh>>(t*3+2))%24;
        box(tx,0,tz,0.25f,2.2f,0.25f,0,110,80,50);
        box(tx,2.2f,tz,1.5f,2.4f,1.5f,0,50,140,60);
      }
    }else{
      box(b.x,0,b.z,b.hw,b.h,b.hd,0,b.r,b.g,b.b);
      // janelas na face voltada para a camera
      if(dx*dx+dz*dz<150*150){
        int floors=(int)(b.h/4);
        for(int fl=0;fl<floors;fl++)for(int wn=0;wn<5;wn++){
          if((hash2(i*31+wn,fl*7)&3)==0)continue;
          float wy=2.2f+fl*4, off=-b.hw+3+wn*(b.hw*2-6)/4;
          float wx,wz,ww=0.8f;
          if(fabsf(dx)>fabsf(dz)){wx=b.x+(dx>0?b.hw+0.12f:-b.hw-0.12f);wz=b.z+off;
            box(wx,wy,wz,0.10f,1.3f,ww,0,255,230,130);}
          else{wz=b.z+(dz>0?b.hd+0.12f:-b.hd-0.12f);wx=b.x+off;
            box(wx,wy,wz,ww,1.3f,0.10f,0,255,230,130);}
        }
      }
    }
  }
  // lojas (marcadores)
  for(auto&s:SHOP_FOOD)box(s[0],0,s[1],2.2f,3.4f,2.2f,0,60,200,90);
  for(auto&s:SHOP_GUN)box(s[0],0,s[1],2.2f,3.4f,2.2f,0,165,80,220);
  // veiculos
  for(int i=0;i<g_nveh;i++){Vehicle&v=g_veh[i];
    float dx=v.x-cam_x,dz=v.z-cam_z;
    if(dx*dx+dz*dz>220*220)continue;
    int r=v.dead?35:v.r,g=v.dead?32:v.g,b=v.dead?30:v.b;
    if(v.moto){
      box(v.x,0.35f,v.z,0.22f,0.55f,1.05f,v.yaw,r,g,b);
      box(v.x,0.15f,v.z,0.12f,0.35f,1.25f,v.yaw,25,25,28);
    }else{
      box(v.x,0.35f,v.z,0.95f,0.62f,2.15f,v.yaw,r,g,b);
      float s=sinf(v.yaw),c=cosf(v.yaw);
      box(v.x-s*0.15f,0.97f,v.z-c*0.15f,0.82f,0.55f,1.05f,v.yaw,
          (int)(r*0.55f+40),(int)(g*0.55f+55),(int)(b*0.55f+70));
      for(int w=0;w<4;w++){
        float lx=(w&1)?0.95f:-0.95f,lz=(w&2)?1.35f:-1.35f;
        box(v.x+lx*c+lz*s,0,v.z-lx*s+lz*c,0.22f,0.62f,0.22f,v.yaw,22,22,25);}
      if(v.hp<45&&!v.dead)box(v.x+s*1.8f,1.3f,v.z+c*1.8f,0.5f,0.8f,0.5f,v.yaw,90,90,95);
      if(v.hp<20&&!v.dead)box(v.x+s*1.8f,1.0f,v.z+c*1.8f,0.42f,0.9f,0.42f,v.yaw,240,120,30);
    }
  }
  // pessoas
  for(int i=0;i<g_nped;i++){Ped&p=g_ped[i];if(p.dead)continue;
    float dx=p.x-cam_x,dz=p.z-cam_z;
    if(dx*dx+dz*dz>180*180)continue;
    person(p.x,0,p.z,p.yaw,p.r,p.g,p.b,p.walk_t,false);
    if(p.kind>0){float s=sinf(p.yaw),c=cosf(p.yaw);
      box(p.x+s*0.45f,1.05f,p.z+c*0.45f,0.07f,0.12f,0.4f,p.yaw,30,30,34);}
  }
  if(g_car<0)person(pl_x,pl_y,pl_z,pl_yaw,240,140,40,0,false);
  for(auto&d:g_drop)if(d.on)box(d.x,0.25f,d.z,0.35f,0.12f,0.22f,0,90,220,110);
  for(auto&pr:g_proj)if(pr.on)box(pr.x,pr.y,pr.z,0.16f,0.3f,0.16f,0,
    pr.kind?240:70,pr.kind?130:90,pr.kind?40:60);
  for(auto&f:g_fire)if(f.on){
    box(f.x,0,f.z,1.7f,1.1f,1.7f,0,240,110,25);
    box(f.x,0.4f,f.z,1.0f,1.3f,1.0f,0.6f,255,190,60);}
  (void)fx;(void)fz;(void)aiming;
}
static void draw_hud(bool aiming){
  // vida/colete/dinheiro
  rect2d(10,10,154,12,20,20,26,170);
  rect2d(12,12,(int)(150*clampf(pl_hp,0,100)/100),8,220,60,60);
  if(pl_armor>0){rect2d(10,25,154,9,20,20,26,170);
    rect2d(12,27,(int)(150*clampf(pl_armor,0,100)/100),5,90,170,240);}
  char buf[64];
  snprintf(buf,sizeof buf,"$%d",pl_money);
  text(12,40,buf,3,120,235,130);
  // estrelas
  for(int i=0;i<g_stars;i++)text(RW-24-i*22,12,"*",4,255,215,60);
  // arma
  snprintf(buf,sizeof buf,"%s %d",WNAME[pl_weapon],pl_ammo[pl_weapon]);
  text(RW-12-text_w(buf,2),RH-22,buf,2,255,255,255);
  text(12,RH-22,"CIDADE LIVRE V1",2,255,255,255);
  // mira
  if(g_car<0&&(aiming||true)){
    rect2d(RW/2-1,RH/2-9,2,6,255,255,255);rect2d(RW/2-1,RH/2+4,2,6,255,255,255);
    rect2d(RW/2-9,RH/2-1,6,2,255,255,255);rect2d(RW/2+4,RH/2-1,6,2,255,255,255);
  }
  // minimapa
  int mm=104,mx=RW-mm-12,my=34;
  rect2d(mx-3,my-3,mm+6,mm+6,15,15,20,190);
  rect2d(mx,my,mm,mm,52,58,64,220);
  auto mapxy=[&](float wx,float wz,int&ox,int&oy){
    ox=mx+(int)((wx+CITY_HALF)/(2*CITY_HALF)*mm);
    oy=my+(int)((wz+CITY_HALF)/(2*CITY_HALF)*mm);};
  for(auto&s:SHOP_FOOD){int ox,oy;mapxy(s[0],s[1],ox,oy);rect2d(ox-2,oy-2,5,5,60,220,100);}
  for(auto&s:SHOP_GUN){int ox,oy;mapxy(s[0],s[1],ox,oy);rect2d(ox-2,oy-2,5,5,190,100,240);}
  for(int i=0;i<g_nped;i++){Ped&p=g_ped[i];if(p.dead||p.kind==0)continue;
    int ox,oy;mapxy(p.x,p.z,ox,oy);
    if(p.kind==1)rect2d(ox-2,oy-2,4,4,240,60,60);
    else rect2d(ox-2,oy-2,4,4,80,130,255);}
  {int ox,oy;mapxy(pl_x,pl_z,ox,oy);rect2d(ox-3,oy-3,6,6,255,255,255);}
  if(g_msg_t>0){
    int w=text_w(g_msg,2)+16;
    rect2d(RW/2-w/2,54,w,22,10,10,16,190);
    text(RW/2-text_w(g_msg,2)/2,60,g_msg,2,255,240,180);
  }
}
static void draw_controls(){
  rect2d(70,34,RW-140,RH-68,12,14,24,225);
  const char*t="CIDADE LIVRE";
  text(RW/2-text_w(t,6)/2,52,t,6,255,215,80);
  const char*s="PRIMEIRA VERSAO V1";
  text(RW/2-text_w(s,3)/2,92,s,3,180,220,255);
  static const char*lines[]={
    "ANALOGICO ESQ  MOVER / VIRAR",
    "ANALOGICO DIR  CAMERA",
    "A PULAR / FREIO DE MAO   X ENTRAR E SAIR",
    "Y TROCAR DE ARMA         B AGACHAR / BUZINA",
    "LB CORRER                RB COMPRAR NA LOJA",
    "LT MIRAR / FREIO         RT ATIRAR / ACELERAR",
    "START PAUSA              BACK+START SAIR",
    "",
    "LOJA VERDE COMIDA  LOJA ROXA ARMAS E COLETE",
    "APERTE UM BOTAO PARA JOGAR"};
  for(int i=0;i<10;i++)text(RW/2-text_w(lines[i],2)/2,128+i*19,lines[i],2,240,240,240);
}
int main(int argc,char**argv){
  (void)argc;(void)argv;
  city_init(); spawn_world(); load_game();
  xex_video_init(); xex_audio_open();
  uint64_t last=xex_timebase();
  bool running=true;
  while(running){
    uint64_t now=xex_timebase();
    float dt=(float)(now-last)/(float)xex_timebase_freq();
    last=now; dt=clampf(dt,0.001f,0.05f);
    xex_pad pad{}; xex_input_get(0,&pad);
    if((pad.buttons&XEX_PAD_BACK)&&(pad.buttons&XEX_PAD_START)){save_game();break;}
    if(g_title){
      if(pad.buttons&(XEX_PAD_A|XEX_PAD_B|XEX_PAD_X|XEX_PAD_Y|XEX_PAD_START))
        g_title=false;
    }else if(pressed(pad,XEX_PAD_START)){
      g_paused=!g_paused;
    }else if(!g_paused){
      update(dt,pad);
    }
    bool aiming=pad.left_trigger>40&&g_car<0;
    float dist=aiming?4.2f:(g_car>=0?10.5f:7.5f);
    float height=aiming?2.0f:(g_car>=0?4.6f:3.4f);
    cam_x=pl_x-sinf(cam_yaw)*dist*cosf(cam_pitch);
    cam_z=pl_z-cosf(cam_yaw)*dist*cosf(cam_pitch);
    cam_y=height+dist*sinf(cam_pitch)+pl_y;
    if(cam_y<0.7f)cam_y=0.7f;
    draw_world(aiming);
    draw_hud(aiming);
    if(g_title||g_paused)draw_controls();
    // blit 640x360 -> janela (nearest, mantendo aspecto)
    xex_frame fr=xex_video_begin();
    if(fr.pixels&&fr.window_width>0){
      int W=fr.window_width,H=fr.window_height;
      float scale=fminf(W/(float)RW,H/(float)RH);
      int dw=(int)(RW*scale),dh=(int)(RH*scale);
      int ox=(W-dw)/2,oy=(H-dh)/2;
      for(int y=0;y<H;y++){
        uint32_t*row=fr.pixels+(size_t)y*fr.pitch;
        int sy=(y-oy)*RH/dh;
        for(int x=0;x<W;x++){
          int sx=(x-ox)*RW/dw;
          row[x]=(sx>=0&&sx<RW&&sy>=0&&sy<RH)?g_fb[sy*RW+sx]:pack(8,10,16);
        }
      }
    }
    xex_video_present();
    audio_fill();
    g_prev_btn=pad.buttons;
  }
  save_game();
  xex_audio_close(); xex_video_shutdown();
  return 0;
}
