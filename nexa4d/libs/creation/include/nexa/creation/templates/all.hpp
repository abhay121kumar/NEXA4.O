// Every object template the product ships. Adding an object means adding one header and one line here.
#pragma once

#include <memory>

#include "nexa/creation/templates.hpp"
#include "nexa/creation/templates/stool.hpp"

namespace nexa::creation {

inline std::shared_ptr<TemplateProvider> standardTemplates() {
  auto provider = std::make_shared<TemplateProvider>();
  provider->add(std::make_shared<templates::Stool>());
  return provider;
}

}  // namespace nexa::creation
