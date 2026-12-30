#pragma once
#include "Model.h"
#include <memory>
#include <string>
#include <vector>
// Portable little-endian state format. Parameters are stored by name and unchanged steps are
// omitted, so files stay small and remain readable when parameters are added later.
namespace qp::io {
using Bytes = std::vector<uint8_t>;
struct State { Project project; std::array<std::unique_ptr<Project>, kScenes> scenes; std::array<std::string, kScenes> sceneNames; int sceneMode = 1, sceneBars = 4; std::string presetName; };
Bytes save(const State&);
bool load(const Bytes&, State&);        // leaves the target untouched on failure
Bytes saveProject(const Project&);
bool loadProject(const Bytes&, Project&);
}
