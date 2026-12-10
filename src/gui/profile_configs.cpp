#include "profile_configs.hpp"

#include <algorithm>
#include <cmath>
#include <stdexcept>
#include <string>
#include <utility>

namespace frame_extractor::gui {
namespace {

Config loadProfile(const std::filesystem::path& directory, const char* name) {
  const auto path = directory / (std::string{name} + ".yaml");
  try {
    return loadConfig(path);
  } catch (const std::exception& error) {
    throw std::runtime_error(
        "Cannot load bundled " + std::string{name} + " profile from "
        + path.string() + ": " + error.what());
  }
}

}  // namespace

ProfileConfigs::ProfileConfigs(std::array<Config, 3> configs)
    : configs_{std::move(configs)} {}

ProfileConfigs ProfileConfigs::load(const std::filesystem::path& directory) {
  return ProfileConfigs{{
      loadProfile(directory, "low"),
      loadProfile(directory, "medium"),
      loadProfile(directory, "high")}};
}

const Config& ProfileConfigs::forSelection(SelectionChoice selection) const {
  switch (selection) {
    case SelectionChoice::low:
      return configs_[0];
    case SelectionChoice::high:
      return configs_[2];
    case SelectionChoice::medium:
    case SelectionChoice::fixed:
    case SelectionChoice::custom:
      return configs_[1];
  }
  throw std::invalid_argument{"Unknown extraction profile"};
}

Config ProfileConfigs::forProject(const ProjectState& project) const {
  Config config = forSelection(project.selection);
  if (project.selection == SelectionChoice::custom) {
    config.trigger = customTrigger(
        configs_[0].trigger,
        configs_[1].trigger,
        configs_[2].trigger,
        project.sensitivity);
  }
  return config;
}

namespace {

// Geometric step from `from` towards `to`. The ends return the profile values
// exactly. Past `to` the exponent doubles, so the top of the slider goes well
// beyond High instead of creeping past it.
double customThreshold(double from, double to, double fraction) {
  if (fraction == 0.0) {
    return from;
  }
  if (fraction == 1.0) {
    return to;
  }
  if (from <= 0.0 || to <= 0.0) {
    return std::max(0.0, std::lerp(from, to, fraction));
  }
  const double exponent = fraction > 1.0 ? 1.0 + 2.0 * (fraction - 1.0) : fraction;
  return from * std::pow(to / from, exponent);
}

}  // namespace

TriggerConfig customTrigger(
    const TriggerConfig& low,
    const TriggerConfig& medium,
    const TriggerConfig& high,
    int sensitivity) {
  constexpr double segment = 25.0;
  const double position =
      static_cast<double>(std::clamp(sensitivity, min_sensitivity, max_sensitivity))
      / segment;
  // Pick the segment: [1, 2] runs low to medium, [2, 3] medium to high.
  // Positions below 1 or above 3 extend the nearest segment.
  const bool upper = position >= 2.0;
  const TriggerConfig& from = upper ? medium : low;
  const TriggerConfig& to = upper ? high : medium;
  const double fraction = position - (upper ? 2.0 : 1.0);
  const double clamped = std::clamp(fraction, 0.0, 1.0);
  // std::lerp returns each end exactly, so 25, 50 and 75 match the profiles.
  const auto blend = [clamped](double a, double b) {
    return std::lerp(a, b, clamped);
  };

  TriggerConfig result = to;
  result.main_threshold_analysis_px =
      customThreshold(from.main_threshold_analysis_px, to.main_threshold_analysis_px, fraction);
  result.min_in_bounds_ratio =
      blend(from.min_in_bounds_ratio, to.min_in_bounds_ratio);
  result.min_frames_since_keyframe = static_cast<int>(std::lround(blend(
      from.min_frames_since_keyframe, to.min_frames_since_keyframe)));
  result.max_frames_since_keyframe = static_cast<int>(std::lround(blend(
      from.max_frames_since_keyframe, to.max_frames_since_keyframe)));
  return result;
}

}  // namespace frame_extractor::gui
