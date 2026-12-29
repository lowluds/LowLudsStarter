#include "acme/_start.h"
#include "berg/_.h"
#include "inspector_frame.h"

namespace frame_inspector
{
   void inspector_frame::_001OnNcPostDraw(::draw2d::graphics_pointer & g)
   {
      // Skip the base frame's Debug FPS overlay while keeping standard window drawing.
      ::user::main_window::_001OnNcPostDraw(g);
   }
}
