#include "acme/_start.h"
#include "berg/_.h"
#include "impact.h"
#include "acme/platform/system.h"
#include "acme/filesystem/filesystem/file_context.h"
#include "acme/user/user/mouse.h"
#include "acme/constant/user_message.h"
#include "aura/message/user.h"
#include "aura/graphics/draw2d/graphics.h"
#include "aura/graphics/draw2d/graphics_pointer.h"
#include "aura/graphics/draw2d/graphics_lease.h"
#include "aura/graphics/draw2d/draw2d.h"
#include "aura/graphics/draw2d/brush.h"
#include "aura/graphics/write_text/write_text.h"
#include "aura/graphics/write_text/font.h"
#include "aura/graphics/image/image.h"
#include "aura/graphics/image/image_pixmap_lease.h"
#include "aura/graphics/image/encoding_options.h"
#include "aura/graphics/image/context.h"
#include <chrono>
#include <cmath>
#include <cstdio>

namespace frame_inspector
{
   constexpr double radian = 0.017453292519943295;
   constexpr int whiteInk=0xeaf2fb, dimInk=0x94a7bd, ice=0x68e6fa, orangeInk=0xff8653, mintInk=0x8ce7b0;
   constexpr const char * labels[] = {"Dial body","Scale","Needle","Aperture","Hub"};
   constexpr const char * ops[] = {"fill_ellipse","fill_polygon","fill_polygon","fill_polygon","fill_ellipse"};
   constexpr int swatches[]={0x748cae, ice, orangeInk, 0xb098fa, 0xb5c5dc};
   inline ::color::color ink(int value,int opacity=255)
   {
      return argb(opacity,(value>>16)&255,(value>>8)&255,value&255);
   }

   double stamp()
   {
      return std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count();
   }
   double ramp(double n) { return n<0?0:n>1?1:n; }
   int tint(int a,int b,double r)
   {
      int c=0;
      for(int shift=0;shift<=16;shift+=8){
         const int u=(a>>shift)&255, v=(b>>shift)&255;
         c|=int(u+(v-u)*r+0.5)<<shift;
      }
      return c;
   }

   view::view() : started(stamp())
   {
      m_bDefaultClickHandling=true;
   }

   int view::layer(int index) const
   {
      if(repaired && (index==2 || index==3))return 5-index;
      return index;
   }

   void view::install_message_routing(::channel * sender)
   {
      ::user::impact::install_message_routing(sender);
      USER_MESSAGE_LINK(::user::e_message_create, sender, this, &view::on_create);
   }

   void view::on_create(::message::message * message)
   {
      message->previous();
      if(message->m_bRet)return;
      set_timer(e_timer_redraw, 20_ms, [this](::timer *){
         if(running || stamp()-transition<0.94 || (savedUntil>0 && stamp()>savedUntil)){
            if(stamp()>savedUntil)savedUntil=0;
            set_need_redraw();
            post_redraw();
         }
      });
   }

   void view::on_destroy()
   {
      kill_timer(e_timer_redraw);
      ::user::impact::on_destroy();
   }

   void view::animateDepth(bool open)
   {
      fromDepth=depth;
      transition=stamp();
      separated=open;
   }

   void view::freeze()
   {
      if(running){
         running=false;
         selected=hand;
         sampledAt=stamp()-started;
         sampleRequested=true;
      }
   }

   bool view::on_click(::item *,::user::mouse * mouse)
   {
      if(!mouse || factor<=0)return false;
      auto pt=mouse->m_pointHost;
      host_to_client()(pt);
      double x=(pt.x-offsetX)/factor, y=(pt.y-offsetY)/factor;
      if(x<0 || y<0 || x>1280 || y>720)return false;
      savedUntil=0;
      if(y>=17 && y<=61 && x>=1089 && x<=1251){
         freeze();
         exportRequested=true;
      }else if((x>=948 && x<=1075 && y>=17 && y<=61) || (std::hypot(x-433,y-376)<251)){
         if(running)freeze();
         else{
            running=true;
            step=paintCount;
            started=stamp()-sampledAt;
            observedOK=false;
            animateDepth(false);
         }
      }else if(x<=839 && y>=92 && y<=131 && x>=644){
         freeze(); step=paintCount;
         animateDepth(!separated);
      }else if(x>=888 && x<=1260 && y>=171 && y<446){
         freeze();
         int idx=int((y-171)/55);
         step=idx+1;
         selected=layer(idx);
      }else if(x>=899 && x<=1249 && y>=596 && y<=645){
         freeze();
         step=paintCount;
         selected=hand;
         repaired=!repaired;
         sampleRequested=true;
         animateDepth(false);
      }else return false;
      set_need_redraw();post_redraw();
      return true;
   }

   void view::chooseSurface(::draw2d::graphics * g, double w,double h)
   {
      surface=g;
      factor=w/1280<h/720?w/1280:h/720;
      offsetX=(w-1280*factor)/2;
      offsetY=(h-720*factor)/2;
      if(typeScale!=factor){
         for(auto & row:typefaces)for(auto & face:row)face.release();
         typeScale=factor;
      }
      if(!brushInk)brushInk=createø<::draw2d::brush>();
      g->set_smooth_mode(::draw2d::e_smooth_mode_high);
      g->set_alpha_mode(::draw2d::e_alpha_mode_blend);
   }

   ::f64_point view::spot(double x,double y) const
   {
      return {offsetX+x*factor,offsetY+y*factor};
   }

   ::f64_rectangle view::frame(double x,double y,double w,double h) const
   {
      return {offsetX+x*factor,offsetY+y*factor,offsetX+(x+w)*factor,offsetY+(y+h)*factor};
   }

   void view::swatch(int c,int alpha)
   {
      brushInk->create_solid(ink(c,alpha));
      surface->set(brushInk);
   }

   void view::box(double x,double y,double w,double h,int c,double rounding,int alpha)
   {
      if(rounding>0)surface->fill_round_rectangle(frame(x,y,w,h),ink(c,alpha),rounding*factor);
      else surface->fill_rectangle(frame(x,y,w,h),ink(c,alpha));
   }

   void view::oval(double x,double y,double rx,double ry,int c,int opacity)
   {
      swatch(c,opacity);
      surface->fill_ellipse(frame(x-rx,y-ry,rx*2,ry*2));
   }

   void view::word(const char * text,double x,double y,double w,double h,int size,int c,int family,::enum_align align)
   {
      auto & face=typefaces[size][family];
      if(!face){
         face=system()->draw2d()->write_text()->create_font();
         face->create_font(family==2?"Consolas":"Segoe UI",pixel_unit(size*factor),family==1?e_font_weight_semibold:e_font_weight_normal);
      }
      surface->set(face);
      surface->set_text_rendering_hint(::write_text::e_rendering_anti_alias_grid_fit);
      swatch(c);
      surface->draw_text(text,frame(x,y,w,h),align);
   }

   void view::polygon(::f64_point * verts,int count,int c,int alpha)
   {
      swatch(c,alpha);
      surface->fill_polygon(verts,count);
   }

   void view::segment(double x1,double y1,double x2,double y2,double w,int c,int alpha)
   {
      double length=std::hypot(x2-x1,y2-y1);
      if(length<0.01)return;
      double dx=(y2-y1)*w/length/2,dy=(x1-x2)*w/length/2;
      ::f64_point p[]={spot(x1+dx,y1+dy),spot(x2+dx,y2+dy),spot(x2-dx,y2-dy),spot(x1-dx,y1-dy)};
      polygon(p,4,c,alpha);
   }

   ::f64_point view::polar(double degrees,double rr,double extra) const
   {
      const double angle=degrees*radian;
      return spot(dialX+std::cos(angle)*rr*zoom,dialY+std::sin(angle)*rr*zoom*squash+extra);
   }

   void view::band(double lo,double hi,double inner,double outer,int c,int alpha)
   {
      ::f64_point v[404];
      int n=int((hi-lo)/1.85)+2;
      if(n>200)n=200;
      for(int i=0;i<=n;++i){
         double a=lo+(hi-lo)*i/n;
         v[i]=polar(a,outer);v[2*n+1-i]=polar(a,inner);
      }
      polygon(v,(n+1)*2,c,alpha);
   }

   void view::disc(double r,int c,int opacity,double shift)
   {
      oval(dialX,dialY+shift,zoom*r,zoom*squash*r,c,opacity);
   }

   void view::letters(const char * t,double x,double y,int size,int c,int font)
   {
      word(t,x-91,y-21,182,42,size,c,font,e_align_center);
   }

   // The gauge maps 0..100 onto a 260-degree sweep. The extra ring on layer 4
   // deliberately obscures part of the hand when it is drawn last.
   void view::paintLayer(int id,int index,double spread)
   {
      zoom=1.0-0.15*spread;
      squash=1.0-0.55*spread;
      dialX=433+spread*(index-2)*47;
      dialY=376-spread*(index-2)*76;
      double needleAngle=-220+dialValue*2.60;
      if(spread>.025){
         int alpha=int(90*spread);
         band(-180,180,232,233.5,swatches[id],alpha);
         if(id!=plate)disc(232,swatches[id],int(10*spread));
      }
      if(id==plate){
         for(int i=12;i>0;--i)disc(239+i*2,0x020509,19,14+i);
         disc(241,0x101621,255,6);
         disc(241,0x465364);disc(240,0x192531);
         band(-162,-31,239,240.2,0x99bdc7);
         disc(235,0x091019);disc(231,0x4e6375);disc(230,0x111e2a);
         disc(225,0x050b14);
         for(int p=0;p<28;++p)disc(223-p*6,tint(0x0e1721,0x1b2b3b,p/27.0));
         band(-220,40,182,183,0x374454);
         band(-220,40,136,137,0x314454);
         for(int k=0;k<4;k++){
            double q=(45+k*90)*radian, x=dialX+zoom*232*std::cos(q), y=dialY+zoom*squash*232*std::sin(q);
            oval(x,y,3.8,3.8*squash,0x070d17);
            segment(x-2,y-1,x+2,y+1,1,0x566579);
         }
         if(spread<0.45){
            for(int k=0;k<5;k++)band(52+k*16,64+k*16,213,214.5,0x526673);
            letters("P O W E R",dialX,dialY+167,13,0x8da8b6,1);
         }
      }else if(id==scaleMarks){
         for(int i=0;i<=100;i++){
            const double a=-220+i*2.6;
            const int hue=i<62?tint(0x247ef6,0x56f9e0,i/62.0):tint(0x56f9e0,0xd4f981,(i-62)/38.0);
            bool lit=i<=dialValue;
            if(lit){
               band(a-1.31,a+1.31,184,218,hue,15);
               band(a-1.3,a+1.3,190,215,hue,30);
            }
            band(a-0.92,a+0.92,195,211,lit?hue:0x334352);
            band(a-0.23,a+0.23,i%10==0?170:i%5==0?176:181,189,i%10==0?whiteInk:0x7a97ad);
            if(i%10==0 && spread<0.72){
               char text[12];std::snprintf(text,sizeof(text),"%d",i);
               letters(text,dialX+zoom*153*std::cos(a*radian),dialY+squash*zoom*153*std::sin(a*radian),17,0xc6d8df);
            }
         }
         band(-220,needleAngle,216,217.6,0x5be5f0);
      }else if(id==hand){
         double a=needleAngle*radian;
         auto needlePoint=[&](double r,double side,double offset=0.0) {
            return spot(dialX+zoom*(r*std::cos(a)-side*std::sin(a)),dialY+offset+zoom*squash*(r*std::sin(a)+side*std::cos(a)));
         };
         for(int k=6;k>=0;--k){
            ::f64_point halo[]={needlePoint(-32,-8-k),needlePoint(194,-1-k*2),needlePoint(194,1+k*2),needlePoint(-32,8+k)};
            polygon(halo,4,0xff6032,10+3*(6-k));
         }
         ::f64_point body[]={needlePoint(-37,-7),needlePoint(188,-2.8),needlePoint(196,0),needlePoint(188,2.8),needlePoint(-37,7)};
         polygon(body,5,0xff602a);
         ::f64_point light[]={needlePoint(-35,-3.8),needlePoint(188,-1.6),needlePoint(194,0),needlePoint(188,1.6),needlePoint(-35,3.8)};
         polygon(light,5,0xffce91);
         if(spread>0.25)disc(13,orangeInk);
      }else if(id==shroud){
         // This opaque arc covers the highlighted point at radius 110.
         band(-79,-6,71,136,0x030b16,165);
         band(-79,-6,75,136,0x26354b);
         for(int i=0;i<33;++i)band(-79+i*2.2,-78.65+i*2.2,78,133,0x425168);
         band(-79,-6,134,136,0x8594c5);
         band(-79,-6,75,76.8,0x6c81a3);
         for(int k=0;k<4;k++)band(-74+k*18,-72.5+k*18,124,132,0xb4c3da);
      }else if(id==cap){
         disc(39,0x020916,98,6);disc(36,0x080e19);
         disc(33,0x7f90a2);disc(32,0x273747);
         band(-149,-8,31,32,0xc2d1dd);
         disc(26,0x0b1623);disc(21,0x202f3b);
         disc(5,0xf4bc8b);
         if(spread<0.46){
            char reading[10];std::snprintf(reading,sizeof(reading),"%02d",int(dialValue+0.5));
            word(reading,dialX-70,dialY+49,140,86,71,whiteInk,1,e_align_center);
            word("%",dialX+47,dialY+90,44,30,20,ice,2);
         }
      }
      if(spread>0.64){
         const double x=61+index*45, y=dialY-43;
         segment(x+112,y,dialX-zoom*181,dialY,1,swatches[id]);
         box(x-13,y-16,123,32,0x142231,7);
         oval(x+2,y,4,4,swatches[id]);
         word(labels[id],x+15,y-16,95,32,15,whiteInk,1);
      }
   }

   // Read back the same pixel after each successive layer in the flat composition.
   void view::sample()
   {
      const double a=(-220+dialValue*2.6)*radian;
      probeX=int(433+110*std::cos(a)+0.5);
      probeY=int(376+110*std::sin(a)+0.5);
      observedOK=false;
      sampleRequested=false;
      auto img=image()->create_image({870,720},draw2d_domain());
      for(int i=0;i<paintCount;++i){
         {
            auto canvas=img->acquire_graphics();
            chooseSurface(canvas.operator->(),1280,720);
            paintLayer(layer(i),i,0);
         }
         auto pixels=img->map();
         if(!pixels)return;
         auto c=pixels->pixel(probeX,probeY);
         observed[i]=(int(c.u8_red())<<16)|(int(c.u8_green())<<8)|int(c.u8_blue());
      }
      observedOK=true;
   }

   void view::symbol(double x,double y,double s,int c)
   {
      for(int i=2;i>=0;--i){
         double row=y+(i-1)*s*0.52;
         ::f64_point face[]={spot(x-s,row),spot(x,row-s*.52),spot(x+s,row),spot(x,row+s*.52)};
         polygon(face,4,tint(c,0x183b69,i*.35));
         segment(x-s,row,x,row+s*.52,1.4,0x0b1722);
         segment(x,row+s*.52,x+s,row,1.4,0x0b1722);
      }
   }

   void view::paintUI()
   {
      box(0,0,1280,720,0x0c131d);
      box(0,0,1280,78,0x101822);box(0,77,1280,1,0x283443);
      symbol(44,39,17,ice);
      word("Frame Inspector",77,14,239,48,26,whiteInk,1);
      box(298,26,1,26,0x354151);
      word("ca2   /   draw2d",319,14,244,48,16,dimInk,2);
      box(948,17,127,44,0x243243,8);
      if(running){
         box(970,32,4,14,whiteInk);box(978,32,4,14,whiteInk);
      }else{
         ::f64_point p[]={spot(970,31),spot(983,39),spot(970,47)};polygon(p,3,ice);
      }
      word(running?"Pause":"Resume",993,17,82,43,17,whiteInk,1);
      box(1089,17,162,44,ice,8);
      segment(1114,30,1114,43,2,0x103344);segment(1108,37,1114,43,2,0x103344);segment(1120,37,1114,43,2,0x103344);
      box(1105,47,18,2,0x103344);
      word("Export PNG",1135,17,116,43,17,0x092536,1);

      for(int y=107;y<=654;y+=24)
         for(int x=26;x<856;x+=24)
            if(x<180 || x>685 || y<152 || y>605)box(x,y,1.5,1.5,0x253645);
      word("OUTPUT GAUGE",32,94,160,34,15,dimInk,2);
      oval(177,111,4,4,running?mintInk:orangeInk);
      word(running?"LIVE":"PAUSED",190,94,109,34,15,running?mintInk:orangeInk,2);
      box(644,92,195,39,separated?0x1c394a:0x1b2839,7);symbol(667,112,10,ice);
      word(separated?"Stack layers":"Separate layers",690,92,146,38,16,whiteInk,1);

      for(int i=0;i<step;++i)paintLayer(layer(i),i,depth);
      if(!running && observedOK && depth<0.06){
         oval(probeX,probeY,9,9,0xffffff,145);oval(probeX,probeY,7,7,0x081221);
         oval(probeX,probeY,5,5,observed[step-1]);
         for(int k=0;k<4;++k){
            double a=k*1.57079633;
            segment(probeX+10*std::cos(a),probeY+10*std::sin(a),probeX+15*std::cos(a),probeY+15*std::sin(a),1.5,whiteInk);
         }
      }

      box(868,78,412,592,0x111b27);box(868,78,1,592,0x2c3744);
      word("Paint order",899,98,295,38,24,whiteInk,1);
      char text[110];
      std::snprintf(text,sizeof(text),"%d / 5",step);word(text,1170,99,76,36,16,dimInk,2,e_align_right_center);
      word("Pick a step to replay the draw calls.",900,135,352,26,16,dimInk);
      for(int i=0;i<5;++i){
         int id=layer(i),y=171+55*i;
         bool on=selected==id, shown=i<step;
         if(on){
            box(888,y,372,51,0x203348,7);
            box(888,y+10,3,31,swatches[id],1);
         }
         std::snprintf(text,sizeof(text),"0%d",i+1);
         word(text,901,y,33,51,15,on?whiteInk:dimInk,2);
         oval(949,y+25,5,5,shown?swatches[id]:0x475365);
         word(labels[id],967,y,106,49,18,shown?whiteInk:0x708094,1);
         word(ops[id],1071,y+1,143,50,15,shown?dimInk:0x627188,2,e_align_right_center);
         if(shown && !running && observedOK)box(1229,y+17,16,16,observed[i],4);
         else if(shown){segment(1230,y+26,1235,y+31,2,dimInk);segment(1235,y+31,1244,y+20,2,dimInk);}
         else box(1231,y+25,12,2,0x516274);
      }
      box(899,457,350,1,0x314052);
      word("PIXEL HISTORY",900,472,218,27,15,dimInk,2);
      if(!running && observedOK){
         std::snprintf(text,sizeof(text),"(%d, %d)",probeX,probeY);
         word(text,1111,472,136,27,15,ice,2,e_align_right_center);
         int idx=step-1;
         while(idx>0 && observed[idx]==observed[idx-1])--idx;
         std::snprintf(text,sizeof(text),"#%06X",observed[idx]);
         box(901,511,24,24,observed[idx],5);
         word(text,940,502,117,39,21,whiteInk,2);
         word(labels[layer(idx)],1057,502,190,39,18,swatches[layer(idx)],1,e_align_right_center);
         bool hidden=layer(idx)==shroud;
         word(hidden?"The aperture covers the needle.":layer(idx)==hand?"The needle is visible here.":"Last change at the sampled pixel.",900,549,351,30,17,hidden?orangeInk:mintInk,1);
      }else{
         word(running?"Follow the needle":"Sample unavailable",900,505,344,36,21,whiteInk,1);
         word(running?"Pause to sample the painted colors.":"Resume and try another frame.",900,549,358,30,16,dimInk);
      }
      box(899,596,350,49,repaired?0x1e3441:0x234252,7);
      int y=620;
      double dy=repaired?-1:1;
      segment(940,y+8*dy,940,y-8*dy,2,ice);
      segment(933,y-dy,940,y-8*dy,2,ice);segment(947,y-dy,940,y-8*dy,2,ice);
      word(repaired?"Restore paint order":"Bring needle forward",966,596,266,48,18,ice,1);

      box(0,670,1280,50,0x101822);box(0,670,1280,1,0x283443);
      word("draw2d_gdiplus",30,671,168,47,15,ice,2);
      word("/",182,671,25,47,16,0x556c80,2);
      word("aura",206,671,80,47,15,dimInk,2);
      word("/",262,671,25,47,16,0x556c80,2);
      word("berg",286,671,85,47,15,dimInk,2);
      if(savedUntil>stamp()){
         word(exportFailed?"Export failed":savedLabel,655,671,592,47,16,exportFailed?orangeInk:mintInk,2,e_align_right_center);
      }else{
         word(running?"Click the dial to pause":separated?"Layers separated in depth":"Click the dial to resume",680,671,566,47,16,dimInk,0,e_align_right_center);
      }
   }

   void view::_001OnDraw(::draw2d::graphics_pointer & g)
   {
      auto bounds=rectangle();
      if(bounds.is_empty())return;
      double now=stamp();
      if(running)dialValue=58+18*std::sin(1.45*(now-started)-1.15);
      const double u=ramp((now-transition)/0.80);
      depth=fromDepth+((separated?1.0:0.0)-fromDepth)*u*u*(3-2*u);
      chooseSurface(g.operator->(),bounds.width(),bounds.height());
      if(sampleRequested){
         try{ sample(); }catch(...){ observedOK=false;sampleRequested=false; }
         chooseSurface(g.operator->(),bounds.width(),bounds.height());
      }
      if(exportRequested){
         exportRequested=false;
         exportFailed=false;
         try{
            auto png=image()->create_image({1920,1080},draw2d_domain());
            {
               auto canvas=png->acquire_graphics();
               chooseSurface(canvas.operator->(),1920,1080);
               paintUI();
            }
            ::image::encoding_options options;
            options.m_eformat=::image::e_format_png;
            char filename[48]="frame.png";
            for (int n=2;file()->exists(filename);++n)
               std::snprintf(filename,sizeof(filename),"frame-%d.png",n);
            image()->save_image(filename,png,options);
            exportFailed=!file()->exists(filename);
            std::snprintf(savedLabel,sizeof(savedLabel),"Saved   %s   /   imaging_wic",filename);
         }catch(...){exportFailed=true;}
         savedUntil=now+3.5;
         chooseSurface(g.operator->(),bounds.width(),bounds.height());
      }
      g->fill_rectangle(bounds,ink(0x0c131d));
      paintUI();
      surface=nullptr;
   }
}
