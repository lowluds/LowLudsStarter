#include "routes.h"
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
#include "aura/graphics/draw2d/draw2d.h"
#include "aura/graphics/draw2d/brush.h"
#include "aura/graphics/write_text/write_text.h"
#include "aura/graphics/write_text/font.h"
#include <chrono>
#include <cmath>
#include <cstdio>

namespace route_lens
{
   constexpr int whiteInk=0xf0f5ff, dimInk=0x9badc7, ice=0x5ddffa, warningInk=0xff9366, mint=0x60ecc3;

   inline ::color::color ink(int value,int opacity=255)
   {
      return argb(opacity,(value>>16)&255,(value>>8)&255,value&255);
   }

   double stamp()
   {
      return std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count();
   }
   int tint(int a,int b,double r)
   {
      int c=0;
      for(int shift=0;shift<=16;shift+=8){
         const int u=(a>>shift)&255, v=(b>>shift)&255;
         c|=int(u+(v-u)*r+0.5)<<shift;
      }
      return c;
   }

   view::view()
 {
      m_bDefaultClickHandling=true;
   }

   bool view::keyboard_focus_is_focusable()
 {
      return true;
   }

   void view::install_message_routing(::channel * sender)
{
      ::user::impact::install_message_routing(sender);
      USER_MESSAGE_LINK(::user::e_message_key_down, sender, this, &view::on_key);
      USER_MESSAGE_LINK(::user::e_message_create, sender, this, &view::on_create);
   }

   void view::on_key(::message::message *message)
{
      auto key=message->m_union.m_pkey->m_ekey;
      if(key==::user::e_key_f5)reload();
      else if(key==::user::e_key_down && selected+1<report.count)++selected;
      else if(key==::user::e_key_up && selected>0)--selected;
      else return;
      first=selected/5*5;
      message->m_bRet=true;
   }

   void view::on_create(::message::message * message)
{
      message->previous();
      if(message->m_bRet)return;
      reload();
      set_keyboard_focus();
      set_timer(e_timer_redraw, 33_ms, [this](::timer *){
         set_need_redraw();
         post_redraw();
      });
   }

   void view::reload()
{
      scan(report);
      if(selected>=report.count)selected=0;
      first=selected/5*5;
      updated=stamp();
   }

   void view::on_destroy()
{
      kill_timer(e_timer_redraw);
      ::user::impact::on_destroy();
   }

   double view::rowY(int i) const
{
      int visible=report.count-first;
      if(visible>5)visible=5;
      return 373+(i-first-(visible-1)*.5)*100;
   }

   bool view::on_click(::item *,::user::mouse * mouse)
{
      if(!mouse || factor<=0)return false;
      set_keyboard_focus(); auto pt=mouse->m_pointHost;
      host_to_client()(pt);
      double x=(pt.x-offsetX)/factor, y=(pt.y-offsetY)/factor;
      if(y>=22 && y<=76 && x>=1072 && x<=1240)reload();
      else if(y>=640 && y<=700 && x>=714 && x<775 && first>0)selected=first-=5;
      else if(y>=640 && y<=700 && x>=783 && x<=845 && first+5<report.count)selected=first+=5;
      else if(x>=555 && x<=842){
         for(int i=first;i<first+5 && i<report.count;++i)
            if(std::abs(y-rowY(i))<39)selected=i;
      }else return false;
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
      auto bounds = frame(x-rx, y-ry, rx*2, ry*2);
      surface->fill_ellipse(bounds);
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

   // One moving pulse per link. This illustrates the path, not network traffic.
   void view::branch(int i,double now)
{
      const auto& link=report.links[i];
      int color = link.found ? ice : warningInk;
      double endY=rowY(i);
      auto yAt=[&](double t){return 373+(endY-373)*t*t*(3-2*t);};
      for(int n=0;n<56;++n){
         double a=n/56.,b=(n+1.08)/56.;
         int c=tint(0x7573ff,color,a);
         segment(234+325*a,yAt(a),234+325*b,yAt(b),i==selected?6:3,c);
      }
      double t=std::fmod(now*.42+i*.31,1.);
      double x=234+325*t,y=yAt(t);
      for(int r=18;r>=6;r-=3)oval(x,y,r,r,color,21);
      oval(x,y,4,4,whiteInk);
   }

   void view::clipped(const char *s,double x,double y,int width,int size,int c)
{
      int maxChars=int(width/(size*.56));
      if(int(std::strlen(s))<=maxChars){word(s,x,y,width,38,size,c,2);return;}
      char shortened[100]{};
      std::snprintf(shortened,sizeof(shortened),"%.*s...%s",maxChars/2-2,s,s+std::strlen(s)-maxChars/2+2);
      word(shortened,x,y,width,38,size,c,2);
   }

   void view::_001OnDraw(::draw2d::graphics_pointer & g)
{
      auto bounds=rectangle();
      if(bounds.is_empty())return;
      chooseSurface(g.operator->(),bounds.width(),bounds.height());
      g->fill_rectangle(bounds,ink(0x090f1b));
      double now=stamp()-updated;
      char s[112];
      box(0,0,1280,97,0x101929);
      box(0,96,1280,1,0x2a374c);
      for(int j=-1;j<=1;++j){
         segment(46,49,74,49+j*16,3,ice);
         oval(74,49+j*16,5,5,ice);
      }
      oval(46,49,6,6,0xa8a5ff);
      word("Route Lens",98,13,195,67,34,whiteInk,1);
      word("Netnode  /  index.ds",315,16,350,65,20,dimInk,2);
      std::snprintf(s,sizeof(s),"%d links     %d missing locally",report.count,report.missing);
      word(s,676,23,361,50,21,report.missing?warningInk:mint,1,e_align_right_center);
      box(1072,22,168,53,now<.46?0xb9f7ff:ice,9);
      word("Rescan",1072,22,168,51,21,0x071526,1,e_align_center);
      for(int y=123;y<635;y+=24)for(int x=20;x<870;x+=24)box(x,y,2,2,0x1c293b);
      for(int i=first;i<report.count && i<first+5;i++)branch(i,now);
      box(41,331,195,84,0x797bee,13);
      box(43,333,191,80,0x201f43,12);
      word("index.ds",41,331,195,84,25,whiteInk,2,e_align_center);
      oval(234,373,8,8,0xa7a5ff);
      for(int i=first;i<report.count && i<first+5;i++){
         auto& link=report.links[i];
         double y=rowY(i);
         int c=link.found?ice:warningInk;
         box(559,y-35,280,70,i==selected?c:link.found?0x293951:0x8c5140,11);
         box(561,y-33,276,66,link.found?(i==selected?0x113144:0x111d30):0x331e20,9);
         oval(559,y,7,7,c);
         clipped(link.href,584,y-19,211,21,link.found?whiteInk:warningInk);
         if(!link.found)word("!",797,y-18,25,35,25,warningInk,1,e_align_center);
         else{
            segment(799,y,805,y+6,3,mint);
            segment(805,y+6,816,y-7,3,mint);
         }
      }
      box(882,97,398,623,0x101929);
      word("LINK DETAILS",914,127,303,44,17,dimInk,1);
      if(report.count){
         auto& link=report.links[selected];
         int c=link.found?mint:warningInk;
         clipped(link.href,914,183,334,28,whiteInk);
         oval(922,253,6,6,c);
         word(link.found?"File found":"Missing locally",943,232,295,40,21,c,1);
         box(914,306,330,1,0x304157);
         word("Source",914,333,300,35,18,dimInk,1);
         std::snprintf(s,sizeof(s),"index.ds   line %d",link.line);
         word(s,914,374,340,34,21,whiteInk,2);
         word("Local target",914,438,310,35,18,dimInk,1);
         clipped(link.target,914,477,335,21,c);
         word(link.found?"Matches a file on disk.":"Check the folder name.",914,551,342,38,20,whiteInk);
         word("Select a link to inspect it.",914,645,342,46,18,dimInk);
      }else word(report.error?report.error:"No local links found",914,192,345,48,20,warningInk);
      std::snprintf(s,sizeof(s),"ca2   /   berg + draw2d     %d skipped",report.skipped);
      word(report.error?report.error:s,41,645,540,46,17,report.error?warningInk:dimInk,2);
      if(report.count>5){
         std::snprintf(s,sizeof(s),"%d / %d",1+first/5,(report.count+4)/5);
         word(s,575,645,122,46,19,whiteInk,2,e_align_right_center);
         word("<",714,645,60,46,26,first?ice:dimInk,2,e_align_center);
         word(">",783,645,60,46,26,first+5<report.count?ice:dimInk,2,e_align_center);
      }
      surface=nullptr;
   }
}
