#pragma once

#include "berg/platform/application.h"

namespace ghost_run
{
   class application : virtual public ::berg::application
   {
   public:
      application();

      void init_instance() override;
      void on_request(::request * request) override;
   };
}
