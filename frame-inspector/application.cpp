#include "acme/_start.h"
#include "berg/_.h"
#include "application.h"
#include "inspector_frame.h"
#include "berg/user/user/document.h"
#include "berg/user/user/single_document_template.h"
#include "impact.h"

namespace frame_inspector
{
   application::application()
   {
      m_strAppId = "frame/inspector";
      m_strAppName = "Frame Inspector";
      m_bResource = true;
      m_bNetworking = false;
      m_bLicense = false;
   }

   void application::init_instance()
   {
      add_matter_locator("LowLudsStarter/frame-inspector");
      factory()->add_factory_item<::user::document>();
      factory()->add_factory_item<inspector_frame>();
      factory()->add_factory_item<view>();
      ::berg::application::init_instance();

      add_impact_system("main", __initialize_new ::user::single_document_template(
         "main", typeid(::user::document), typeid(inspector_frame), typeid(view)));
   }

   void application::on_request(::request * request)
   {
      auto documents = impact_system("main");
      if (documents->get_document_count() == 0)
         documents->request(request);
   }
}

IMPLEMENT_APPLICATION_FACTORY(frame_inspector);

#define APPLICATION_NAMESPACE frame_inspector
#include "acme/inline/application/main_application_library.inl"
