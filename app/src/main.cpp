// STLT: live HAP playback with dockable panels.
//   STLT [--fresh] [--clip LAYER,COLUMN,PATH]... [--source LAYER,COLUMN,EFFECT-ID]...
//           [--fx comp|layer:L|clip:L,C=EFFECT-ID]... [--launch LAYER,COLUMN]... [--list-effects] [--check-isf [FOLDER]]
//           [--output-setup FILE.json|AdvancedOutput.xml] [--advanced-output input|output] [--osc PORT]
//           [--size WxH] [--capture FILE.bmp [--frames N]] [COMPOSITION.stltvj]
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>
#include "App.h"
#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <shellapi.h>
#endif

int main( int argc, char** argv )
{
#ifdef _WIN32
	// The arguments in UTF-8: Windows gives main them in the local code page, which mangles a file name with
	// letters outside it (a project double-clicked in Explorer).
	std::vector< std::string > wide;
	std::vector< char* > utf8;
	if( LPWSTR* list = CommandLineToArgvW( GetCommandLineW(), &argc ) )
	{
		for( int i = 0; i < argc; ++i )
		{
			int bytes = WideCharToMultiByte( CP_UTF8, 0, list[ i ], -1, nullptr, 0, nullptr, nullptr );
			std::string arg( bytes > 0 ? bytes - 1 : 0, '\0' );
			if( bytes > 1 )
				WideCharToMultiByte( CP_UTF8, 0, list[ i ], -1, arg.data(), bytes, nullptr, nullptr );
			wide.push_back( std::move( arg ) );
		}
		LocalFree( list );
		for( std::string& arg : wide )
			utf8.push_back( arg.data() );
		utf8.push_back( nullptr );
		argv = utf8.data();
	}
#endif
	stltvj::LaunchOptions options;
	for( int i = 1; i < argc; ++i )
	{
		std::string arg = argv[ i ];
		bool hasValue   = i + 1 < argc;
		if( arg == "--fresh" )
			options.fresh = true;
		else if( arg == "--list-effects" )
			options.listEffects = true;
		else if( arg == "--check-isf" )
		{
			options.checkIsf = true;
			if( hasValue && argv[ i + 1 ][ 0 ] != '-' )
				options.isfFolder = argv[ ++i ];
		}
		else if( arg == "--output-setup" && hasValue )
			options.outputSetup = argv[ ++i ];
		else if( arg == "--advanced-output" && hasValue )
			options.advancedOutputTab = std::strcmp( argv[ ++i ], "output" ) == 0 ? 1 : 0;
		else if( arg == "--capture" && hasValue )
			options.capturePath = argv[ ++i ];
		else if( arg == "--capture-composition" )
			options.captureComposition = true;
		else if( arg == "--capture-screen" && hasValue )
			options.captureScreen = std::max( 1, std::atoi( argv[ ++i ] ) );
		else if( arg == "--frames" && hasValue )
			options.captureFrames = std::max( 1, std::atoi( argv[ ++i ] ) );
		else if( arg == "--osc" && hasValue )
			options.oscPort = std::clamp( std::atoi( argv[ ++i ] ), 0, 65535 );
		else if( arg == "--size" && hasValue )
			std::sscanf( argv[ ++i ], "%dx%d", &options.width, &options.height );
		else if( ( arg == "--clip" || arg == "--place" ) && hasValue )
		{
			bool launch       = arg == "--clip"; // --place puts it in its cell without launching it
			std::string value = argv[ ++i ];
			int layer = 0, column = 0, consumed = 0;
			if( std::sscanf( value.c_str(), "%d,%d,%n", &layer, &column, &consumed ) == 2 && consumed > 0 && layer > 0 && column > 0 )
				options.clips.push_back( { layer, column, value.substr( (size_t)consumed ), launch } );
			else
				std::fprintf( stderr, "Ignoring %s %s (expected LAYER,COLUMN,PATH)\n", arg.c_str(), value.c_str() );
		}
		else if( arg == "--link-track" && hasValue )
		{
			// LAYER,COLUMN,ARTIST - TITLE: the clip there is linked to that Traktor track (NIMS PRO LINK; for tests).
			std::string value = argv[ ++i ];
			int layer = 0, column = 0, consumed = 0;
			if( std::sscanf( value.c_str(), "%d,%d,%n", &layer, &column, &consumed ) == 2 && consumed > 0 && layer > 0 && column > 0 )
				options.trackLinks.push_back( { layer, column, value.substr( (size_t)consumed ) } );
			else
				std::fprintf( stderr, "Ignoring --link-track %s (expected LAYER,COLUMN,ARTIST - TITLE)\n", value.c_str() );
		}
		else if( arg == "--source" && hasValue )
		{
			std::string value = argv[ ++i ];
			int layer = 0, column = 0, consumed = 0;
			if( std::sscanf( value.c_str(), "%d,%d,%n", &layer, &column, &consumed ) == 2 && consumed > 0 && layer > 0 && column > 0 )
				options.sources.push_back( { layer, column, value.substr( (size_t)consumed ) } );
			else
				std::fprintf( stderr, "Ignoring --source %s (expected LAYER,COLUMN,EFFECT-ID)\n", value.c_str() );
		}
		else if( arg == "--control-at" && hasValue )
		{
			std::string value = argv[ ++i ];
			int frame = 0, consumed = 0;
			if( std::sscanf( value.c_str(), "%d,%n", &frame, &consumed ) == 1 && consumed > 0 && frame > 0 && value[ consumed ] == '/' )
				options.controlsAt.push_back( { frame, value.substr( (size_t)consumed ) } );
			else
				std::fprintf( stderr, "Ignoring --control-at %s (expected FRAME,/ADDRESS)\n", value.c_str() );
		}
		else if( arg == "--launch" && hasValue )
		{
			int layer = 0, column = 0;
			if( std::sscanf( argv[ ++i ], "%d,%d", &layer, &column ) == 2 )
				options.launches.push_back( { layer, column } );
		}
		else if( arg == "--drop" && hasValue )
			options.drops.push_back( argv[ ++i ] );
		else if( arg == "--fx" && hasValue )
		{
			std::string value = argv[ ++i ];
			size_t equals     = value.find( '=' );
			if( equals == std::string::npos )
				std::fprintf( stderr, "Ignoring --fx %s (expected SCOPE=EFFECT-ID)\n", value.c_str() );
			else
				options.effects.push_back( { value.substr( 0, equals ), value.substr( equals + 1 ) } );
		}
		else if( !arg.empty() && arg[ 0 ] != '-' && options.composition.empty() )
			options.composition = arg; // a composition to open (a .stltvj double-clicked in Explorer or Finder)
		else
			std::fprintf( stderr, "Unknown argument %s\n", arg.c_str() );
	}

	stltvj::App app;
	if( !app.Init( options ) )
	{
		app.Shutdown();
		return 1;
	}
	if( options.checkIsf )
	{
		int failed = app.CheckIsf();
		app.Shutdown();
		return failed ? 1 : 0;
	}
	app.Run();
	app.Shutdown();
	return 0;
}
