#pragma once

namespace warva::shift_ui {
enum class Panel { None, Kitchen, Parking, Shift };

struct Rect {
    float x, y, right, bottom;
    bool contains(float px, float py) const {
        return px >= x && px <= right && py >= y && py <= bottom;
    }
};

inline constexpr Rect top{16, 14, 1264, 68};
inline constexpr Rect bottom{16, 660, 1264, 706};
inline constexpr Rect kitchen{26, 667, 184, 699};
inline constexpr Rect parkingTab{194, 667, 352, 699};
inline constexpr Rect shift{362, 667, 496, 699};
inline constexpr Rect drawer{16, 465, 340, 650};
inline constexpr Rect dismiss{296, 473, 330, 502};
inline constexpr Rect parkingPolicy{28, 608, 328, 638};
} // namespace warva::shift_ui
