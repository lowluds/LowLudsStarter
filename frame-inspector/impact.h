#pragma once

#include "berg/user/user/impact.h"

namespace frame_inspector
{
   constexpr int paintCount=5;
   enum paint { plate, scaleMarks, hand, shroud, cap };

   // The same view draws into a window or an image. Units below refer to a 1280 x 720 layout.
   class view : virtual public ::user::impact
   {
   public:
      bool running=true, separated=false, repaired=false, exportRequested=false;
      int step=5, selected=hand;
      double started, sampledAt=0, transition=0, fromDepth=0, savedUntil=0;
      double dialValue=74, depth=0, dialX=433, dialY=363, squash=1, zoom=1;
      double factor=1, offsetX=0, offsetY=0;
      char savedLabel[78]{};
      int observed[paintCount]{}, probeX=0,probeY=0;
      bool sampleRequested=false, observedOK=false, exportFailed=false;
      ::draw2d::graphics * surface=nullptr;
      ::pointer<::draw2d::brush> brushInk;
      ::pointer<::write_text::font> typefaces[96][3];
      double typeScale=0;

      view();

      int layer(int index) const;
      void install_message_routing(::channel * sender) override;
      void on_create(::message::message * message);
      void on_destroy() override;
      void animateDepth(bool open);
      void freeze();
      bool on_click(::item *,::user::mouse * mouse) override;
      void chooseSurface(::draw2d::graphics * g, double w,double h);
      ::f64_point spot(double x,double y) const;
      ::f64_rectangle frame(double x,double y,double w,double h) const;
      void swatch(int c,int alpha=255);
      void box(double x,double y,double w,double h,int c,double rounding=0,int alpha=255);
      void oval(double x,double y,double rx,double ry,int c,int opacity=255);
      void word(const char * text,double x,double y,double w,double h,int size,int c,int family=0,::enum_align align=e_align_left_center);
      void polygon(::f64_point * verts,int count,int c,int alpha=255);
      void segment(double x1,double y1,double x2,double y2,double w,int c,int alpha=255);
      ::f64_point polar(double degrees,double rr,double extra=0) const;
      void band(double lo,double hi,double inner,double outer,int c,int alpha=255);
      void disc(double r,int c,int opacity=255,double shift=0);
      void letters(const char * t,double x,double y,int size,int c,int font=2);
      void paintLayer(int id,int index,double spread);
      void sample();
      void symbol(double x,double y,double s,int c);
      void paintUI();
      void _001OnDraw(::draw2d::graphics_pointer & g) override;
   };
}
