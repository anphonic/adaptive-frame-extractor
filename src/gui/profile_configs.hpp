#pragma once

#include "project_state.hpp"

#include "frame_extractor/config.hpp"

#include <array>
#include <filesystem>

namespace frame_extractor::gui {

class ProfileConfigs {
 public:
  [[nodiscard]] static ProfileConfigs load(const std::filesystem::path& directory);
  [[nodiscard]] const Config& forSelection(SelectionChoice selection) const;
  // The profile a project runs with, including a Custom sensitivity.
  [[nodiscard]] Config forProject(const ProjectState& project) const;

 private:
  explicit ProfileConfigs(std::array<Config, 3> configs);

  std::array<Config, 3> configs_;
};

// Trigger settings for a Custom sensitivity. 25, 50 and 75 return the low,
// medium and high settings. Between them every setting is interpolated, the
// motion threshold geometrically. Below 25 the threshold keeps the low to
// medium ratio; above 75 it falls twice as fast as from medium to high. The
// other settings stay at the end profile.
[[nodiscard]] TriggerConfig customTrigger(
    const TriggerConfig& low,
    const TriggerConfig& medium,
    const TriggerConfig& high,
    int sensitivity);

}  // namespace frame_extractor::gui
