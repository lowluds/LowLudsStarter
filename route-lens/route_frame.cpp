#include "acme/_start.h"
#include "berg/_.h"
#include "route_frame.h"

namespace route_lens
{
   // The base frame adds its own FPS readout in a Debug build.
   // Keep the standard window drawing and omit that overlay in this viewer.
   void route_frame::_001OnNcPostDraw(::draw2d::graphics_pointer & g)
   {
      ::user::main_window::_001OnNcPostDraw(g);
   }
}
