#define main title_main
#include "../src/main.cpp"
#undef main
#include <chrono>
#include <vector>
int main(){
 g_output_sel=2; g_tier_cap=TIER_1280; set_tier(TIER_1280);
 for(int y=0;y<g_rh;y++)for(int x=0;x<g_rw;x++)g_fb[y*FB_STRIDE+x]=hash2(x*3,y*7)&0xFFFFFFu;
 std::vector<uint32_t> px((size_t)1280*752,0);
 xex_frame f; f.pixels=px.data(); f.pitch=1280; f.window_x=0; f.window_y=0; f.window_width=1280; f.window_height=720;
 blit_to_window(f);
 auto t0=std::chrono::steady_clock::now();
 for(int i=0;i<300;i++) blit_to_window(f);
 auto t1=std::chrono::steady_clock::now();
 printf("BENCH direct720 %.3f ms/frame sum=%08x\n",std::chrono::duration<double,std::milli>(t1-t0).count()/300,px[12345]);
 // verify against tiled index
 int bad=0; static uint8_t lut[256]; for(int i=0;i<256;i++){int v=128+((i-128)*53)/50;lut[i]=v<0?0:v>255?255:v;}
 for(int y=0;y<720;y+=37)for(int x=0;x<1280;x+=41){uint32_t src=g_fb[y*FB_STRIDE+x];uint32_t want=xex_video_rgb(lut[(src>>16)&255],lut[(src>>8)&255],lut[src&255]); if(px[xex_video_tiled_index(x,y,1280)]!=want)bad++;}
 printf("VERIFY bad=%d\n",bad); return bad!=0;
}
