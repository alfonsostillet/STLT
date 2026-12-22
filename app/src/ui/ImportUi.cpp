#include "ui/ImportUi.h"
#include <imgui.h>
#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdio>
#include <filesystem>
#include <string>
#include <vector>
#include "App.h"
#include "ui/Theme.h"
#include "ui/Widgets.h"

namespace fs = std::filesystem;

namespace stltvj
{
namespace
{
constexpr const char* kTitle = "Import Files###importFiles";

// The files waiting for the answer, and the choices (kept from one import to the next).
struct Pending
{
	std::vector< std::string > paths;
	int layer     = 0; // where they were dropped (or the selected cell)
	int column    = 0;
	bool fromDrop = false; // start there; else from Layer 1, Column 1
	bool ask      = false; // open the window on the next frame
	int alreadyInDeck = 0;
	int StartLayer() const { return fromDrop ? layer : 0; }
	int StartColumn() const { return fromDrop ? column : 0; }
};
Pending pending;
ImportLayout layout = ImportLayout::Layers;
int spreadLayers    = 4;
int gridRows        = 4;
int gridColumns     = 5;
bool byColumns      = false;
bool sortByName     = false;

bool Occupied( const Composition& comp, int layer, int column )
{
	return layer >= 0 && layer < (int)comp.layers.size() && column >= 0 && column < (int)comp.layers[ layer ].clips.size()
	       && !comp.layers[ layer ].clips[ column ].Empty();
}

// A choice among buttons side by side, the chosen one lit; true when it changed.
bool Choice( int& value, const std::vector< const char* >& labels )
{
	bool changed = false;
	for( int k = 0; k < (int)labels.size(); ++k )
	{
		if( k > 0 )
			ImGui::SameLine( 0, Ui( 2 ) );
		bool on = value == k;
		if( on )
		{
			ImGui::PushStyleColor( ImGuiCol_Button, ImGui::ColorConvertU32ToFloat4( theme::Accent ) );
			ImGui::PushStyleColor( ImGuiCol_ButtonHovered, ImGui::ColorConvertU32ToFloat4( theme::Accent ) );
			ImGui::PushStyleColor( ImGuiCol_Text, ImGui::ColorConvertU32ToFloat4( theme::OnAccent ) );
		}
		if( ImGui::Button( labels[ k ] ) && value != k )
		{
			value   = k;
			changed = true;
		}
		if( on )
			ImGui::PopStyleColor( 3 );
	}
	return changed;
}

// The deck as it will be: the cells from the first layer and column, the files numbered where they go, the clips
// already there in grey (skipped). Higher layers on top, as on the deck.
void Preview( const Composition& comp, const std::vector< std::pair< int, int > >& cells )
{
	int maxLayer = pending.StartLayer(), maxColumn = pending.StartColumn();
	for( const auto& [ l, c ] : cells )
		if( l >= 0 )
		{
			maxLayer  = std::max( maxLayer, l );
			maxColumn = std::max( maxColumn, c );
		}
	int rows = maxLayer - pending.StartLayer() + 1, cols = maxColumn - pending.StartColumn() + 1;
	float width  = ImGui::GetContentRegionAvail().x;
	float label  = Ui( 26 );
	float cell   = std::clamp( ( width - label ) / (float)cols, Ui( 6 ), Ui( 30 ) );
	float height = cell * 0.62f;
	float shownH = std::min( height * rows, Ui( 260 ) );
	ImGui::BeginChild( "##preview", ImVec2( 0, shownH + Ui( 4 ) ), ImGuiChildFlags_None, ImGuiWindowFlags_HorizontalScrollbar );
	ImDrawList* draw = ImGui::GetWindowDrawList();
	ImVec2 at        = ImGui::GetCursorScreenPos();
	std::vector< int > order( (size_t)rows * cols, 0 );
	for( size_t i = 0; i < cells.size(); ++i )
		if( cells[ i ].first >= 0 )
			order[ (size_t)( cells[ i ].first - pending.StartLayer() ) * cols + ( cells[ i ].second - pending.StartColumn() ) ] = (int)i + 1;
	bool numbers = cell >= Ui( 16 );
	for( int r = 0; r < rows; ++r )
	{
		int layer = pending.StartLayer() + r;
		float y   = at.y + ( rows - 1 - r ) * height; // higher layers on top
		char name[ 16 ];
		std::snprintf( name, sizeof( name ), "L%d", layer + 1 );
		draw->AddText( ImVec2( at.x, y + ( height - ImGui::GetTextLineHeight() ) * 0.5f ),
		               layer < (int)comp.layers.size() ? theme::TextDim : theme::Queued, name );
		for( int c = 0; c < cols; ++c )
		{
			ImVec2 a( at.x + label + c * cell, y ), b( a.x + cell - Ui( 1 ), y + height - Ui( 1 ) );
			int file = order[ (size_t)r * cols + c ];
			if( file > 0 )
			{
				draw->AddRectFilled( a, b, theme::AccentDim );
				if( numbers )
				{
					std::string n = std::to_string( file );
					ImVec2 t      = ImGui::CalcTextSize( n.c_str() );
					draw->AddText( ImVec2( ( a.x + b.x - t.x ) * 0.5f, ( a.y + b.y - t.y ) * 0.5f ), theme::Text, n.c_str() );
				}
			}
			else if( Occupied( comp, layer, pending.StartColumn() + c ) )
				draw->AddRectFilled( a, b, theme::Edge );
			else
				draw->AddRect( a, b, theme::Line );
		}
	}
	ImGui::Dummy( ImVec2( label + cols * cell, rows * height ) );
	ImGui::EndChild();
}
}

void AskImport( App& app, int layer, int column, const std::vector< std::string >& paths, int alreadyInDeck )
{
	pending.alreadyInDeck = alreadyInDeck;
	pending.paths  = paths;
	pending.layer  = std::max( layer, 0 );
	pending.column = std::max( column, 0 );
	pending.fromDrop = false; // from the first cell unless asked
	pending.ask      = true;
	int count        = (int)paths.size();
	// The layers there are: a grid and the spread use them all (no new ones unless asked), with as many columns as
	// that takes. With no layers yet, a grid about 4:3, wider than tall.
	int existing = (int)app.composition.layers.size();
	if( existing > 0 )
	{
		gridRows    = std::min( existing, count );
		gridColumns = std::max( 1, ( count + gridRows - 1 ) / gridRows );
	}
	else
	{
		gridColumns = std::max( 1, (int)std::ceil( std::sqrt( count * 4.0 / 3.0 ) ) );
		gridRows    = std::max( 1, ( count + gridColumns - 1 ) / gridColumns );
	}
	spreadLayers = std::clamp( existing > 0 ? existing : spreadLayers, 1, count );
}

void DrawImportDialog( App& app )
{
	if( pending.ask )
	{
		ImGui::OpenPopup( kTitle );
		pending.ask = false;
	}
	ImGui::SetNextWindowSize( ImVec2( Ui( 520 ), 0 ), ImGuiCond_Appearing );
	ImGui::SetNextWindowPos( ImGui::GetMainViewport()->GetCenter(), ImGuiCond_Appearing, ImVec2( 0.5f, 0.5f ) );
	if( !ImGui::BeginPopupModal( kTitle, nullptr, ImGuiWindowFlags_NoSavedSettings ) )
		return;
	Composition& comp = app.composition;
	int count         = (int)pending.paths.size();
	ImGui::PushFont( Fonts().bold );
	ImGui::Text( "%d files", count );
	ImGui::PopFont();
	ImGui::SameLine();
	ImGui::TextColored( ImGui::ColorConvertU32ToFloat4( theme::TextDim ), "Cells with a clip are skipped." );
	if( pending.alreadyInDeck > 0 )
		ImGui::TextColored( ImGui::ColorConvertU32ToFloat4( theme::Warning ), "%d %s already in this deck: not added again.", pending.alreadyInDeck,
		                    pending.alreadyInDeck == 1 ? "file is" : "files are" );
	ImGui::Spacing();

	// Where they start: the first cell, or where they were dropped.
	ImGui::AlignTextToFramePadding();
	ImGui::TextUnformatted( "Start at" );
	ImGui::SameLine( Ui( 90 ) );
	{
		char dropped[ 64 ];
		std::snprintf( dropped, sizeof( dropped ), "Where dropped: Layer %d, Column %d", pending.layer + 1, pending.column + 1 );
		int start = pending.fromDrop ? 1 : 0;
		bool elsewhere = pending.layer != 0 || pending.column != 0;
		if( elsewhere ? Choice( start, { "Layer 1, Column 1", dropped } ) : Choice( start, { "Layer 1, Column 1" } ) )
			pending.fromDrop = start == 1;
	}

	int mode = (int)layout;
	ImGui::AlignTextToFramePadding();
	ImGui::TextUnformatted( "Put them" );
	ImGui::SameLine( Ui( 90 ) );
	if( Choice( mode, { "On one layer", "Spread on layers", "In a grid" } ) )
		layout = (ImportLayout)mode;

	int rows = 1, cols = 0;
	if( layout == ImportLayout::Layers )
	{
		ImGui::AlignTextToFramePadding();
		ImGui::TextUnformatted( "Layers" );
		ImGui::SameLine( Ui( 90 ) );
		ImGui::SetNextItemWidth( Ui( 110 ) );
		if( ImGui::InputInt( "##layers", &spreadLayers ) )
			spreadLayers = std::clamp( spreadLayers, 1, std::max( count, 1 ) );
		rows = spreadLayers;
	}
	else if( layout == ImportLayout::Grid )
	{
		ImGui::AlignTextToFramePadding();
		ImGui::TextUnformatted( "Grid" );
		ImGui::SameLine( Ui( 90 ) );
		ImGui::SetNextItemWidth( Ui( 110 ) );
		if( ImGui::InputInt( "##rows", &gridRows ) )
			gridRows = std::clamp( gridRows, 1, 256 );
		ImGui::SameLine();
		ImGui::TextUnformatted( "rows (layers)  x" );
		ImGui::SameLine();
		ImGui::SetNextItemWidth( Ui( 110 ) );
		if( ImGui::InputInt( "##columns", &gridColumns ) )
			gridColumns = std::clamp( gridColumns, 1, 1024 );
		ImGui::SameLine();
		ImGui::TextUnformatted( "columns" );
		rows = gridRows;
		cols = gridColumns;
	}
	if( layout != ImportLayout::OneLayer )
	{
		int order = byColumns ? 1 : 0;
		ImGui::AlignTextToFramePadding();
		ImGui::TextUnformatted( "Fill" );
		ImGui::SameLine( Ui( 90 ) );
		if( Choice( order, { "By rows", "By columns" } ) )
			byColumns = order == 1;
		if( ImGui::IsItemHovered( ImGuiHoveredFlags_DelayNormal ) )
			Tip( "By rows: a layer's cells left to right, then the next layer.\nBy columns: a column's cells up the layers, then the next column." );
	}
	ImGui::AlignTextToFramePadding();
	ImGui::TextUnformatted( "Order" );
	ImGui::SameLine( Ui( 90 ) );
	int sorted = sortByName ? 1 : 0;
	if( Choice( sorted, { "As they came", "By name" } ) )
		sortByName = sorted == 1;
	if( ImGui::IsItemHovered( ImGuiHoveredFlags_DelayNormal ) )
		Tip( "As they came: the order of the selection, as the system gives it. By name: A to Z, with 2 before 10." );

	std::vector< std::string > paths = pending.paths;
	if( sortByName )
		std::stable_sort( paths.begin(), paths.end(), []( const std::string& a, const std::string& b ) {
			// Natural order: numbers by value, the rest without case.
			std::string x = fs::u8path( a ).filename().u8string(), y = fs::u8path( b ).filename().u8string();
			size_t i = 0, j = 0;
			while( i < x.size() && j < y.size() )
			{
				if( std::isdigit( (unsigned char)x[ i ] ) && std::isdigit( (unsigned char)y[ j ] ) )
				{
					size_t i2 = i, j2 = j;
					while( i2 < x.size() && std::isdigit( (unsigned char)x[ i2 ] ) )
						++i2;
					while( j2 < y.size() && std::isdigit( (unsigned char)y[ j2 ] ) )
						++j2;
					std::string nx = x.substr( i, i2 - i ), ny = y.substr( j, j2 - j );
					nx.erase( 0, std::min( nx.find_first_not_of( '0' ), nx.size() - 1 ) );
					ny.erase( 0, std::min( ny.find_first_not_of( '0' ), ny.size() - 1 ) );
					if( nx.size() != ny.size() )
						return nx.size() < ny.size();
					if( nx != ny )
						return nx < ny;
					i = i2;
					j = j2;
					continue;
				}
				int cx = std::tolower( (unsigned char)x[ i ] ), cy = std::tolower( (unsigned char)y[ j ] );
				if( cx != cy )
					return cx < cy;
				++i;
				++j;
			}
			return x.size() - i < y.size() - j;
		} );

	auto cells = ImportCells( count, pending.StartLayer(), pending.StartColumn(), layout, rows, cols, byColumns,
	                          [ & ]( int l, int c ) { return Occupied( comp, l, c ); } );
	int left = 0, newLayers = 0, lastColumn = 0;
	for( const auto& [ l, c ] : cells )
	{
		if( l < 0 )
			++left;
		else
		{
			newLayers  = std::max( newLayers, l + 1 - (int)comp.layers.size() );
			lastColumn = std::max( lastColumn, c );
		}
	}
	ImGui::Spacing();
	Preview( comp, cells );
	if( left > 0 )
		ImGui::TextColored( ImGui::ColorConvertU32ToFloat4( theme::Warning ), "%d %s not fit in the grid and will be left out.", left,
		                    left == 1 ? "file does" : "files do" );
	if( layout == ImportLayout::Grid && lastColumn + 1 - pending.StartColumn() > cols )
		ImGui::TextColored( ImGui::ColorConvertU32ToFloat4( theme::TextDim ), "%d columns instead of %d: cells with a clip leave too little room.",
		                    lastColumn + 1 - pending.StartColumn(), cols );
	if( newLayers > 0 )
		ImGui::TextColored( ImGui::ColorConvertU32ToFloat4( theme::Queued ), "%d new %s added.", newLayers, newLayers == 1 ? "layer is" : "layers are" );
	if( lastColumn + 1 > comp.ColumnCount() )
		ImGui::TextColored( ImGui::ColorConvertU32ToFloat4( theme::TextDim ), "Columns are added up to %d.", lastColumn + 1 );

	ImGui::Separator();
	bool import = ImGui::Button( "Import", ImVec2( Ui( 110 ), 0 ) ) || ImGui::IsKeyPressed( ImGuiKey_Enter, false );
	ImGui::SameLine();
	bool cancel = ImGui::Button( "Cancel", ImVec2( Ui( 110 ), 0 ) ) || ImGui::IsKeyPressed( ImGuiKey_Escape, false );
	if( import )
	{
		int loaded = 0;
		for( size_t i = 0; i < cells.size(); ++i )
			if( cells[ i ].first >= 0 )
			{
				app.LoadClip( cells[ i ].first, cells[ i ].second, paths[ i ] );
				++loaded;
			}
		app.SetStatus( "Imported " + std::to_string( loaded ) + " files" + ( left > 0 ? " (" + std::to_string( left ) + " left out)" : "" ) );
	}
	if( import || cancel )
	{
		pending.paths.clear();
		ImGui::CloseCurrentPopup();
	}
	ImGui::EndPopup();
}
}
