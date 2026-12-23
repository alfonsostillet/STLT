#include "control/Control.h"
#include "control/RemoteInputs.h"
#include <algorithm>
#include <cctype>
#include <cstring>
#include <json.hpp>

namespace stltvj
{
bool ControlTarget::IsButton() const
{
	return kind == Kind::ClipConnect || kind == Kind::ColumnConnect || kind == Kind::LayerClear || kind == Kind::TempoTap || kind == Kind::Resync
	       || kind == Kind::Stop || kind == Kind::ClipCue || kind == Kind::LayerCue || kind == Kind::LayerNextClip || kind == Kind::LayerPrevClip
	       || kind == Kind::SelectedNextClip || kind == Kind::SelectedPrevClip || kind == Kind::NextColumn || kind == Kind::PrevColumn
	       || kind == Kind::DeckSelect || kind == Kind::NextDeck || kind == Kind::PrevDeck || kind == Kind::TimelineCue || kind == Kind::TimelineNextCue
	       || kind == Kind::TimelinePrevCue || kind == Kind::TimelineStop || ( kind == Kind::EffectParam && choice >= 0 );
}

bool ControlTarget::IsSwitch() const
{
	return kind == Kind::LayerBypass || kind == Kind::LayerSolo || kind == Kind::Pause || kind == Kind::CompositionBypass || kind == Kind::TimelinePlay
	       || kind == Kind::Nims;
}

namespace
{
std::vector< std::string > Split( const std::string& address )
{
	std::vector< std::string > parts;
	size_t at = 0;
	while( at < address.size() )
	{
		size_t slash = address.find( '/', at );
		if( slash == std::string::npos )
			slash = address.size();
		if( slash > at )
			parts.push_back( address.substr( at, slash - at ) );
		at = slash + 1;
	}
	return parts;
}

// A 1-based number in an address, as 0-based; -1 if it is not one.
int Index( const std::string& text )
{
	if( text.empty() || text.size() > 6 )
		return -1;
	for( char c : text )
		if( !std::isdigit( (unsigned char)c ) )
			return -1;
	int n = std::stoi( text );
	return n >= 1 ? n - 1 : -1;
}
}

std::string AddressName( const std::string& name )
{
	std::string out;
	for( char c : name )
		out += std::isalnum( (unsigned char)c ) ? (char)std::tolower( (unsigned char)c ) : '_';
	return out;
}

std::string EffectParamAddress( const std::string& scope, int slot, const std::string& paramName )
{
	return scope + "/video/effects/" + std::to_string( slot + 1 ) + "/params/" + AddressName( paramName );
}

std::string EffectButtonAddress( const std::string& scope, int slot, const std::string& paramName, const std::string& row, int choice )
{
	return EffectParamAddress( scope, slot, paramName ) + ( row.empty() ? "" : "/" + row ) + "/" + std::to_string( choice + 1 );
}

bool ParseControlAddress( const std::string& address, ControlTarget& t )
{
	using Kind               = ControlTarget::Kind;
	std::vector< std::string > p = Split( address );
	t                        = ControlTarget{};
	// The timeline (Arrangement view): /timeline/play, stop, nextcue, prevcue, cue/N.
	if( !p.empty() && p[ 0 ] == "timeline" )
	{
		if( p.size() == 2 )
		{
			if( p[ 1 ] == "play" )
				t.kind = Kind::TimelinePlay;
			else if( p[ 1 ] == "stop" )
				t.kind = Kind::TimelineStop;
			else if( p[ 1 ] == "nextcue" )
				t.kind = Kind::TimelineNextCue;
			else if( p[ 1 ] == "prevcue" )
				t.kind = Kind::TimelinePrevCue;
			return t.kind != Kind::None;
		}
		if( p.size() == 3 && p[ 1 ] == "cue" )
		{
			t.slot = Index( p[ 2 ] );
			t.kind = Kind::TimelineCue;
			return t.slot >= 0;
		}
		return false;
	}
	if( p.empty() || p[ 0 ] != "composition" )
		return false;
	size_t n = p.size();
	// Effect parameters, from any scope: .../video/effects/S/params/NAME, and a button of its row after it.
	for( size_t v = 1; v + 4 < n && v <= 5; v += 2 )
	{
		if( p[ v ] != "video" || p[ v + 1 ] != "effects" || p[ v + 3 ] != "params" )
			continue;
		t.slot  = Index( p[ v + 2 ] );
		t.param = p[ v + 4 ];
		if( t.slot < 0 )
			return false;
		size_t scope = v; // parts before "video"
		if( scope == 3 && p[ 1 ] == "layers" )
			t.layer = Index( p[ 2 ] );
		else if( scope == 5 && p[ 1 ] == "layers" && p[ 3 ] == "clips" )
		{
			t.layer  = Index( p[ 2 ] );
			t.column = Index( p[ 4 ] );
			if( t.column < 0 )
				return false;
		}
		else if( scope != 1 )
			return false;
		if( scope > 1 && t.layer < 0 )
			return false;
		size_t rest = n - ( v + 5 );
		if( rest == 1 )
			t.choice = Index( p[ n - 1 ] );
		else if( rest == 2 && ( p[ n - 2 ] == "animate" || p[ n - 2 ] == "unit" || p[ n - 2 ] == "beats" ) )
		{
			t.row    = p[ n - 2 ];
			t.choice = Index( p[ n - 1 ] );
		}
		if( rest > 0 && t.choice < 0 )
			return false;
		t.kind = Kind::EffectParam;
		return true;
	}
	if( n == 2 )
	{
		if( p[ 1 ] == "master" )
			t.kind = Kind::Master;
		else if( p[ 1 ] == "speed" )
			t.kind = Kind::Speed;
		else if( p[ 1 ] == "pause" )
			t.kind = Kind::Pause;
		else if( p[ 1 ] == "stop" )
			t.kind = Kind::Stop;
		else if( p[ 1 ] == "nims" )
			t.kind = Kind::Nims;
		else if( p[ 1 ] == "bypassed" )
			t.kind = Kind::CompositionBypass;
		else if( p[ 1 ] == "connectnextcolumn" )
			t.kind = Kind::NextColumn;
		else if( p[ 1 ] == "connectprevcolumn" )
			t.kind = Kind::PrevColumn;
		else if( p[ 1 ] == "selectnextdeck" )
			t.kind = Kind::NextDeck;
		else if( p[ 1 ] == "selectprevdeck" )
			t.kind = Kind::PrevDeck;
		return t.kind != Kind::None;
	}
	if( n == 3 && p[ 1 ] == "video" && p[ 2 ] == "opacity" )
		return t.kind = Kind::Master, true;
	if( n == 3 && p[ 1 ] == "audio" && p[ 2 ] == "volume" )
		return t.kind = Kind::AudioVolume, true;
	if( n == 3 && p[ 1 ] == "crossfader" && p[ 2 ] == "phase" )
		return t.kind = Kind::Crossfader, true;
	if( n == 3 && p[ 1 ] == "selectedlayer" && ( p[ 2 ] == "connectnextclip" || p[ 2 ] == "connectprevclip" ) )
		return t.kind = p[ 2 ] == "connectnextclip" ? Kind::SelectedNextClip : Kind::SelectedPrevClip, true;
	if( n == 3 && p[ 1 ] == "tempocontroller" )
	{
		if( p[ 2 ] == "tempo" )
			t.kind = Kind::Tempo;
		else if( p[ 2 ] == "tempotap" )
			t.kind = Kind::TempoTap;
		else if( p[ 2 ] == "resync" )
			t.kind = Kind::Resync;
		return t.kind != Kind::None;
	}
	if( n == 4 && p[ 1 ] == "decks" && p[ 3 ] == "select" )
	{
		t.slot = Index( p[ 2 ] );
		t.kind = Kind::DeckSelect;
		return t.slot >= 0;
	}
	if( n == 4 && p[ 1 ] == "columns" && p[ 3 ] == "connect" )
	{
		t.column = Index( p[ 2 ] );
		t.kind   = Kind::ColumnConnect;
		return t.column >= 0;
	}
	if( n >= 4 && p[ 1 ] == "layers" )
	{
		t.layer = Index( p[ 2 ] );
		if( t.layer < 0 )
			return false;
		if( n == 4 && p[ 3 ] == "clear" )
			t.kind = Kind::LayerClear;
		else if( n == 4 && p[ 3 ] == "bypassed" )
			t.kind = Kind::LayerBypass;
		else if( n == 4 && p[ 3 ] == "solo" )
			t.kind = Kind::LayerSolo;
		else if( n == 4 && p[ 3 ] == "master" )
			t.kind = Kind::LayerMaster;
		else if( n == 4 && p[ 3 ] == "speed" )
			t.kind = Kind::LayerSpeed;
		else if( n == 4 && p[ 3 ] == "connectnextclip" )
			t.kind = Kind::LayerNextClip;
		else if( n == 4 && p[ 3 ] == "connectprevclip" )
			t.kind = Kind::LayerPrevClip;
		else if( n == 5 && p[ 3 ] == "video" && p[ 4 ] == "opacity" )
			t.kind = Kind::LayerOpacity;
		else if( n == 5 && p[ 3 ] == "audio" && p[ 4 ] == "volume" )
			t.kind = Kind::LayerVolume;
		else if( n == 5 && p[ 3 ] == "transition" && p[ 4 ] == "duration" )
			t.kind = Kind::LayerTransition;
		else if( n == 5 && p[ 3 ] == "cue" )
		{
			t.slot = Index( p[ 4 ] );
			if( t.slot < 0 || t.slot >= 8 ) // the 8 cue points of a clip
				return false;
			t.kind = Kind::LayerCue;
		}
		else if( n == 7 && p[ 3 ] == "clips" && p[ 5 ] == "cue" )
		{
			t.column = Index( p[ 4 ] );
			t.slot   = Index( p[ 6 ] );
			if( t.column < 0 || t.slot < 0 || t.slot >= 8 ) // the 8 cue points of a clip
				return false;
			t.kind = Kind::ClipCue;
		}
		else if( n == 7 && p[ 3 ] == "clips" && p[ 5 ] == "audio" && p[ 6 ] == "volume" )
		{
			t.column = Index( p[ 4 ] );
			if( t.column < 0 )
				return false;
			t.kind = Kind::ClipVolume;
		}
		else if( n == 6 && p[ 3 ] == "clips" && p[ 5 ] == "connect" )
		{
			t.column = Index( p[ 4 ] );
			if( t.column < 0 )
				return false;
			t.kind = Kind::ClipConnect;
		}
		return t.kind != Kind::None;
	}
	return false;
}

// ---- OSC

namespace
{
uint32_t ReadBig( const uint8_t* p )
{
	return (uint32_t)p[ 0 ] << 24 | (uint32_t)p[ 1 ] << 16 | (uint32_t)p[ 2 ] << 8 | p[ 3 ];
}

// An OSC string: zero-terminated, padded to four bytes. Moves `at` past it.
bool ReadString( const uint8_t* data, size_t size, size_t& at, std::string& out )
{
	size_t end = at;
	while( end < size && data[ end ] )
		end++;
	if( end >= size )
		return false;
	out.assign( (const char*)data + at, end - at );
	at = ( end + 4 ) & ~(size_t)3;
	return at <= size;
}

bool ParseOscPacket( const uint8_t* data, size_t size, std::vector< OscMessage >& out, int depth )
{
	if( size < 4 || depth > 8 || size % 4 )
		return false;
	if( size >= 16 && std::memcmp( data, "#bundle", 8 ) == 0 )
	{
		size_t at = 16; // "#bundle\0" and the time tag
		while( at + 4 <= size )
		{
			uint32_t length = ReadBig( data + at );
			at += 4;
			if( length > size - at || !ParseOscPacket( data + at, length, out, depth + 1 ) )
				return false;
			at += length;
		}
		return true;
	}
	OscMessage message;
	size_t at = 0;
	if( !ReadString( data, size, at, message.address ) || message.address.empty() || message.address[ 0 ] != '/' )
		return false;
	std::string types;
	if( at < size && !ReadString( data, size, at, types ) )
		return false;
	for( size_t i = 1; i < types.size(); ++i )
	{
		char type = types[ i ];
		if( type == 'f' || type == 'i' )
		{
			if( at + 4 > size )
				return false;
			uint32_t bits = ReadBig( data + at );
			at += 4;
			float value;
			if( type == 'f' )
				std::memcpy( &value, &bits, 4 );
			else
				value = (float)(int32_t)bits;
			message.values.push_back( value );
		}
		else if( type == 'd' || type == 'h' )
		{
			if( at + 8 > size )
				return false;
			uint64_t bits = (uint64_t)ReadBig( data + at ) << 32 | ReadBig( data + at + 4 );
			at += 8;
			double value;
			if( type == 'd' )
				std::memcpy( &value, &bits, 8 );
			else
				value = (double)(int64_t)bits;
			message.values.push_back( (float)value );
		}
		else if( type == 'T' )
			message.values.push_back( 1 );
		else if( type == 'F' )
			message.values.push_back( 0 );
		else if( type == 's' )
		{
			std::string ignored;
			if( !ReadString( data, size, at, ignored ) )
				return false;
		}
		else if( type != 'N' && type != 'I' )
			return false; // blobs and the rest: not for controlling
	}
	out.push_back( std::move( message ) );
	return true;
}
}

bool ParseOsc( const uint8_t* data, size_t size, std::vector< OscMessage >& out )
{
	return ParseOscPacket( data, size, out, 0 );
}

std::vector< uint8_t > MakeOscMessage( const std::string& address, const std::vector< float >& values )
{
	std::vector< uint8_t > out;
	auto string = [ & ]( const std::string& s ) {
		out.insert( out.end(), s.begin(), s.end() );
		do
			out.push_back( 0 );
		while( out.size() % 4 );
	};
	string( address );
	string( "," + std::string( values.size(), 'f' ) );
	for( float v : values )
	{
		uint32_t bits;
		std::memcpy( &bits, &v, 4 );
		for( int shift = 24; shift >= 0; shift -= 8 )
			out.push_back( (uint8_t)( bits >> shift ) );
	}
	return out;
}

// ---- MIDI

bool ReadMidi( const std::vector< unsigned char >& m, MidiKey& key, float& value )
{
	if( m.size() < 3 )
		return false;
	int status  = m[ 0 ] & 0xF0;
	key.channel = m[ 0 ] & 0x0F;
	key.number  = m[ 1 ] & 0x7F;
	if( status == 0x90 || status == 0x80 )
	{
		key.type = MidiKey::Type::Note;
		value    = status == 0x90 ? ( m[ 2 ] & 0x7F ) / 127.0f : 0.0f; // a note on at velocity 0 is a note off
		return true;
	}
	if( status == 0xB0 )
	{
		key.type = MidiKey::Type::Controller;
		value    = ( m[ 2 ] & 0x7F ) / 127.0f;
		return true;
	}
	return false;
}

std::string MidiKeyName( const MidiKey& key )
{
	static const char* names[] = { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };
	std::string channel        = " ch " + std::to_string( key.channel + 1 );
	if( key.type == MidiKey::Type::Controller )
		return "CC " + std::to_string( key.number ) + channel;
	return std::string( names[ key.number % 12 ] ) + std::to_string( key.number / 12 - 2 ) + channel; // middle C (60) is C3
}

std::string KeyChordName( const KeyChord& chord )
{
	return std::string( chord.ctrl ? "Ctrl+" : "" ) + ( chord.shift ? "Shift+" : "" ) + ( chord.alt ? "Alt+" : "" ) + chord.key;
}

// ---- Settings

// ---- Mappings that follow the selection ----

const char* MappingTargetName( MappingTarget target )
{
	switch( target )
	{
	case MappingTarget::SelectedLayer:
		return "Selected layer";
	case MappingTarget::SelectedClip:
		return "Selected clip";
	default:
		return "By position";
	}
}

namespace
{
constexpr const char* kLayers = "/composition/layers/";

// The layer number of a layer address, where its rest starts (after "L/"), and its clip number and the rest after
// "clips/C/" when it has one. False: not a layer address.
bool SplitLayerAddress( const std::string& address, size_t& afterLayer, size_t& afterClip )
{
	afterLayer = afterClip = std::string::npos;
	size_t at = std::strlen( kLayers );
	if( address.compare( 0, at, kLayers ) != 0 )
		return false;
	size_t end = at;
	while( end < address.size() && std::isdigit( (unsigned char)address[ end ] ) )
		++end;
	if( end == at || end >= address.size() || address[ end ] != '/' )
		return false;
	afterLayer = end + 1;
	const std::string clips = "clips/";
	if( address.compare( afterLayer, clips.size(), clips ) == 0 )
	{
		size_t c = afterLayer + clips.size(), e = c;
		while( e < address.size() && std::isdigit( (unsigned char)address[ e ] ) )
			++e;
		if( e > c && e < address.size() && address[ e ] == '/' )
			afterClip = e + 1;
	}
	return true;
}

const char* TargetKey( MappingTarget target )
{
	return target == MappingTarget::SelectedLayer ? "selectedLayer" : target == MappingTarget::SelectedClip ? "selectedClip" : "position";
}

// A saved target, if the address can take it (a file edited by hand, or from a later version).
MappingTarget TargetFromKey( const std::string& key, const std::string& address )
{
	return TargetFor( key == "selectedLayer" ? MappingTarget::SelectedLayer : key == "selectedClip" ? MappingTarget::SelectedClip : MappingTarget::Position, address );
}
}

bool CanTargetLayer( const std::string& address )
{
	size_t afterLayer, afterClip;
	return SplitLayerAddress( address, afterLayer, afterClip );
}

bool CanTargetClip( const std::string& address )
{
	size_t afterLayer, afterClip;
	return SplitLayerAddress( address, afterLayer, afterClip ) && afterClip != std::string::npos;
}

MappingTarget TargetFor( MappingTarget wanted, const std::string& address )
{
	if( wanted == MappingTarget::SelectedLayer && CanTargetLayer( address ) )
		return MappingTarget::SelectedLayer;
	if( wanted == MappingTarget::SelectedClip && CanTargetClip( address ) )
		return MappingTarget::SelectedClip;
	return MappingTarget::Position;
}

std::string Retarget( const std::string& address, MappingTarget target, int selectedLayer, int selectedRow, int selectedColumn )
{
	size_t afterLayer, afterClip;
	if( target == MappingTarget::Position || !SplitLayerAddress( address, afterLayer, afterClip ) )
		return address;
	if( target == MappingTarget::SelectedLayer )
	{
		if( selectedLayer < 0 )
			return {};
		return kLayers + std::to_string( selectedLayer + 1 ) + "/" + address.substr( afterLayer );
	}
	if( afterClip == std::string::npos )
		return address;
	if( selectedRow < 0 || selectedColumn < 0 )
		return {};
	return kLayers + std::to_string( selectedRow + 1 ) + "/clips/" + std::to_string( selectedColumn + 1 ) + "/" + address.substr( afterClip );
}

std::string ControlSettings::Save() const
{
	using nlohmann::json;
	json root;
	root[ "format" ]       = "stlt-vj-control";
	root[ "oscEnabled" ]   = oscEnabled;
	root[ "oscPort" ]      = oscPort;
	root[ "midiEnabled" ]  = midiEnabled;
	root[ "midiInputsOff" ] = midiInputsOff;
	root[ "midiNames" ]     = 2; // without RtMidi's port numbers (MidiDeviceName)
	root[ "midiLights" ]    = midiLights;
	root[ "preset" ]        = preset;
	json mappings          = json::array();
	for( const MidiMapping& m : midi )
	{
		json mapping = { { "type", m.key.type == MidiKey::Type::Note ? "note" : "cc" },
			             { "channel", m.key.channel + 1 },
			             { "number", m.key.number },
			             { "address", m.address } };
		if( !m.device.empty() )
			mapping[ "device" ] = m.device;
		if( m.target != MappingTarget::Position )
			mapping[ "target" ] = TargetKey( m.target );
		mappings.push_back( mapping );
	}
	root[ "midi" ] = mappings;
	json keyMappings = json::array();
	for( const KeyMapping& k : keys )
	{
		json mapping = { { "key", k.chord.key }, { "ctrl", k.chord.ctrl }, { "shift", k.chord.shift }, { "alt", k.chord.alt }, { "address", k.address } };
		if( k.target != MappingTarget::Position )
			mapping[ "target" ] = TargetKey( k.target );
		keyMappings.push_back( mapping );
	}
	root[ "keys" ] = keyMappings;
	return root.dump( 1 );
}

std::string ControlSettings::SaveShortcuts() const
{
	using nlohmann::json;
	json root          = json::parse( Save() );
	json shortcuts     = json::object();
	shortcuts[ "format" ] = "stlt-vj-shortcuts";
	shortcuts[ "keys" ]   = root[ "keys" ];
	shortcuts[ "midi" ]   = root[ "midi" ];
	return shortcuts.dump( 1 );
}

bool ControlSettings::LoadShortcuts( const std::string& text )
{
	using nlohmann::json;
	json root = json::parse( text, nullptr, false );
	if( root.is_discarded() || !root.is_object() )
		return false;
	std::string format = root.value( "format", "" );
	if( format != "stlt-vj-shortcuts" && format != "stlt-vj-control" )
		return false;
	root[ "format" ] = "stlt-vj-control";
	ControlSettings loaded;
	if( !loaded.Load( root.dump() ) )
		return false;
	keys = std::move( loaded.keys );
	midi = std::move( loaded.midi );
	return true;
}

bool ControlSettings::Load( const std::string& text )
{
	using nlohmann::json;
	json root = json::parse( text, nullptr, false );
	if( root.is_discarded() || !root.is_object() || root.value( "format", "" ) != "stlt-vj-control" )
		return false;
	ControlSettings s;
	s.oscEnabled  = root.value( "oscEnabled", false );
	s.oscPort     = std::clamp( root.value( "oscPort", 7000 ), 1, 65535 );
	s.midiEnabled = root.value( "midiEnabled", true );
	s.preset      = root.value( "preset", "" );
	s.midiLights  = root.value( "midiLights", true );
	// Saved before names lost RtMidi's port number (Windows): taken off once, here.
	bool numbered = root.value( "midiNames", 1 ) < 2;
	if( root.contains( "midiInputsOff" ) && root[ "midiInputsOff" ].is_array() )
		for( const json& name : root[ "midiInputsOff" ] )
			if( name.is_string() )
			{
				std::string n = numbered ? MidiDeviceName( name.get< std::string >() ) : name.get< std::string >();
				if( std::find( s.midiInputsOff.begin(), s.midiInputsOff.end(), n ) == s.midiInputsOff.end() )
					s.midiInputsOff.push_back( n );
			}
	if( root.contains( "midi" ) && root[ "midi" ].is_array() )
		for( const json& m : root[ "midi" ] )
		{
			if( !m.is_object() || !m.contains( "address" ) )
				continue;
			MidiMapping mapping;
			mapping.key.type    = m.value( "type", "note" ) == "cc" ? MidiKey::Type::Controller : MidiKey::Type::Note;
			mapping.key.channel = std::clamp( m.value( "channel", 1 ), 1, 16 ) - 1;
			mapping.key.number  = std::clamp( m.value( "number", 0 ), 0, 127 );
			mapping.address     = m.value( "address", "" );
			mapping.device      = m.value( "device", "" );
			mapping.target      = TargetFromKey( m.value( "target", "" ), mapping.address );
			s.midi.push_back( mapping );
		}
	if( root.contains( "keys" ) && root[ "keys" ].is_array() )
		for( const json& k : root[ "keys" ] )
		{
			if( !k.is_object() || k.value( "key", "" ).empty() || k.value( "address", "" ).empty() )
				continue;
			KeyMapping mapping;
			mapping.chord.key   = k.value( "key", "" );
			mapping.chord.ctrl  = k.value( "ctrl", false );
			mapping.chord.shift = k.value( "shift", false );
			mapping.chord.alt   = k.value( "alt", false );
			mapping.address     = k.value( "address", "" );
			mapping.target      = TargetFromKey( k.value( "target", "" ), mapping.address );
			s.keys.push_back( mapping );
		}
	*this = std::move( s );
	return true;
}
}
