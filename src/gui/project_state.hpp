#pragma once

#include "frame_extractor/output.hpp"
#include "frame_extractor/processor.hpp"

#include <array>
#include <filesystem>
#include <optional>
#include <span>
#include <string>
#include <vector>

namespace frame_extractor::gui {

enum class SelectionChoice { low, medium, high, fixed, custom };

inline constexpr std::array supported_frame_intervals{4, 6, 8, 10, 12, 16};

// Custom selection sensitivity. 25, 50 and 75 reproduce the Low, Medium and
// High profiles; values outside that span go beyond them.
inline constexpr int min_sensitivity = 0;
inline constexpr int max_sensitivity = 100;
inline constexpr int default_sensitivity = 50;

struct ProjectState {
  SelectionChoice selection{SelectionChoice::medium};
  int frame_interval{8};
  int sensitivity{default_sensitivity};
  ImageFormat image_format{ImageFormat::jpg};
  // The user's 8/16 choice. It is kept while JPEG is selected so switching
  // back to PNG or TIFF restores it; see outputBitDepthForProject().
  int image_bit_depth{8};
  bool group_keyframes_by_region{};
  double playhead_seconds{};
  std::vector<TimeRange> regions;
};

struct ProjectLoadResult {
  ProjectState state;
  std::string warning;
};

class ProjectStore {
 public:
  explicit ProjectStore(std::filesystem::path directory = {});

  [[nodiscard]] ProjectState load(const std::filesystem::path& input_video) const;
  [[nodiscard]] ProjectLoadResult loadOrDefault(
      const std::filesystem::path& input_video) const;
  void save(const std::filesystem::path& input_video, const ProjectState& state) const;

 private:
  [[nodiscard]] std::filesystem::path statePath(
      const std::filesystem::path& input_video) const;

  std::filesystem::path directory_;
};

[[nodiscard]] const char* selectionChoiceName(SelectionChoice selection);
[[nodiscard]] ProcessOptions processOptionsForProject(
    const ProjectState& state,
    std::string input_label);
// Bits per channel actually written: always 8 for JPEG.
[[nodiscard]] int outputBitDepthForProject(const ProjectState& state);
[[nodiscard]] Config configForProject(const ProjectState& state, Config profile_config);
[[nodiscard]] RunOutputOptions outputOptionsForProject(const ProjectState& state);
[[nodiscard]] std::optional<std::size_t> regionIndexAt(
    std::span<const TimeRange> regions,
    double timestamp_seconds);
void addRegion(ProjectState& state, double first_seconds, double second_seconds);
[[nodiscard]] bool removeRegionAt(ProjectState& state, double timestamp_seconds);

}  // namespace frame_extractor::gui
