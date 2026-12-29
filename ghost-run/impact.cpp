#include "race.h"
#include "acme/_start.h"
#include "berg/_.h"
#include "impact.h"
#include <cstring>
#include "acme/platform/system.h"
#include "acme/user/user/mouse.h"
#include "acme/constant/user_message.h"
#include "aura/message/user.h"
#include "aura/graphics/draw2d/graphics.h"
#include "aura/graphics/draw2d/graphics_pointer.h"
#include "aura/graphics/draw2d/graphics_lease.h"
#include "aura/graphics/draw2d/draw2d.h"
#include "aura/graphics/draw2d/brush.h"
#include "aura/graphics/draw2d/pen.h"
#include "aura/graphics/write_text/write_text.h"
#include "aura/graphics/write_text/font.h"
#include "acme/filesystem/filesystem/file_context.h"
#include "aura/graphics/image/context.h"
#include "aura/graphics/image/drawing.h"
#include "aura/graphics/draw2d/domain.h"
#include "aura/graphics/image/image_pixmap_lease.h"
#include <chrono>
#include <cmath>
#include <cstdio>

namespace ghost_run
{
   constexpr int lemon=0xffdb3a, aquaBlue=0x52f4ff, deep=0x081937;
   constexpr unsigned markers[]={0xff3030,0xffff00,0x00ff00,0x0000ff};
   inline ::color::color ink(int value,int opacity=255)
   {
      return argb(opacity,(value>>16)&255,(value>>8)&255,value&255);
   }

   double stamp()
   {
      return std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count();
   }

   void view::notify(const char *text)
 {
      notice=text;noticeEnd=stamp()+3.5;
   }

   // A mask is ordinary opaque RGB. Read with the CA2 color API, including on BGRA devices.
   bool view::readTrack(const char *path,Track& t)
{
      ::image::load_options options;
      options.cache=false;
      options.draw2d_domain=draw2d_domain();
      auto png=image()->load_image(path,options);
      if(!png || png->width()!=W || png->height()!=H)return false;
      auto pixels=png->map();
      if(!pixels)return false;
      int count[4]{};
      const auto layout=pixels->m_colorindexes;
      for(int y=0;y<H;y++){
         auto p=reinterpret_cast<const unsigned char*>(pixels->line_data(y));
         for(int x=0;x<W;x++,p+=4){
            int r=p[layout.m_u8IndexRed],g=p[layout.m_u8IndexGreen],b=p[layout.m_u8IndexBlue];
            if(p[layout.m_u8IndexOpacity]!=255){
               // Let CA2 handle unpremultiplication for translucent PNGs.
               auto c=pixels->pixel(x,y);
               r=c.u8_red();g=c.u8_green();b=c.u8_blue();
            }
            int tag=r>200&&g<65&&b<65?0:r>200&&g>200&&b<65?1:
                    r<65&&g>200&&b<65?2:r<65&&g<65&&b>200?3:-1;
            t.road[y*W+x]=r<128 || g<128 || b<128 || tag>=0;
            if(tag>=0){t.gate[tag]=t.gate[tag]+Vec{double(x),double(y)};count[tag]++;}
         }
      }
      for(int i=0;i<4;i++){
         if(!count[i])return false;
         auto p=t.gate[i]*(1./count[i]);
         t.gate[i]={std::round(p.x),std::round(p.y)};
      }
      return true;
   }

   // The Windows GDI+ surface exposes top-down 32-bit BGRA rows.
   ::image::image_pointer view::bitmap(const std::vector<uint32_t>& colors)
{
      auto img=image()->create_image({W,H},draw2d_domain());
      auto bits=img->map();
      for(int y=0;y<H;y++)std::memcpy(bits->line_data(y),colors.data()+y*W,W*4);
      return img;
   }

   void view::drawImage(const ::image::image_pointer& img)
{
      ::image::image_source source(img);
      ::image::image_drawing_options dest(::f64_rectangle_dimension(std::round(offsetX),std::round(offsetY),std::round(W*factor),std::round(H*factor)));
      ::image::image_drawing draw(dest,source);
      surface->set_interpolation_mode(::draw2d::e_interpolation_mode_bilinear);
      surface->set_alpha_mode(::draw2d::e_alpha_mode_set);
      surface->draw(draw);
      surface->set_alpha_mode(::draw2d::e_alpha_mode_blend);
   }

   void view::updatePaper()
{
      if(!paper)paper=image()->create_image({W,H},draw2d_domain());
      auto bits=paper->map();
      for(int y=dirty.top;y<dirty.bottom;y++){
         auto row=reinterpret_cast<uint32_t*>(bits->line_data(y));
         for(int x=dirty.left;x<dirty.right;x++)row[x]=draft.road[y*W+x]?0xff000000:0xffffffff;
      }
      for(int i=0;i<4;i++){
         int cx=int(draft.gate[i].x),cy=int(draft.gate[i].y);
         for(int y=-9;y<=9;y++)for(int x=-9;x<=9;x++){
            if(x*x+y*y<=81&&inside(cx+x,cy+y))
               reinterpret_cast<uint32_t*>(bits->line_data(cy+y))[cx+x]=0xff000000|markers[i];
         }
      }
   }

   void view::drawPaper(int w,int h)
{
      bool changed=dirty.changed();
      if(changed)updatePaper();
      if(w==W&&h==H){
         scaledPaper.release();
         drawImage(paper);
      }else{
         bool resize=!scaledPaper||scaledPaper->width()!=w||scaledPaper->height()!=h;
         if(resize)scaledPaper=image()->create_image({w,h},draw2d_domain());
         if(resize||changed){
            auto canvas=scaledPaper->acquire_graphics();
            // Keep GDI+ sampling from the left edge of each affected scanline.
            // A two-pixel margin includes the filter footprint around the brush.
            if(!resize)canvas->intersect_clip(::f64_rectangle(
               0.,std::floor((dirty.top-2)*double(h)/H),
               std::ceil((dirty.right+2)*double(w)/W),std::ceil((dirty.bottom+2)*double(h)/H)));
            canvas->set_interpolation_mode(::draw2d::e_interpolation_mode_bilinear);
            canvas->set_alpha_mode(::draw2d::e_alpha_mode_set);
            ::image::image_source source(paper);
            ::image::image_drawing_options dest(::f64_rectangle_dimension(0.,0.,double(w),double(h)));
            ::image::image_drawing drawing(dest,source);
            canvas->draw(drawing);
            if(!resize)canvas->reset_clip();
         }
         drawImage(scaledPaper);
      }
      dirty.clear();
   }

   bool view::load(bool useCustom)
{
      try{
         Track t;
         const char *path = "track.png";
         if (useCustom)
            path = file()->exists("custom.png") ? "custom.png" : "matter://challenge/custom.png";
         if(!readTrack(path,t)){
            notify("Need a 1280 x 720 PNG with four colored markers");return false;
         }
         if(auto error=t.issue()){notify(error);return false;}
         auto art=bitmap(paintCoast(t));
         scaled.release();landscape=art;race.track=std::move(t);custom=useCustom;
         for(int j=1;j<=60;j++){
            Vec p{double((j*359)%1260),double(93+(j*181)%530)};
            glint[j]=true;
            for(int q=0;q<24;q++)
               if(race.track.contains(p+heading(q*.2618)*91)){glint[j]=false;break;}
         }
         race.reset();race.best.clear();edit=false;loaded=true;
         replayPath=race.track.replayName();
         if(file()->exists(replayPath.c_str()))
            race.restore(file()->as_string(replayPath.c_str()).c_str());
         last=stamp();carry=0;
         return true;
      }catch(...){notify("Cannot read the course or replay");return false;}
   }

   void view::saveDraft()
{
      if(auto error=draft.issue()){notify(error);return;}
      try{
         if(dirty.changed())updatePaper();
         ::image::encoding_options opts;
         opts.m_eformat=::image::e_format_png;
         image()->save_image("custom.png",paper,opts);
         if(load(true))notify("Track saved    /    Hold left mouse to drive");
      }catch(...){notify("Could not save custom.png");}
   }

   bool view::keyboard_focus_is_focusable()
 {
      return true;
   }

   void view::install_message_routing(::channel * sender)
{
      ::user::impact::install_message_routing(sender);
      USER_MESSAGE_LINK(::user::e_message_create,sender,this,&view::on_create);
      USER_MESSAGE_LINK(::user::e_message_key_down,sender,this,&view::on_key);
      USER_MESSAGE_LINK(::user::e_message_key_up,sender,this,&view::on_key);
      USER_MESSAGE_LINK(::user::e_message_kill_focus,sender,this,&view::blur);
      USER_MESSAGE_LINK(::user::e_message_mouse_move,sender,this,&view::point);
      USER_MESSAGE_LINK(::user::e_message_left_button_down,sender,this,&view::point);
      USER_MESSAGE_LINK(::user::e_message_left_button_up,sender,this,&view::point);
      USER_MESSAGE_LINK(::user::e_message_right_button_down,sender,this,&view::point);
      USER_MESSAGE_LINK(::user::e_message_right_button_up,sender,this,&view::point);
   }

   void view::on_create(::message::message *m)
{
      m->previous();if(m->m_bRet)return;
      set_keyboard_focus();
      add_graphical_output_purpose(this,::graphics::e_output_purpose_screen_fps);
   }

   void view::on_destroy()
{
      erase_graphical_output_purpose(this);
      ::user::impact::on_destroy();
   }

   void view::blur(::message::message *m)
{
      std::lock_guard guard(stateLock);
      race.keys={};pen=eraser=false;
      if(race.ticks&&!race.finished&&!edit)race.paused=true;
      m->previous();
   }

   void view::on_key(::message::message *m)
{
      std::lock_guard guard(stateLock);
      using namespace ::user;
      auto k=m->m_union.m_pkey->m_ekey;
      bool down=m->m_eusermessage==e_message_key_down;
      if(down && k==e_key_f5){if(!edit){noticeEnd=0;load(custom);}return;}
      if(down && k==e_key_b && !edit){noticeEnd=0;load(false);return;}
      if(down && k==e_key_c && !edit){
         load(true);
         return;
      }
      if(!loaded)return;
      if(edit){
         if(!down)return;
         if(k==e_key_escape||k==e_key_q){edit=false;pen=eraser=false;}
         if(k==e_key_return){pen=eraser=false;saveDraft();}
         if(k>=e_key_0&&k<=e_key_3&&draft.contains(cursor)){
            auto &marker=draft.gate[int(k)-int(e_key_0)];
            dirty.include(marker);
            marker={std::round(cursor.x),std::round(cursor.y)};
            dirty.include(marker);
         }
      }else if(down&&k==e_key_e){
         draft=race.track;pen=eraser=false;race.reset();edit=true;noticeEnd=0;
         dirty={};
      }else if(down&&(k==e_key_r||(k==e_key_space&&race.finished))){
         race.reset();noticeEnd=0;
      }else if(down&&(k==e_key_space||k==e_key_p)&&!race.finished){
         race.paused=!race.paused;race.keys={};
      }else if(k==e_key_w||k==e_key_up)race.keys.gas=down;
      else if(k==e_key_a||k==e_key_left)race.keys.left=down;
      else if(k==e_key_d||k==e_key_right)race.keys.right=down;
      else if(k==e_key_s||k==e_key_down)race.keys.brake=down;
      else return;
      m->m_bRet=true;
   }

   void view::point(::message::message *m)
{
      std::lock_guard guard(stateLock);
      if(!loaded||factor<=0)return;
      auto pt=m->m_union.m_pmouse->m_pointHost;
      host_to_client()(pt);
      auto msg=m->m_eusermessage;
      auto previous=cursor;
      cursor={(pt.x-offsetX)/factor,(pt.y-offsetY)/factor};
      if(msg==::user::e_message_left_button_down||msg==::user::e_message_right_button_down){
         set_keyboard_focus();previous=cursor;
         if(edit){eraser=msg==::user::e_message_right_button_down;pen=true;}
         else if(msg==::user::e_message_left_button_down)race.keys.pointer=true;
      }
      if(edit&&pen){
         draft.stroke(previous,cursor,eraser);
         dirty.include(previous);dirty.include(cursor);
      }
      if(!edit)race.keys.target=cursor;
      if(msg==::user::e_message_left_button_up||msg==::user::e_message_right_button_up)
         pen=race.keys.pointer=false;
      if(msg!=::user::e_message_mouse_move)m->m_bRet=true;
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
      auto bounds = frame(x-rx, y-ry, rx*2, ry*2);
      surface->fill_ellipse(bounds);
   }

   void view::word(const char * text,double x,double y,double w,double h,int size,int c,int family,::enum_align align)
{
      auto & face=typefaces[size][family];
      if(!face){
         face=system()->draw2d()->write_text()->create_font();
         face->create_font(family==2?"Consolas":family==1?"Impact":"Segoe UI",pixel_unit(size*factor),family==0?e_font_weight_semibold:e_font_weight_normal);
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

   void view::shadowText(const char *str,double x,double y,double w,double h,int size,int c,int family,::enum_align align)
{
      word(str,x+2,y+2,w,h,size,deep,family,align);word(str,x,y,w,h,size,c,family,align);
   }

   void view::slant(double x,double y,double w,double h,int c,int alpha)
{
      ::f64_point p[]={spot(x+10,y),spot(x+w+10,y),spot(x+w,y+h),spot(x,y+h)};
      polygon(p,4,c,alpha);
   }

   void view::ring(Vec v,double radius,double stroke,int c,int opacity)
{
      if(!rim)rim=createø<::draw2d::pen>();
      rim->create_solid(stroke*factor,ink(c,opacity));
      surface->set(rim);
      surface->draw_ellipse(frame(v.x-radius,v.y-radius,radius*2,radius*2));
   }

   void view::coupe(Pose pose,bool ghost)
{
      Vec f=heading(pose.angle),s=side(f),p=pose.p;
      auto v=[&](double x,double y){return p+f*x+s*y;};
      auto quad=[&](double a,double b,double h1,double h2,int c,int alpha=255,double offset=0.){
         Vec t[]={v(a,offset-h1),v(b,offset-h2),v(b,offset+h2),v(a,offset+h1)};
         ::f64_point corners[4];for(int i=0;i<4;i++)corners[i]=spot(t[i].x,t[i].y);
         polygon(corners,4,c,ghost?alpha*7/10:alpha);
      };
      if(!ghost){
         p=p+Vec{-3,4};quad(-22,21,11,10,0x080f21,154);p=pose.p;
      }else{
         for(int i=0;i<4;i++)oval(p.x,p.y,23+i*3,23+i*3,aquaBlue,17);
      }
      int body=ghost?0x00ceee:0xff810f,hi=ghost?0x9fffff:lemon,glass=ghost?0x147895:0x10243a;
      for(int k:{-1,1}){
         quad(-17,-9,2,2,deep,255,k*10);
         quad(9,16,2,2,deep,255,k*10);
      }
      quad(-21,16,10,11,body);quad(16,22,11,7,body);
      quad(-19,16,9,10,hi);quad(16,21,10,7,hi);
      quad(-13,-5,7,9,glass);quad(-5,4,9,9,glass);quad(4,11,9,7,glass);
      quad(-7,3,6,6,hi);quad(4,7,7,6,0x75ccd9,170);
      quad(-20,21,1.1,1.1,ghost?0xffffff:0xdd3420,228);
      for(int k:{-1,1}){
         quad(17,20,2,1,0xfffee0,255,6*k);
         quad(-21,-18,2,2,ghost?aquaBlue:0xff2714,255,6*k);
         quad(3,6,2,2,body,255,11*k);
      }
      quad(-21,-18,11,11,glass);quad(-20,-19,10,10,hi);
   }

   void view::rubber(const std::vector<Pose>& poses,int tick,bool ghost)
{
      for(int j=ghost?16:36;j>0;j-=4){
         int i=tick-j*2;if(i<0||i+8>=int(poses.size()))continue;
         auto a=poses[i],b=poses[i+8];
         for(double k:{-8.,8.}){
            auto u=a.p-heading(a.angle)*15+side(heading(a.angle))*k;
            auto v=b.p-heading(b.angle)*15+side(heading(b.angle))*k;
            segment(u.x,u.y,v.x,v.y,ghost?4:2.6,ghost?aquaBlue:0x101325,ghost?170-j*10:100-j*2);
         }
      }
   }

   void view::marker(int i,double now)
{
      auto p=race.track.gate[i];bool hot=race.next==i;
      int c=hot?lemon:i<race.next?aquaBlue:snow;
      if(hot)ring(p,21+7*std::sin(now*5),2,c,156);
      oval(p.x,p.y,16,16,deep,193);ring(p,15,2.4,c);
      char number[]={char('0'+i),0};
      word(number,p.x-14,p.y-15,28,29,19,c,1,e_align_center);
   }

   std::string view::clockText(int frames)
{
      char out[32];int ms=(frames*1000+Hz/2)/Hz;
      std::snprintf(out,sizeof(out),"%02d:%02d.%03d",ms/60000,(ms/1000)%60,ms%1000);
      return out;
   }

   void view::banner(const char *text,int c)
{
      slant(252,655,776,47,deep,235);
      word(text,256,655,768,46,19,c,0,e_align_center);
   }

   void view::status(double now)
{
      for(int i=0;i<3;i++)slant(26+i*11,24,7,38,i==0?0xff583b:i==1?lemon:snow);
      shadowText("GHOST",70,12,132,60,45,snow);
      shadowText("RUN",196,12,100,60,45,lemon);
      shadowText(custom?"CUSTOM CIRCUIT":"PALM KEY",36,66,195,26,17,snow,0);
      slant(905,14,338,65,deep,230);
      word("LAP",933,20,65,26,19,lemon);
      word(clockText(race.ticks).c_str(),997,16,229,32,26,snow,2,e_align_right_center);
      word("GHOST",928,47,84,26,17,aquaBlue);
      word(race.best.empty()?"--:--.---":clockText(int(race.best.size())-1).c_str(),1000,46,226,28,21,aquaBlue,2,e_align_right_center);
      if(now<noticeEnd){banner(notice,lemon);return;}
      if(race.finished){
         slant(413,246,444,170,deep,242);
         word(race.record?"PERSONAL BEST":"LAP COMPLETE",419,257,442,55,42,race.record?lemon:snow,1,e_align_center);
         word(clockText(race.ticks).c_str(),419,311,442,51,35,snow,2,e_align_center);
         word("R    Race your ghost",419,364,442,38,20,aquaBlue,0,e_align_center);
      }else if(race.paused)banner("PAUSED     /     P to continue");
      else if(!race.ticks)banner("Hold left mouse to drive   /   WASD or arrows   /   E   Draw track");
      else if(race.hit>0)banner("Off the road!     Turn back toward the asphalt.",lemon);
      else {
         const char *next[]={"","GATE  1 / 3","GATE  2 / 3","GATE  3 / 3","FINISH   >>>"};
         shadowText(next[race.next],38,655,207,48,26,race.flash>0?aquaBlue:snow);
         shadowText("R   Restart      P   Pause",835,655,410,48,18,snow,0,e_align_right_center);
      }
   }

   void view::_001OnDraw(::draw2d::graphics_pointer & g)
{
      auto rect=rectangle();if(rect.is_empty())return;
      std::lock_guard guard(stateLock);
      chooseSurface(g.operator->(),rect.width(),rect.height());
      g->fill_rectangle(rect,ink(deep));
      if(needsLoad){
         needsLoad=false;if(!load(true))load(false);
      }
      double now=stamp();
      carry+=now>last&&now-last<.25?now-last:0;last=now;
      if(!loaded){banner(notice,lemon);return;}
      int w=int(factor*W+.5),h=int(factor*H+.5);
      if(w<1||h<1)return;
      if(edit){
         drawPaper(w,h);
         ring(cursor,brushRadius,2,0xe24726);
         slant(303,18,664,48,deep);
         word("Left drag   Paint      Right drag   Erase      0 - 3   Move markers",307,18,660,48,19,snow,0,e_align_center);
         banner(now<noticeEnd?notice:"ENTER    Save custom.png and race       /       Q    Cancel",lemon);
         carry=0;return;
      }
      while(carry>=1./Hz){
         bool already=race.finished;race.step();carry-=1./Hz;
         if(race.finished&&!already&&race.record){
            try{auto s=race.save();file()->put_text(replayPath.c_str(),s.c_str());}
            catch(...){notify("Could not write ghost file");}
         }
      }
      // Scale the static course only when the window or the track changes.
      if(!scaled||scaled->width()!=w||scaled->height()!=h)
         scaled=landscape->get_resized_image({w,h});
      drawImage(scaled);
      // Sunlight breaks across the deeper water.
      for(int j=1;j<=60;j++){
         int x=(j*359)%1260,y=93+(j*181)%530;
         double a=std::sin(now*2+j*j);
         if(a<.45)continue;
         if(glint[j]){
            auto w=(a-.45)*9;
            segment(x-w,y,x+w,y,1.3,snow,int(w*47));
            segment(x,y-w*.6,x,y+w*.6,1,snow,int(w*40));
         }
      }
      for(int i=1;i<=3;i++)marker(i,now);
      auto p=race.track.gate[0];
      for(int i=0;i<3;i++){
         double x=p.x+50+i*17;
         int a=race.next==4?255:116;
         segment(x,p.y-10,x+8,p.y,4,snow,a);segment(x,p.y+10,x+8,p.y,4,snow,a);
      }
      rubber(race.run,race.ticks,false);
      if(race.ticks && !race.finished && race.ticks<int(race.best.size())){
         rubber(race.best,race.ticks,true);
         coupe(race.best[race.ticks],true);
      }
      coupe(race.car,false);
      status(now);
      surface=nullptr;
   }
}
