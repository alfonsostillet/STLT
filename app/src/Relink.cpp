#include "Relink.h"

#include <algorithm>
#include <cctype>
#include <cstdlib>
#include <filesystem>
#include <system_error>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#endif

namespace fs = std::filesystem;

namespace stltvj
{
namespace
{
// Windows' and macOS's disks ignore case: names match whatever their case.
std::string Folded( std::string text )
{
#if defined( _WIN32 ) || defined( __APPLE__ )
	for( char& c : text )
		c = (char)std::tolower( (unsigned char)c );
#endif
	return text;
}

std::string Lower( std::string text )
{
	for( char& c : text )
		c = (char)std::tolower( (unsigned char)c );
	return text;
}

// A path's parts: its root ("D:\", "/") and then its folders and name. Both slashes count, on every system, so a
// Windows composition read elsewhere splits too.
std::vector< std::string > Parts( const std::string& path )
{
	std::vector< std::string > parts;
	std::string current;
	size_t i = 0;
	if( path.size() >= 2 && std::isalpha( (unsigned char)path[ 0 ] ) && path[ 1 ] == ':' )
	{
#ifdef _WIN32
		parts.push_back( path.substr( 0, 2 ) + "\\" ); // "D:\", not "D:" (the folder in use on D:)
#else
		parts.push_back( path.substr( 0, 2 ) + "/" );
#endif
		i = 2;
	}
	else if( !path.empty() && ( path[ 0 ] == '/' || path[ 0 ] == '\\' ) )
		parts.push_back( "/" );
	for( ; i < path.size(); ++i )
	{
		char c = path[ i ];
		if( c == '/' || c == '\\' )
		{
			if( !current.empty() && current != "." )
				parts.push_back( current );
			current.clear();
		}
		else
			current += c;
	}
	if( !current.empty() && current != "." )
		parts.push_back( current );
	return parts;
}

std::string Joined( const std::string& root, const std::vector< std::string >& parts, size_t from )
{
	fs::path path = fs::u8path( root );
	for( size_t i = from; i < parts.size(); ++i )
		path /= fs::u8path( parts[ i ] );
	return path.u8string();
}

// How many of the last parts match.
size_t SameEnd( const std::vector< std::string >& a, const std::vector< std::string >& b )
{
	size_t n = 0;
	while( n < a.size() && n < b.size() && Folded( a[ a.size() - 1 - n ] ) == Folded( b[ b.size() - 1 - n ] ) )
		++n;
	return n;
}

std::string Home()
{
#ifdef _WIN32
	const char* home = std::getenv( "USERPROFILE" );
#else
	const char* home = std::getenv( "HOME" );
#endif
	return home ? home : "";
}

void AddFolders( std::vector< std::string >& roots, const fs::path& folder, int depth )
{
	std::error_code error;
	for( fs::directory_iterator it( folder, fs::directory_options::skip_permission_denied, error ), end; !error && it != end; it.increment( error ) )
		if( it->is_directory( error ) )
		{
			roots.push_back( it->path().u8string() );
			if( depth > 1 )
				AddFolders( roots, it->path(), depth - 1 );
		}
}

// The disks: on Windows each letter but A and B; on macOS those under /Volumes; on Linux those under /media and
// /mnt. And the startup disk.
std::vector< std::string > SystemRoots()
{
	std::vector< std::string > roots;
#ifdef _WIN32
	SetErrorMode( SEM_FAILCRITICALERRORS ); // an empty card reader: no "insert a disk" box
	DWORD drives = GetLogicalDrives();
	for( int letter = 2; letter < 26; ++letter )
		if( drives & ( 1u << letter ) )
			roots.push_back( std::string( 1, (char)( 'A' + letter ) ) + ":\\" );
#elif defined( __APPLE__ )
	AddFolders( roots, "/Volumes", 1 );
	roots.push_back( "/" );
#else
	AddFolders( roots, "/media", 2 );
	AddFolders( roots, "/run/media", 2 );
	AddFolders( roots, "/mnt", 1 );
	roots.push_back( "/" );
#endif
	return roots;
}
}

bool FileThere( const std::string& path )
{
	if( path.empty() )
		return false;
	std::error_code error;
	return fs::is_regular_file( fs::u8path( path ), error ) && !error;
}

Relinker::Relinker( std::vector< std::string > searchFolders, std::string compositionFolder )
    : folders( std::move( searchFolders ) )
{
	roots = SystemRoots();
	std::string home = Home();
	if( !home.empty() )
		roots.insert( roots.begin(), home );
	if( !compositionFolder.empty() )
	{
		fs::path folder = fs::u8path( compositionFolder );
		if( folder.has_parent_path() && folder.parent_path() != folder )
			roots.insert( roots.begin(), folder.parent_path().u8string() );
		roots.insert( roots.begin(), folder.u8string() );
	}
}

void Relinker::Learn( const std::string& from, const std::string& to )
{
	files[ Folded( from ) ] = to;
	std::vector< std::string > a = Parts( from ), b = Parts( to );
	size_t same = SameEnd( a, b );
	if( same == 0 || same >= a.size() || same > b.size() )
		return;
	std::vector< std::string > oldParts( a.begin(), a.end() - (long)same ), newParts( b.begin(), b.end() - (long)same );
	std::string oldFolder = Joined( oldParts[ 0 ], oldParts, 1 );
	std::string newFolder = newParts.empty() ? "" : Joined( newParts[ 0 ], newParts, 1 );
	for( const auto& move : moves )
		if( Folded( move.first ) == Folded( oldFolder ) && move.second == newFolder )
			return;
	moves.insert( moves.begin(), { oldFolder, newFolder } );
}

std::string Relinker::ByMoves( const std::string& path ) const
{
	std::vector< std::string > parts = Parts( path );
	for( const auto& [ from, to ] : moves )
	{
		std::vector< std::string > old = Parts( from );
		if( old.size() >= parts.size() || to.empty() )
			continue;
		bool under = true;
		for( size_t i = 0; i < old.size() && under; ++i )
			under = Folded( old[ i ] ) == Folded( parts[ i ] );
		if( !under )
			continue;
		std::string candidate = Joined( to, parts, old.size() );
		if( FileThere( candidate ) )
			return candidate;
	}
	return {};
}

std::string Relinker::OnRoots( const std::string& path )
{
	// The file's folders, from the longest (all but its root) to its folder and name, under each root.
	std::vector< std::string > parts = Parts( path );
	if( parts.size() < 2 )
		return {};
	size_t last = parts.size() > 2 ? parts.size() - 2 : parts.size() - 1; // at least its folder and name
	for( size_t from = 1; from <= last; ++from )
		for( const std::string& root : roots )
		{
			auto there = rootThere.find( root );
			if( there == rootThere.end() )
			{
				std::error_code error;
				there = rootThere.emplace( root, fs::is_directory( fs::u8path( root ), error ) && !error ).first;
			}
			if( !there->second )
				continue;
			std::string candidate = Joined( root, parts, from );
			if( Folded( candidate ) != Folded( path ) && FileThere( candidate ) )
				return candidate;
		}
	return {};
}

std::string Relinker::InFolders( const std::string& path )
{
	if( folders.empty() )
		return {};
	if( !indexed )
	{
		indexed = true;
		size_t entries = 0;
		for( const std::string& folder : folders )
		{
			std::error_code error;
			fs::recursive_directory_iterator it( fs::u8path( folder ), fs::directory_options::skip_permission_denied, error ), end;
			for( ; !error && it != end && entries < 500000; it.increment( error ) )
			{
				++entries;
				const fs::path& p = it->path();
				std::string name  = p.filename().u8string();
				std::error_code kind;
				if( it->is_directory( kind ) )
				{
					// Not the system's hidden folders, nor too deep.
					if( name.empty() || name[ 0 ] == '.' || name == "$RECYCLE.BIN" || name == "System Volume Information" || it.depth() >= 16 )
						it.disable_recursion_pending();
					continue;
				}
				if( it->is_regular_file( kind ) )
					byName.emplace( Lower( name ), p.u8string() );
			}
		}
	}
	std::vector< std::string > parts = Parts( path );
	if( parts.empty() )
		return {};
	auto [ first, last ] = byName.equal_range( Lower( parts.back() ) );
	std::string best;
	size_t bestSame = 0;
	for( auto it = first; it != last; ++it )
	{
		size_t same = SameEnd( parts, Parts( it->second ) );
		if( same > bestSame && FileThere( it->second ) )
		{
			best     = it->second;
			bestSame = same;
		}
	}
	return best;
}

std::string Relinker::Find( const std::string& path )
{
	if( FileThere( path ) )
		return path;
	auto known = files.find( Folded( path ) );
	if( known != files.end() && FileThere( known->second ) )
		return known->second;
	std::string found = ByMoves( path );
	if( found.empty() )
		found = OnRoots( path );
	if( found.empty() )
		found = InFolders( path );
	if( !found.empty() )
		Learn( path, found );
	return found;
}
}
