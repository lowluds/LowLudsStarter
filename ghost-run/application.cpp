#include "acme/_start.h"
#include "berg/_.h"
#include "application.h"
#include "race_frame.h"
#include "impact.h"
#include "berg/user/user/document.h"
#include "berg/user/user/single_document_template.h"

namespace ghost_run
{
   application::application()
   {
      m_strAppId = "ghost/run";
      m_strAppName = "Ghost Run";
      m_bResource = true;
      m_bNetworking = false;
      m_bLicense = false;
   }

   void application::init_instance()
   {
      add_matter_locator("LowLudsStarter/ghost-run");
      factory()->add_factory_item<::user::document>();
      factory()->add_factory_item<race_frame>();
      factory()->add_factory_item<view>();
      ::berg::application::init_instance();

      add_impact_system("main", __initialize_new ::user::single_document_template(
         "main", typeid(::user::document), typeid(race_frame), typeid(view)));
   }

   void application::on_request(::request * request)
   {
      auto documents = impact_system("main");
      if (documents->get_document_count() == 0)
         documents->request(request);
   }
}

IMPLEMENT_APPLICATION_FACTORY(ghost_run);

#define APPLICATION_NAMESPACE ghost_run
#include "acme/inline/application/main_application_library.inl"
