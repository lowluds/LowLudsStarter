#pragma once

#include "berg/user/simple/main_frame.h"

namespace ghost_run
{
   class race_frame : virtual public ::simple_main_frame
   {
   public:
      void _001OnNcPostDraw(::draw2d::graphics_pointer & g) override;
   };
}
