// Tests for finding media files that moved: on another disk (a root), by what was learnt from one file, in a folder
// to search (subfolders too), and which of two files with the same name.
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <string>
#include "Relink.h"

using namespace stltvj;
namespace fs = std::filesystem;

static int failures = 0;

#define CHECK( condition )                                                                           \
	do                                                                                               \
	{                                                                                                \
		if( !( condition ) )                                                                         \
		{                                                                                            \
			std::fprintf( stderr, "%s:%d: CHECK failed: %s\n", __FILE__, __LINE__, #condition ); \
			++failures;                                                                              \
		}                                                                                            \
	} while( 0 )

static std::string Make( const fs::path& path )
{
	fs::create_directories( path.parent_path() );
	std::ofstream( path ) << "x";
	return path.u8string();
}

static bool Same( const std::string& a, const std::string& b )
{
	return fs::u8path( a ).lexically_normal() == fs::u8path( b ).lexically_normal();
}

int main()
{
	fs::path base = fs::temp_directory_path() / "stlt_relink_test";
	std::error_code ignored;
	fs::remove_all( base, ignored );
	std::string a  = Make( base / "diskF" / "vjing" / "2024" / "a.mov" );
	std::string b  = Make( base / "diskF" / "vjing" / "2024" / "b.mov" );
	std::string c1 = Make( base / "library" / "old" / "c.mov" );
	std::string c2 = Make( base / "library" / "show" / "loops" / "c.mov" );
	Make( base / "library" / ".hidden" / "d.mov" );

	// There: itself.
	{
		Relinker relinker;
		relinker.roots.clear();
		CHECK( relinker.Find( a ) == a );
		CHECK( relinker.Find( ( base / "nowhere" / "x.mov" ).u8string() ).empty() );
	}
	// The disk came back elsewhere: found on another root, and the others follow by what was learnt.
	{
		Relinker relinker;
		relinker.roots = { ( base / "diskF" ).u8string() };
		std::string gone = ( base / "diskD" / "vjing" / "2024" / "a.mov" ).u8string();
		CHECK( Same( relinker.Find( gone ), a ) );
		CHECK( relinker.Moves().size() == 1 );
		relinker.roots.clear(); // b only by the move learnt
		CHECK( Same( relinker.Find( ( base / "diskD" / "vjing" / "2024" / "b.mov" ).u8string() ), b ) );
		CHECK( relinker.Find( ( base / "diskD" / "vjing" / "2024" / "z.mov" ).u8string() ).empty() );
	}
	// The user located one: the others in the same folders follow.
	{
		Relinker relinker;
		relinker.roots.clear();
		relinker.Learn( "/Volumes/VJ/vjing/2024/a.mov", a );
		CHECK( Same( relinker.Find( "/Volumes/VJ/vjing/2024/b.mov" ), b ) );
	}
	// A folder to search, subfolders too: of two files with the same name, the one whose folders match more.
	{
		Relinker relinker( { ( base / "library" ).u8string() } );
		relinker.roots.clear();
		CHECK( Same( relinker.Find( "/elsewhere/show/loops/c.mov" ), c2 ) );
		CHECK( Same( relinker.Find( "/elsewhere/old/c.mov" ), c1 ) );
		CHECK( relinker.Find( "/elsewhere/d.mov" ).empty() ); // hidden folders are not searched
	}
	// The composition's folder: media copied next to it.
	{
		std::string copied = Make( base / "copy" / "media" / "e.mov" );
		Relinker relinker( {}, ( base / "copy" ).u8string() );
		CHECK( Same( relinker.Find( "/old/place/media/e.mov" ), copied ) );
	}
	fs::remove_all( base, ignored );
	if( failures )
		std::fprintf( stderr, "relink_test: %d failures\n", failures );
	else
		std::printf( "relink_test: all passed\n" );
	return failures ? 1 : 0;
}
