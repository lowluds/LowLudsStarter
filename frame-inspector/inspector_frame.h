#pragma once

#include "berg/user/simple/main_frame.h"

namespace frame_inspector
{
   class inspector_frame : virtual public ::simple_main_frame
   {
   public:
      void _001OnNcPostDraw(::draw2d::graphics_pointer & g) override;
   };
}
