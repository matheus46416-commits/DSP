#pragma once
#include <QSize>
#include <QRect>
constexpr QSize OverlaySize(280, 375);
// The resting silhouette fits inside this area in both facing directions.
// The rest of the window provides transparent room for animations and effects.
constexpr QRect RestingBounds(60, 75, 160, 219);

