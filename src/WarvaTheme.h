#pragma once
// Shared WARVA palette: teak, batik gold, jade, parchment.
#include <glm/glm.hpp>
namespace warva::ui_theme {
inline const glm::vec4 ink{.075f,.048f,.034f,1};
inline const glm::vec4 wood{.31f,.175f,.105f,1};
inline const glm::vec4 gold{.90f,.66f,.34f,1};
inline const glm::vec4 highlight{1.f,.87f,.58f,1};
inline const glm::vec4 dark{.095f,.17f,.14f,1};
inline const glm::vec4 card{.13f,.25f,.20f,1};
inline const glm::vec4 jade{.18f,.39f,.30f,1};
inline const glm::vec4 clay{.51f,.25f,.17f,1};
inline const glm::vec4 disabled{.22f,.23f,.19f,1};
inline const glm::vec4 cream{1.f,.96f,.84f,1};
inline const glm::vec4 muted{.84f,.83f,.70f,1};
inline const glm::vec4 danger{1.f,.51f,.40f,1};
inline const glm::vec4 good{.63f,.91f,.63f,1};
}

namespace warva::ui_theme {
inline const glm::vec4 paper{.961f,.906f,.788f,1},paperInk{.14f,.10f,.07f,1},paperMuted{.30f,.22f,.15f,1},paperButton{.85f,.765f,.61f,1},paperDisabled{.77f,.73f,.62f,1},paperEdge{.64f,.51f,.35f,1};
inline constexpr float captionPx=16,bodyPx=20,sectionPx=24,titlePx=32;
}
