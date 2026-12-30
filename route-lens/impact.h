#pragma once

#include "routes.h"
#include "berg/user/user/impact.h"

namespace route_lens
{
   // Units below refer to a 1280 x 720 layout.
   class view : virtual public ::user::impact
   {
   public:
      Report report;
      int selected=0, first=0;
      double factor=1, offsetX=0, offsetY=0;
      double updated=0;
      ::draw2d::graphics * surface=nullptr;
      ::pointer<::draw2d::brush> brushInk;
      ::pointer<::write_text::font> typefaces[96][3];
      double typeScale=0;

      view();
      bool keyboard_focus_is_focusable() override;
      void install_message_routing(::channel * sender) override;
      void on_key(::message::message *message);
      void on_create(::message::message * message);
      void reload();
      void on_destroy() override;
      double rowY(int i) const;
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
      void branch(int i,double now);
      void clipped(const char *s,double x,double y,int width,int size,int c);
      void _001OnDraw(::draw2d::graphics_pointer & g) override;
   };
}
