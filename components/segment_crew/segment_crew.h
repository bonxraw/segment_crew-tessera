#pragma once

#include "esphome/components/smart_display/plugin_api.h"
#include "esphome/core/component.h"

namespace esphome::segment_crew {

class CrewSaver;

class SegmentCrew final : public Component, public tessera::Plugin {
 public:
  void setup() override;
  void loop() override;
  float get_setup_priority() const override { return setup_priority::DATA; }

 private:
  friend class CrewSaver;
  void set_saver(CrewSaver *saver);
  CrewSaver *saver_ = nullptr;
};

}  // namespace esphome::segment_crew
