#include "acme/_start.h"
#include "berg/_.h"
#include "application.h"
#include "route_frame.h"
#include "impact.h"
#include "berg/user/user/document.h"
#include "berg/user/user/single_document_template.h"

namespace route_lens
{
   application::application()
   {
      m_strAppId = "route/lens";
      m_strAppName = "Route Lens";
      m_bResource = true;
      m_bNetworking = false;
      m_bLicense = false;
   }

   void application::init_instance()
   {
      add_matter_locator("LowLudsStarter/route-lens");
      factory()->add_factory_item<::user::document>();
      factory()->add_factory_item<route_frame>();
      factory()->add_factory_item<view>();
      ::berg::application::init_instance();

      add_impact_system("main", __initialize_new ::user::single_document_template(
         "main", typeid(::user::document), typeid(route_frame), typeid(view)));
   }

   void application::on_request(::request * request)
   {
      auto documents = impact_system("main");
      if (documents->get_document_count() == 0)
         documents->request(request);
   }
}

IMPLEMENT_APPLICATION_FACTORY(route_lens);

#define APPLICATION_NAMESPACE route_lens
#include "acme/inline/application/main_application_library.inl"
