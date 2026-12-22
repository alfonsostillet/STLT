#pragma once
#include <algorithm>
#include <string>
#include <vector>

namespace stltvj
{
class App;

// More than this many files dropped or opened at once ask how to lay them out on the deck.
constexpr int kImportAskAbove = 10;

// Many files at once: a window asks how to lay them out (all on one layer, spread over some layers, or a grid of
// rows and columns, filled by rows or by columns), from Layer 1, Column 1 (or from `layer` and `column`, where they
// were dropped, if chosen), skipping the cells that already hold a clip and adding the layers that are missing. The files keep the order they came in (or by name).
// `alreadyInDeck`: files left out because the deck on show has them already (the window says so).
void AskImport( App& app, int layer, int column, const std::vector< std::string >& paths, int alreadyInDeck = 0 );
void DrawImportDialog( App& app );

// Where each file goes (layer, column), in the files' order; {-1, -1} for a file that does not fit.
// `occupied( layer, column )` says whether a cell already holds a clip.
enum class ImportLayout
{
	OneLayer,
	Layers, // spread over `rows` layers, as many columns as needed
	Grid,   // rows x columns
};
template< typename Occupied >
std::vector< std::pair< int, int > > ImportCells( int count, int layer, int column, ImportLayout layout, int rows, int columns, bool byColumns, Occupied occupied )
{
	std::vector< std::pair< int, int > > cells( (size_t)count, { -1, -1 } );
	if( count <= 0 )
		return cells;
	if( layout == ImportLayout::OneLayer )
	{
		rows      = 1;
		byColumns = false;
	}
	rows = rows < 1 ? 1 : rows;
	// One layer and spread: as many columns as it takes for every file. A grid: as set, and when cells with a clip
	// leave too little room, columns are added on the right until every file has a cell (never layers).
	bool grows = true;
	int cols   = layout != ImportLayout::Grid ? ( count + rows - 1 ) / rows : ( columns < 1 ? 1 : columns );
	for( ;; )
	{
		int placed = 0;
		std::fill( cells.begin(), cells.end(), std::pair< int, int >( -1, -1 ) );
		int outer = byColumns ? cols : rows, inner = byColumns ? rows : cols;
		for( int a = 0; a < outer && placed < count; ++a )
			for( int b = 0; b < inner && placed < count; ++b )
			{
				int r = byColumns ? b : a, c = byColumns ? a : b;
				if( !occupied( layer + r, column + c ) )
					cells[ (size_t)placed++ ] = { layer + r, column + c };
			}
		if( placed == count || !grows || cols > count * 4 + 64 )
			break;
		++cols;
	}
	return cells;
}
}
