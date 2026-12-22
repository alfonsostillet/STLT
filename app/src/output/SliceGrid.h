#pragma once
#include <vector>
#include "output/AdvancedOutput.h"

namespace stltvj
{
// Many slices at once, laid out in the largest free part of the picture and of the screen (Advanced Output > Map >
// + Grid): a grid of columns x rows, a line of them, or a radial of wedges and rings.
struct SliceGridSpec
{
	enum class Type
	{
		Grid,
		Linear,
		Radial,
	};
	Type type     = Type::Grid;
	int columns   = 4, rows = 3; // Grid
	int count     = 8;           // Linear
	bool vertical = false;       // Linear: a column instead of a row
	int wedges    = 8, rings = 2; // Radial
	float gap     = 0;           // between slices, in pixels of the picture they are laid on
	// The shape: 0 fills the area (free); else width / height of each slice (Grid, Linear) or of the whole
	// (Radial: 1 a circle).
	float ratio = 0;
};

struct GridRect
{
	float x = 0, y = 0, w = 0, h = 0;
};

// The largest rectangle of a w x h picture that touches none of `taken` (each kept `margin` away). When it is
// smaller than `minShare` of the picture there is no free space worth it: the whole picture, and `found` false.
GridRect LargestFreeRect( float w, float h, const std::vector< GridRect >& taken, float margin, float minShare, bool* found = nullptr );
// The bounds of some points.
GridRect Bounds( const std::vector< Vec2 >& points );

// The shapes of the slices in `area`, in their order (left to right and top to bottom; a radial clockwise from the
// top, inner ring first): four corners (top-left, top-right, bottom-right, bottom-left) for a grid or line, the
// outline of each wedge for a radial.
std::vector< std::vector< Vec2 > > SliceGridShapes( const SliceGridSpec& spec, GridRect area );
}
