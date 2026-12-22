#pragma once
// Finding media files that moved: a disk that came back with another letter (D: is now F:) or another name
// (/Volumes/VJ 2 on a Mac), a folder copied next to the composition or to another user's home, or a folder to
// search. What it learns from one file (D:\vjing is now F:\vjing) it uses for the others at once.
#include <map>
#include <string>
#include <utility>
#include <vector>

namespace stltvj
{
// The file is there (a file, not a folder), without throwing: a disk that is gone or refuses is "not there".
bool FileThere( const std::string& path );

class Relinker
{
public:
	// `searchFolders`: folders to look through, subfolders too, for a file by its name. `compositionFolder`: the
	// composition's own folder (and its parent are tried for the files' folders).
	explicit Relinker( std::vector< std::string > searchFolders = {}, std::string compositionFolder = {} );

	// Where the file is now: `path` itself when it is there, else where it was found; empty when nowhere.
	std::string Find( const std::string& path );
	// The user found one (`from` is now `to`): the others in the same folders follow.
	void Learn( const std::string& from, const std::string& to );
	// What it learnt, the old folder and the new one, for the status.
	const std::vector< std::pair< std::string, std::string > >& Moves() const { return moves; }

	// The disks and other places tried with the file's folders under them (each disk's top, the home folder, the
	// composition's folder and its parent). Set by the tests; otherwise the system's.
	std::vector< std::string > roots;

private:
	std::string ByMoves( const std::string& path ) const;
	std::string OnRoots( const std::string& path );
	std::string InFolders( const std::string& path );

	std::vector< std::string > folders;
	std::vector< std::pair< std::string, std::string > > moves;
	std::map< std::string, std::string > files; // one file located by the user (perhaps renamed)
	std::map< std::string, bool > rootThere;
	bool indexed = false;
	std::multimap< std::string, std::string > byName; // a file's name, lowercase: its paths in the search folders
};
}
