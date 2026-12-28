#define main title_main
#include "../src/main.cpp"
#undef main
#include <chrono>
#include <vector>
static double bench(int ww,int wh,int tier,int iters){
 set_tier(tier);
 for(int y=0;y<g_rh;y++)for(int x=0;x<g_rw;x++)g_fb[y*FB_STRIDE+x]=hash2(x*3,y*7)&0xFFFFFFu;
 std::vector<uint32_t> px((size_t)ww*(wh+32),0);
 xex_frame f; f.pixels=px.data(); f.pitch=ww; f.window_x=0; f.window_y=0; f.window_width=ww; f.window_height=wh;
 blit_to_window(f);
 auto t0=std::chrono::steady_clock::now();
 for(int i=0;i<iters;i++) blit_to_window(f);
 auto t1=std::chrono::steady_clock::now();
 double ms=std::chrono::duration<double,std::milli>(t1-t0).count()/iters;
 printf("BENCH %dx%d tier=%d %dx%d %.3f ms/frame\n",ww,wh,tier,g_rw,g_rh,ms);
 return ms;
}
int main(){
 bench(1920,1080,1,200);
 bench(1280,720,1,300);
 bench(640,480,1,1000);
 bench(1920,1080,3,200);
 return 0;
}
