#pragma once

#include "race.h"
#include <mutex>
#include "berg/user/user/impact.h"

namespace ghost_run
{
   // Units below refer to a 1280 x 720 layout.
   class view : virtual public ::user::impact
   {
      static constexpr int snow=0xfff9de;

   public:
      double factor=1, offsetX=0, offsetY=0;
      ::draw2d::graphics * surface=nullptr;
      ::pointer<::draw2d::pen> rim;
      ::pointer<::draw2d::brush> brushInk;
      ::pointer<::write_text::font> typefaces[96][3];
      double typeScale=0;


      std::recursive_mutex stateLock;
      Race race;
      Track draft;
      ::image::image_pointer landscape, paper, scaled, scaledPaper;
      struct DirtyArea {
         int left=0,top=0,right=W,bottom=H;
         bool changed() const {return left<right&&top<bottom;}
         void clear(){left=W;top=H;right=bottom=0;}
         // Merge all brush events received between two frames.
         void include(Vec p){
            left=(std::min)(left,(std::max)(0,int(p.x)-brushRadius));
            top=(std::min)(top,(std::max)(0,int(p.y)-brushRadius));
            right=(std::max)(right,(std::min)(W,int(p.x)+brushRadius+1));
            bottom=(std::max)(bottom,(std::min)(H,int(p.y)+brushRadius+1));
         }
      } dirty;
      bool glint[61]{};
      std::string replayPath;
      double last=0,carry=0,noticeEnd=0;
      bool edit=false,loaded=false,custom=false,needsLoad=true;
      bool pen=false,eraser=false;
      Vec cursor{640,360};
      const char *notice="";

      void notify(const char *text);
      bool readTrack(const char *path,Track& t);
      ::image::image_pointer bitmap(const std::vector<uint32_t>& colors);
      void drawImage(const ::image::image_pointer& img);
      void updatePaper();
      void drawPaper(int w,int h);
      bool load(bool useCustom);
      void saveDraft();
      bool keyboard_focus_is_focusable() override;
      void install_message_routing(::channel * sender) override;
      void on_create(::message::message *m);
      void on_destroy() override;
      void blur(::message::message *m);
      void on_key(::message::message *m);
      void point(::message::message *m);
      void chooseSurface(::draw2d::graphics * g, double w,double h);
      ::f64_point spot(double x,double y) const;
      ::f64_rectangle frame(double x,double y,double w,double h) const;
      void swatch(int c,int alpha=255);
      void box(double x,double y,double w,double h,int c,double rounding=0,int alpha=255);
      void oval(double x,double y,double rx,double ry,int c,int opacity=255);
      void word(const char * text,double x,double y,double w,double h,int size,int c,int family=0,::enum_align align=e_align_left_center);
      void polygon(::f64_point * verts,int count,int c,int alpha=255);
      void segment(double x1,double y1,double x2,double y2,double w,int c,int alpha=255);
      void shadowText(const char *str,double x,double y,double w,double h,int size,int c,int family=1,::enum_align align=e_align_left_center);
      void slant(double x,double y,double w,double h,int c,int alpha=255);
      void ring(Vec v,double radius,double stroke,int c,int opacity=255);
      void coupe(Pose pose,bool ghost);
      void rubber(const std::vector<Pose>& poses,int tick,bool ghost);
      void marker(int i,double now);
      std::string clockText(int frames);
      void banner(const char *text,int c=snow);
      void status(double now);
      void _001OnDraw(::draw2d::graphics_pointer & g) override;
   };
}
