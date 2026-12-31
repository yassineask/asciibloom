#pragma once
// Save changes, then run bash render.sh preview to see the new look.
constexpr int HERO_SHADE = 0;       // 0 raspberry, 1 peach, 2 orchid
constexpr int FALLING_PETALS = 28;  // Background petals, separate from rose layers
constexpr float FLOWER_LIGHT = 1.0f; // Brightness of the upper scene, including wings
constexpr float CODE_LIGHT = 0.74f;  // Brightness of the scrolling text

static_assert(HERO_SHADE >= 0 && HERO_SHADE <= 2, "Use 0, 1 or 2 for HERO_SHADE");
static_assert(FALLING_PETALS >= 0 && FALLING_PETALS <= 200, "Use 0 to 200 petals");
static_assert(FLOWER_LIGHT >= 0 && FLOWER_LIGHT <= 2, "Use a brightness from 0 to 2");
static_assert(CODE_LIGHT >= 0 && CODE_LIGHT <= 1, "Use a code brightness from 0 to 1");
