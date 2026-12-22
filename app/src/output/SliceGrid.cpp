#include "output/SliceGrid.h"
#include <algorithm>
#include <cmath>

namespace stltvj
{
namespace
{
constexpr float kPi = 3.14159265358979f;
}

GridRect Bounds( const std::vector< Vec2 >& points )
{
	if( points.empty() )
		return {};
	float minX = points[ 0 ].x, minY = points[ 0 ].y, maxX = minX, maxY = minY;
	for( Vec2 p : points )
	{
		minX = std::min( minX, p.x );
		minY = std::min( minY, p.y );
		maxX = std::max( maxX, p.x );
		maxY = std::max( maxY, p.y );
	}
	return { minX, minY, maxX - minX, maxY - minY };
}

GridRect LargestFreeRect( float w, float h, const std::vector< GridRect >& taken, float margin, float minShare, bool* found )
{
	// The picture's own rectangles, grown by the margin and kept inside it.
	std::vector< GridRect > blocks;
	for( const GridRect& t : taken )
	{
		float x0 = std::clamp( t.x - margin, 0.0f, w ), x1 = std::clamp( t.x + t.w + margin, 0.0f, w );
		float y0 = std::clamp( t.y - margin, 0.0f, h ), y1 = std::clamp( t.y + t.h + margin, 0.0f, h );
		if( x1 > x0 && y1 > y0 )
			blocks.push_back( { x0, y0, x1 - x0, y1 - y0 } );
	}
	// The best rectangle has its top and bottom on the picture's edges or on a block's: for each such band, the
	// widest gap between the blocks that cross it.
	std::vector< float > ys = { 0, h };
	for( const GridRect& b : blocks )
	{
		ys.push_back( b.y );
		ys.push_back( b.y + b.h );
	}
	std::sort( ys.begin(), ys.end() );
	ys.erase( std::unique( ys.begin(), ys.end() ), ys.end() );
	GridRect best;
	float bestArea = 0;
	std::vector< std::pair< float, float > > spans;
	for( size_t a = 0; a < ys.size(); ++a )
		for( size_t b = a + 1; b < ys.size(); ++b )
		{
			float top = ys[ a ], bottom = ys[ b ];
			spans.clear();
			for( const GridRect& r : blocks )
				if( r.y < bottom && r.y + r.h > top )
					spans.push_back( { r.x, r.x + r.w } );
			std::sort( spans.begin(), spans.end() );
			float x = 0;
			auto consider = [ & ]( float from, float to ) {
				float area = ( to - from ) * ( bottom - top );
				if( to > from && area > bestArea )
				{
					bestArea = area;
					best     = { from, top, to - from, bottom - top };
				}
			};
			for( const auto& [ x0, x1 ] : spans )
			{
				consider( x, x0 );
				x = std::max( x, x1 );
			}
			consider( x, w );
		}
	bool ok = bestArea >= minShare * w * h && bestArea > 0;
	if( found )
		*found = ok;
	return ok ? best : GridRect{ 0, 0, w, h };
}

std::vector< std::vector< Vec2 > > SliceGridShapes( const SliceGridSpec& spec, GridRect area )
{
	std::vector< std::vector< Vec2 > > shapes;
	float gap = std::max( spec.gap, 0.0f );
	if( spec.type == SliceGridSpec::Type::Radial )
	{
		int wedges = std::clamp( spec.wedges, 2, 256 ), rings = std::clamp( spec.rings, 1, 64 );
		float bw = area.w, bh = area.h;
		if( spec.ratio > 0 )
		{
			bw = std::min( area.w, area.h * spec.ratio );
			bh = bw / spec.ratio;
		}
		Vec2 c{ area.x + area.w * 0.5f, area.y + area.h * 0.5f };
		float rx = bw * 0.5f, ry = bh * 0.5f, rmin = std::max( std::min( rx, ry ), 1.0f );
		float slice = 2 * kPi / wedges;
		int steps   = std::max( 2, (int)std::ceil( 64.0f / wedges ) );
		auto at = [ & ]( float t, float angle ) { return Vec2{ c.x + std::cos( angle ) * rx * t, c.y + std::sin( angle ) * ry * t }; };
		// The angle a side moves in by, at radius t, for half the gap.
		auto inset = [ & ]( float t ) { return std::min( gap * 0.5f / std::max( t * rmin, 1.0f ), slice * 0.45f ); };
		float gapT = gap / rmin;
		for( int k = 0; k < rings; ++k )
			for( int j = 0; j < wedges; ++j )
			{
				float t0 = (float)k / rings + ( k > 0 ? gapT * 0.5f : 0 ), t1 = (float)( k + 1 ) / rings - ( k + 1 < rings ? gapT * 0.5f : 0 );
				t1       = std::max( t1, t0 + 0.001f );
				float a0 = -kPi / 2 + slice * j, a1 = a0 + slice;
				std::vector< Vec2 > points;
				for( int s = 0; s <= steps; ++s ) // outer arc, clockwise
				{
					float d = inset( t1 );
					points.push_back( at( t1, a0 + d + ( a1 - a0 - 2 * d ) * s / steps ) );
				}
				if( k == 0 && t0 <= 0.0001f )
				{
					// The centre: one point, moved out along the wedge's middle so the gap shows between wedges.
					float half = slice * 0.5f;
					float out  = gap > 0 ? std::min( gap * 0.5f / std::max( std::sin( half ), 0.05f ) / rmin, t1 * 0.5f ) : 0;
					points.push_back( at( out, a0 + half ) );
				}
				else
					for( int s = steps; s >= 0; --s ) // inner arc, back
					{
						float d = inset( t0 );
						points.push_back( at( t0, a0 + d + ( a1 - a0 - 2 * d ) * s / steps ) );
					}
				shapes.push_back( points );
			}
		return shapes;
	}

	int cols = 1, rows = 1;
	if( spec.type == SliceGridSpec::Type::Grid )
	{
		cols = std::clamp( spec.columns, 1, 256 );
		rows = std::clamp( spec.rows, 1, 256 );
	}
	else if( spec.vertical )
		rows = std::clamp( spec.count, 1, 256 );
	else
		cols = std::clamp( spec.count, 1, 256 );
	float cellW = std::max( ( area.w - gap * ( cols - 1 ) ) / cols, 1.0f );
	float cellH = std::max( ( area.h - gap * ( rows - 1 ) ) / rows, 1.0f );
	if( spec.ratio > 0 )
	{
		cellW = std::min( cellW, cellH * spec.ratio );
		cellH = cellW / spec.ratio;
	}
	float totalW = cellW * cols + gap * ( cols - 1 ), totalH = cellH * rows + gap * ( rows - 1 );
	float x0 = area.x + ( area.w - totalW ) * 0.5f, y0 = area.y + ( area.h - totalH ) * 0.5f;
	for( int r = 0; r < rows; ++r )
		for( int c = 0; c < cols; ++c )
		{
			float x = x0 + c * ( cellW + gap ), y = y0 + r * ( cellH + gap );
			shapes.push_back( { { x, y }, { x + cellW, y }, { x + cellW, y + cellH }, { x, y + cellH } } );
		}
	return shapes;
}
}
