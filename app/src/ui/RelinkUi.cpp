#include "ui/RelinkUi.h"
#include <imgui.h>
#include <algorithm>
#include <filesystem>
#include <string>
#include <vector>
#include "App.h"
#include "ui/FileDialogs.h"
#include "ui/Theme.h"
#include "ui/Widgets.h"

namespace fs = std::filesystem;

namespace stltvj
{
namespace
{
constexpr const char* kTitle = "Missing Files###relink";

std::vector< App::MissingFile > missing; // as when last looked
int picked = 0;

// Finds what it can and says so; the list again.
void Relink( App& app, Relinker& relinker )
{
	int relinked = app.RelinkClips( relinker );
	missing      = app.MissingFiles();
	int left     = 0;
	for( const App::MissingFile& file : missing )
		left += file.clips;
	if( relinked == 0 )
		app.SetStatus( "None of the missing files found there", true );
	else
		app.SetStatus( app.RelinkReport( relinker, relinked ) + ( left ? "; " + std::to_string( left ) + " still missing" : "" ), left > 0 );
	picked = 0;
}
}

void DrawRelinkWindow( App& app )
{
	if( app.showRelink )
	{
		app.showRelink = false;
		missing        = app.MissingFiles();
		picked         = 0;
		ImGui::OpenPopup( kTitle );
	}
	ImGui::SetNextWindowSize( ImVec2( Ui( 640 ), 0 ), ImGuiCond_Appearing );
	ImGui::SetNextWindowPos( ImGui::GetMainViewport()->GetCenter(), ImGuiCond_Appearing, ImVec2( 0.5f, 0.5f ) );
	if( !ImGui::BeginPopupModal( kTitle, nullptr, ImGuiWindowFlags_NoSavedSettings ) )
		return;

	int clips = 0;
	for( const App::MissingFile& file : missing )
		clips += file.clips;
	ImGui::PushFont( Fonts().bold );
	if( missing.empty() )
		ImGui::TextUnformatted( "Every clip finds its file." );
	else
		ImGui::Text( "%d %s not found (%d %s)", (int)missing.size(), missing.size() == 1 ? "file" : "files", clips, clips == 1 ? "clip" : "clips" );
	ImGui::PopFont();
	ImGui::TextColored( ImGui::ColorConvertU32ToFloat4( theme::TextDim ),
	                    "STLT already looked on the other disks (a disk that came back with another letter or name), in the\n"
	                    "composition's folder and in the folders below." );
	ImGui::Spacing();

	if( !missing.empty() )
	{
		// The list: the name, then where it was.
		ImGui::BeginChild( "##missing", ImVec2( 0, std::min( Ui( 240 ), ( ImGui::GetTextLineHeightWithSpacing() * 2 + Ui( 4 ) ) * missing.size() + Ui( 8 ) ) ),
		                   ImGuiChildFlags_Borders );
		for( int i = 0; i < (int)missing.size(); ++i )
		{
			const App::MissingFile& file = missing[ (size_t)i ];
			fs::path path                = fs::u8path( file.path );
			ImGui::PushID( i );
			std::string name = path.filename().u8string() + ( file.clips > 1 ? "  (" + std::to_string( file.clips ) + " clips)" : "" );
			if( ImGui::Selectable( name.c_str(), picked == i, ImGuiSelectableFlags_AllowDoubleClick ) )
				picked = i;
			ImGui::TextColored( ImGui::ColorConvertU32ToFloat4( theme::TextDim ), "  %s", path.parent_path().u8string().c_str() );
			ImGui::PopID();
		}
		ImGui::EndChild();
		ImGui::Spacing();
		if( ImGui::Button( "Locate It..." ) && picked < (int)missing.size() )
		{
			std::string from  = missing[ (size_t)picked ].path;
			std::string start = app.browserDirectory;
			ShowFileDialog( FileDialog::OpenMedia, start, [ &app, from ]( const std::vector< std::string >& paths ) {
				if( paths.empty() )
					return;
				Relinker relinker = app.MakeRelinker();
				relinker.Learn( from, paths[ 0 ] );
				Relink( app, relinker );
			} );
		}
		if( ImGui::IsItemHovered() )
			Tip( "Show where the file in the list is now: the others that were in the same folders follow." );
		ImGui::SameLine();
		if( ImGui::Button( "Search a Folder..." ) )
			ShowFileDialog( FileDialog::PickFolder, app.browserDirectory, [ &app ]( const std::vector< std::string >& paths ) {
				if( paths.empty() )
					return;
				app.AddMediaFolder( paths[ 0 ] );
				Relinker relinker = app.MakeRelinker();
				Relink( app, relinker );
			} );
		if( ImGui::IsItemHovered() )
			Tip( "Looks for the files by name in a folder and its subfolders, and remembers the folder for next time." );
		ImGui::SameLine();
		if( ImGui::Button( "Search Again" ) )
		{
			Relinker relinker = app.MakeRelinker();
			Relink( app, relinker );
		}
		if( ImGui::IsItemHovered() )
			Tip( "After plugging in a disk." );
	}

	ImGui::Spacing();
	ImGui::Separator();
	ImGui::Spacing();
	ImGui::TextUnformatted( "Folders searched for missing files" );
	ImGui::TextColored( ImGui::ColorConvertU32ToFloat4( theme::TextDim ), "Each time a composition opens, with their subfolders." );
	std::string removed;
	for( const std::string& folder : app.mediaFolders )
	{
		ImGui::PushID( folder.c_str() );
		if( ImGui::SmallButton( "x" ) )
			removed = folder;
		if( ImGui::IsItemHovered() )
			Tip( "Stop searching this folder" );
		ImGui::SameLine();
		ImGui::TextUnformatted( folder.c_str() );
		ImGui::PopID();
	}
	if( !removed.empty() )
		app.RemoveMediaFolder( removed );
	if( app.mediaFolders.empty() )
		ImGui::TextDisabled( "None yet." );
	if( ImGui::Button( "Add a Folder..." ) )
		ShowFileDialog( FileDialog::PickFolder, app.browserDirectory, [ &app ]( const std::vector< std::string >& paths ) {
			if( paths.empty() )
				return;
			app.AddMediaFolder( paths[ 0 ] );
			if( !missing.empty() )
			{
				Relinker relinker = app.MakeRelinker();
				Relink( app, relinker );
			}
		} );

	ImGui::Spacing();
	if( !missing.empty() )
		ImGui::TextColored( ImGui::ColorConvertU32ToFloat4( theme::TextDim ), "Save the composition to keep the files' new places." );
	if( ImGui::Button( "Close", ImVec2( Ui( 120 ), 0 ) ) || ImGui::IsKeyPressed( ImGuiKey_Escape ) )
		ImGui::CloseCurrentPopup();
	ImGui::EndPopup();
}
}
