#include "acme/_start.h"
#include "berg/_.h"
#include "race_frame.h"

namespace ghost_run
{
   // The base frame adds its own FPS readout in a Debug build.
   // Keep the standard window drawing and omit that overlay in this game.
   void race_frame::_001OnNcPostDraw(::draw2d::graphics_pointer & g)
   {
      ::user::main_window::_001OnNcPostDraw(g);
   }
}
