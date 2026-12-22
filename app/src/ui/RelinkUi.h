#pragma once

namespace stltvj
{
class App;

// The Missing Files window: the files the clips do not find, and finding them (locating one, the folders to search,
// which are searched again each time a composition opens). Opens by itself when a composition opens with files
// missing, and from Composition > Find Missing Files.
void DrawRelinkWindow( App& app );
}
