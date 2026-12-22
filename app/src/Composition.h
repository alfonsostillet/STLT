#pragma once
#include <algorithm>
#include <memory>
#include <string>
#include <vector>
#include "fx/Effect.h"
#include "render/ClipPlayer.h"
#include "render/Fbo.h"
#include "nimslink/Hand.h"
#include "nimslink/Protocol.h"

namespace stltvj
{
class AudioVoice;

enum class BlendMode
{
	Alpha,
	Add,
	Screen,
	Multiply,
	Lighten,
	Darken,
	Difference,
	Subtract,
	LumaKey,         // the layer shows where it is bright
	LumaKeyInverted, // the layer shows where it is dark
	Count
};
const char* BlendModeName( BlendMode mode );

enum class PlayMode
{
	Loop,
	Bounce,
	Once,      // and holds the last frame
	OnceClear, // and clears the layer
	Count
};
const char* PlayModeName( PlayMode mode );

// How a clip answers its trigger (a click on its picture, its key, MIDI pad or OSC message), as in Resolume:
// Normal starts it; Toggle starts it, or stops it when it plays; Piano plays it only while held.
enum class TriggerStyle
{
	Normal,
	Toggle,
	Piano,
	Count
};
const char* TriggerStyleName( TriggerStyle style );

// How a playing clip gives way to the next one launched on its layer.
enum class TransitionMode
{
	Fade,      // crossfade
	FadeBlack, // out to black, then in
	WipeLeft,  // the new clip comes in from the right
	WipeRight,
	WipeUp,
	WipeDown,
	Count
};
const char* TransitionModeName( TransitionMode mode );

// Where a launched clip plays: on the layer of its own row, or on the selected layer whatever its row
// (Resolume's "layer based" deck).
enum class ClipTarget
{
	OwnLayer,
	SelectedLayer,
	Count
};
const char* ClipTargetName( ClipTarget target );

// When a launched clip starts: at once, or on the next beat or bar (4 beats).
enum class LaunchQuantize
{
	Now,
	Beat,
	Bar,
	Count
};
const char* LaunchQuantizeName( LaunchQuantize quantize );

// The clip settings that can follow the beat.
enum class ClipProperty
{
	Opacity,
	PositionX,
	PositionY,
	Scale,
	Rotation,
	Count
};
const char* ClipPropertyName( ClipProperty property );

constexpr int kCuePoints = 8;

// How a clip fills the composition before its own transform.
enum class FitMode
{
	Fit,     // whole clip visible, aspect kept
	Fill,    // composition covered, aspect kept
	Stretch, // composition covered exactly
	Native,  // one clip pixel per composition pixel
	Count
};
const char* FitModeName( FitMode mode );

struct Clip
{
	std::string path;
	std::string name;
	float speed       = 1.0f;
	int direction     = 1; // +1, -1, or 0 for paused
	PlayMode playMode = PlayMode::Loop;
	TriggerStyle trigger = TriggerStyle::Normal;
	bool ignoreColumn    = false; // launching its column leaves it (and its layer) alone
	float opacity     = 1.0f;
	FitMode fit       = FitMode::Fit;
	float positionX   = 0.0f; // composition pixels from centre
	float positionY   = 0.0f;
	float scale       = 1.0f;
	float rotation    = 0.0f; // degrees
	float volume      = 1.0f; // the clip's sound, 0..1
	// The part of the movie that plays (seconds; out < 0: to the end), and up to 8 cue points to jump to
	// (seconds; < 0: not set).
	double inPoint = 0, outPoint = -1;
	double cues[ kCuePoints ] = { -1, -1, -1, -1, -1, -1, -1, -1 };
	// BPM sync: the range lasts this many beats, whatever the tempo (0: free, played at `speed`).
	float syncBeats = 0;
	// Beat-synced movement of opacity, position, scale and rotation (from/to: 0..1 of PropertyRange).
	Animation animations[ (int)ClipProperty::Count ];

	EffectChain effects;

	// NIMS PRO LINK: the DJ's track this clip belongs to (none when empty). When the track plays on a deck, the clip plays
	// on its layer, at the track's place: pausing, jumping and looping with it.
	nimslink::TrackId track;
	double trackOffset = 0; // seconds added to the track's position (a movie that starts a little earlier or later)

	// A generated clip (built-in or FFGL source) instead of a movie: `path` is empty, the source renders
	// at the composition size. generatorState holds its settings until the registry recreates it.
	std::string generatorId;
	std::string generatorState;
	std::unique_ptr< Effect > generator;

	// Runtime state.
	std::unique_ptr< ClipPlayer > player;
	std::unique_ptr< Fbo > generatorThumbnail;
	std::shared_ptr< AudioVoice > audio; // the clip's sound, when it has one
	uint64_t loadId    = 0;   // being opened by the ClipLoader (its player meanwhile is an empty one)
	double time        = 0.0; // seconds into the movie
	int bounceSign     = 1;
	bool finished      = false;
	// Placed by NIMS PRO LINK this frame (its track's deck): the playhead is `time`, moving when drivenPlaying.
	bool driven        = false;
	bool drivenPlaying = false;
	float trackGain    = 1; // a linked clip's opacity follows its track's channel fader

	bool Loaded() const { return player && player->Error().empty() && player->FrameCount() > 0; }
	bool Loading() const { return loadId != 0; }
	bool IsGenerator() const { return !generatorId.empty(); }
	bool Empty() const { return path.empty() && generatorId.empty(); }
	// Something that can play: a loaded movie or a live generator.
	bool Playable() const { return Loaded() || generator != nullptr; }
	double Duration() const { return Loaded() ? player->Source().Duration() : 0.0; }
	// The playing range, from the in and out points (never empty).
	double RangeStart() const;
	double RangeEnd() const;
	// Movie seconds per composition second: `speed`, or what fits the range into syncBeats beats.
	double Rate( double bpm ) const;
	// Moves the playhead by `seconds` of composition time, within the range.
	void Advance( double seconds, double bpm );
	void Restart();
	// Puts the playhead at `seconds` (kept within the range), playing on from there.
	void JumpTo( double seconds );
	int64_t CurrentFrame() const;
	// The frame to show for a display frame lasting `seconds` of composition time: the one at its middle, so a
	// playhead landing on a frame boundary (exactly, or within rounding) never flickers between two frames.
	int64_t FrameFor( double seconds, double bpm ) const;
	int PlayDirection() const;
	// A property as shown now: its value, or where its beat animation is.
	float Shown( ClipProperty property, double beat, float compWidth, float compHeight ) const;
	float Value( ClipProperty property ) const;
	static void PropertyRange( ClipProperty property, float compWidth, float compHeight, float& min, float& max );
};

struct Layer
{
	std::string name;
	std::vector< Clip > clips; // one per column; empty paths are empty cells
	int active        = -1;    // playing column, or -1
	int activeRow     = -1;    // the row (layer index) that column is in: this layer's own, or another one
	int activeDeck    = 0;     // and the deck: a clip plays on when another deck is shown
	float master      = 1.0f; // video and sound together
	float opacity     = 1.0f;
	float volume      = 1.0f; // the sound of its clips
	float speed       = 1.0f; // times the clips' own speed
	int crossfader    = 0;    // crossfader group: 0 none, 1 A, 2 B
	BlendMode blend   = BlendMode::Alpha;
	bool bypass       = false;
	bool solo         = false;
	EffectChain effects;
	Animation opacityAnimation; // beat-synced opacity (0..1)
	// Launching a clip while another plays: a transition of this length (seconds, or beats with
	// transitionInBeats; 0: cut).
	TransitionMode transition = TransitionMode::Fade;
	float transitionDuration  = 0;
	bool transitionInBeats    = false;

	// Runtime: the clip fading out during a transition (column and row; -1: none) and how far the transition is
	// (0..1).
	int previous             = -1;
	int previousRow          = -1;
	int previousDeck         = 0;
	bool cutPending          = false; // a cut: the outgoing clip stays until the new one has its first frame
	float transitionProgress = 1;
	// NIMS PRO LINK: whether Traktor or the VJ has the layer (AppNimsLink.cpp).
	nimslink::LayerHand hand;

	// Whether this layer plays, or fades out, the clip at deck/row/column.
	bool Plays( int deck, int row, int column ) const { return active == column && activeRow == row && activeDeck == deck && active >= 0; }
	bool FadesOut( int deck, int row, int column ) const { return previous == column && previousRow == row && previousDeck == deck && previous >= 0; }
	float ShownOpacity( double beat ) const;
	// How much the crossfader lets through (1 outside the groups): each side fades out over the far half.
	float CrossfadeGain( float crossfader ) const;
	double TransitionSeconds( double bpm ) const;
};

// ---- The timeline (the Arrangement view): clips placed in time on tracks, as in a (much simpler) editing
// program, and blocks ("songs") that cues start and that end by going on, looping, holding or going to black.

enum class BlockEnd
{
	Next,  // plays on into what follows
	Loop,  // starts the block again
	Hold,  // stops on its last frame
	Black, // stops, and the output goes black
	Count
};
const char* BlockEndName( BlockEnd end );

// The properties of a timeline clip that keyframes animate.
enum class KeyProperty
{
	Opacity,   // 0..1
	PositionX, // pixels from the centre
	PositionY,
	Scale,    // 1: its fitted size
	Rotation, // degrees
	Volume,   // 0..1
	Count
};
const char* KeyPropertyName( KeyProperty property );

// How the value travels from a keyframe to the next.
enum class KeyCurve
{
	Linear,
	EaseIn,    // starts slowly
	EaseOut,   // arrives slowly
	EaseInOut, // both
	Hold,      // stays, then jumps at the next keyframe
	Count
};
const char* KeyCurveName( KeyCurve curve );
// The share (0..1) of the way covered at `f` (0..1) of the time.
float CurveAt( KeyCurve curve, float f );

struct Keyframe
{
	double time    = 0; // seconds from the clip's start (a track's volume: from the timeline's)
	float value    = 0;
	KeyCurve curve = KeyCurve::Linear; // towards the next keyframe
};

// The name ParamKeys give an effect's Mix (no parameter can have it: names have no '@').
constexpr const char* kMixParam = "@mix";

// Keyframes of one parameter of one of a timeline clip's effects.
struct ParamKeys
{
	int slot = 0;      // the effect's place in the clip's chain
	std::string param; // the parameter's name
	std::vector< Keyframe > keys;
};

// The value of a keyframe list at `local` (`fallback` without keyframes); `keys` in time order.
float EvaluateKeys( const std::vector< Keyframe >& keys, double local, float fallback );
// A keyframe list's keyframe within a millisecond of `local` (-1: none); setting one (replacing the one there).
int KeyIndex( const std::vector< Keyframe >& keys, double local );
void SetKeyIn( std::vector< Keyframe >& keys, double local, float value );

struct TimelineClip
{
	Clip clip;          // the media and its settings; clip.inPoint is where it starts in the media
	double start  = 0;  // seconds on the timeline
	double length = 4;  // seconds on the timeline
	BlendMode blend = BlendMode::Alpha; // how it lies over the tracks under it
	std::vector< Keyframe > keys[ (int)KeyProperty::Count ]; // in time order; none: the property holds its value
	std::vector< ParamKeys > paramKeys;                        // of its effects' parameters
	bool prepared = false; // runtime: its player, sound and effects were set up
	double End() const { return start + length; }
	// The clip's own value of a property (its opacity, position...), the one keyframes override.
	float& Field( KeyProperty property );
	float Field( KeyProperty property ) const { return const_cast< TimelineClip* >( this )->Field( property ); }
	bool Animated( KeyProperty property ) const { return !keys[ (int)property ].empty(); }
	// The value at `local` seconds from the clip's start: between keyframes it moves in a straight line, before the
	// first and after the last it holds them; without keyframes it is the field.
	float Evaluate( KeyProperty property, double local ) const;
	// Puts a keyframe at `local` (replacing one within a millisecond); removes the one there.
	void SetKey( KeyProperty property, double local, float value );
	bool RemoveKey( KeyProperty property, double local );
	int KeyAt( KeyProperty property, double local ) const; // -1: none within a millisecond
	// Every keyframe moves by `-seconds` (the clip's start moved on by that much while its content stays put).
	void ShiftKeys( double seconds );
	// The keyframes of an effect parameter (made when `create`; null when there are none).
	ParamKeys* FindParamKeys( int slot, const std::string& param, bool create = false );
	// Blend, keyframes and effect keyframes from `from` (a copy, a split's tail).
	void CopyLookFrom( const TimelineClip& from );
	// The times (from the clip's start) holding any keyframe, in order and once each.
	std::vector< double > KeyTimes() const;
	// Moves every keyframe at `from` (within a millisecond) to `to`, of any property or parameter.
	void MoveKeysAt( double from, double to );
	// Every keyframe at `local`, of any property or parameter: removed, or given `curve`.
	void RemoveKeysAt( double local );
	void SetCurveAt( double local, KeyCurve curve );
	// Sets the animated fields to their values at timeline time `t`.
	void Apply( double t );
	// The media's length (a movie, or a sound alone); 0: unknown or endless (a source).
	double MediaDuration() const;
	// The media time shown at timeline time `t`: from the in point on, at the clip's speed; past the media's end
	// (or out point) it starts again with the Loop play mode, and otherwise holds the last frame.
	double MediaTime( double t ) const;
};

struct TimelineTrack
{
	std::string name;
	bool audio      = false; // an audio track: its clips only sound
	float opacity   = 1.0f;
	float volume    = 1.0f;
	BlendMode blend = BlendMode::Alpha;
	bool mute       = false;
	bool solo       = false;
	// Where its picture goes: "" the composition, else the id of a canvas of the Advanced Output (a track naming a
	// canvas that is not there goes to the composition).
	std::string output;
	// The volume along the timeline: keyframes at moments of the timeline (seconds), drawn as a line over the
	// track, staying put when clips move. With any, the track's volume follows them instead of `volume`.
	std::vector< Keyframe > volumeKeys;
	bool volumeLine = false; // the line open for editing on the track
	EffectChain effects;
	std::vector< TimelineClip > clips; // in time order, not overlapping
	// The clip playing at `t` (-1: none).
	int ClipAt( double t ) const;
	// The track's volume at `t`: its keyframes', else `volume`.
	float VolumeAt( double t ) const;
};

struct TimelineBlock
{
	std::string name;
	double start       = 0;
	double end         = 8;
	BlockEnd endAction = BlockEnd::Next;
	int colour         = 0; // index into a palette
};

struct Timeline
{
	double bpm      = 120; // the show's tempo and metre, for the ruler and the snap
	int beatsPerBar = 4;
	double fps      = 25; // the timecode's frames per second
	// Following the timecode coming in (Preferences > Sync): the playhead is where the timecode says, `start`
	// being the timecode of the timeline's 0 (shows often begin at 01:00:00:00).
	bool followTimecode       = false;
	std::string timecodeStart = "00:00:00:00";
	std::vector< TimelineTrack > tracks; // index 0 is the bottom track
	std::vector< TimelineBlock > blocks; // in time order: cue N starts block N

	// Runtime, not saved: the playhead, whether it runs, and whether a block ended in black.
	double position = 0;
	bool playing    = false;
	bool black      = false;

	double SecondsPerBeat() const { return 60.0 / std::max( bpm, 1.0 ); }
	double SecondsPerBar() const { return SecondsPerBeat() * std::max( beatsPerBar, 1 ); }
	double Length() const; // the end of the last clip or block
	int BlockAt( double t ) const; // the block holding `t` (-1: none)
	// Moves the playhead on by `seconds` of playing, carrying out the end action of a block it leaves.
	void Advance( double seconds );
	// Cue N: block N from its start, playing.
	void Cue( int block );
	// The playhead to `t` (playing or not); a black ending is over.
	void Locate( double t );
	void SortBlocks();
	// Puts a clip on a track, overwriting what it covers there (as an editor's overwrite): those clips are cut
	// short, moved on or removed; one it lands in the middle of is cut in two (the second half a copy). Returns its
	// index on the track.
	int Place( int track, TimelineClip clip );
	// Cuts the clip at `t` in two (false if `t` is not inside it).
	bool Split( int track, int index, double t );
	// "HH:MM:SS:FF" and "bar.beat" of `t`.
	std::string Timecode( double t ) const;
	std::string BarsBeats( double t ) const;
};

// A copy of a clip's media and settings (effects and source state included), without player or sound: the
// caller sets those up.
Clip CopyClip( const Clip& clip );

// A deck, as in Resolume: a page of clips, with its own columns, over the same layers. The deck on show keeps its
// clips in the layers and the composition's columns; the others keep theirs here, one row per layer.
struct Deck
{
	std::string name;
	std::vector< std::string > columns;
	std::vector< std::vector< Clip > > rows; // empty for the deck on show
};

// A deck list with the first deck (a vector's initialiser list would copy, and clips do not copy).
inline std::vector< Deck > FirstDeck()
{
	std::vector< Deck > decks( 1 );
	decks[ 0 ].name = "Deck 1";
	return decks;
}

struct Composition
{
	std::string name = "Untitled";
	int width        = 1920;
	int height       = 1080;
	float master     = 1.0f;
	float audioVolume = 1.0f; // master volume of every clip's sound
	float speed      = 1.0f;
	double bpm       = 120.0;
	// The composition's frame rate: 0 follows the display (or the output's), else 24, 25, 30, 50 or 60. The
	// interface stays at the display's rate; the composition and the outputs get a new picture only this often.
	int frameRate    = 0;
	bool paused      = false;
	bool bypass      = false; // the whole output black
	float crossfader = 0.5f;  // 0: group A only, 1: group B only
	double beat      = 0.0; // beats since start (runtime): drives beat-synced effects and animations
	LaunchQuantize quantize = LaunchQuantize::Now;
	ClipTarget target       = ClipTarget::OwnLayer;
	std::vector< std::string > columns; // of the deck on show
	std::vector< Layer > layers;        // index 0 is the bottom layer
	EffectChain effects;
	std::vector< Deck > decks = FirstDeck();
	int deck = 0; // the deck on show
	Timeline timeline; // the Arrangement view

	int selectedLayer  = 0;  // the layer the Layer panel shows (and layer based launches go to)
	int selectedRow    = 0;  // the selected clip: its row and column
	int selectedColumn = -1;
	int activeColumn   = -1;

	static Composition MakeDefault();
	// What a new layer starts with (the Preferences' layer defaults; not saved with a composition).
	static inline BlendMode newLayerBlend           = BlendMode::Alpha;
	static inline TransitionMode newLayerTransition = TransitionMode::Fade;
	static inline float newLayerTransitionTime      = 0;
	int ColumnCount() const { return (int)columns.size(); }
	void AddLayer();
	// Removes a layer and its row of clips in every deck (the caller stops what plays from it first).
	void RemoveLayer( int layer );
	void AddColumn();
	int DeckCount() const { return (int)decks.size(); }
	// Adds an empty deck (as many columns as a new composition) at the end; does not show it.
	void AddDeck( const std::string& name );
	// Shows another deck in the grid; what plays keeps playing.
	void ShowDeck( int index );
	// Removes a deck that is not the only one (the caller stops what plays from it first).
	void RemoveDeck( int index );
	// The cell at deck/row/column, whichever deck is shown (null outside).
	Clip* ClipIn( int deck, int row, int column );
	// Calls f( clip, deck, row, column ) for every cell of every deck.
	template< typename F >
	void ForEachClip( F&& f )
	{
		for( int d = 0; d < (int)decks.size(); ++d )
			for( int r = 0; r < (int)layers.size(); ++r )
			{
				std::vector< Clip >* row = d == deck ? &layers[ r ].clips : r < (int)decks[ d ].rows.size() ? &decks[ d ].rows[ r ] : nullptr;
				if( row )
					for( int c = 0; c < (int)row->size(); ++c )
						f( ( *row )[ c ], d, r, c );
			}
	}
	Clip* SelectedClip();
	Clip* ClipAt( int row, int column );
	// The clip a layer plays, and the one it fades out during a transition (null: none).
	Clip* ActiveClip( int layer );
	Clip* OutgoingClip( int layer );
	// The layer playing the clip at row/column (of the deck on show, or of `deck`), or fading it out; -1 when it is
	// not on show.
	int LayerShowing( int row, int column ) const { return LayerShowingIn( deck, row, column ); }
	int LayerShowingIn( int deck, int row, int column ) const;
	// Makes every layer as wide as the column list.
	void Normalise();
};

// Saving and loading as JSON. Clips are stored by path; players are created by the caller. Without
// `withShownDeck` the text leaves out which deck is shown, which clips play and where the timeline's playhead is
// (for undo, where none is a step); with it a composition opens as it was saved, its clips playing (the caller
// starts their players). `bpm`, when not negative, is written instead of the composition's (a tempo that follows
// Link or a MIDI clock is no undo step).
std::string SaveComposition( const Composition& composition, bool withShownDeck = true, double bpm = -1 );
bool LoadComposition( const std::string& json, Composition& composition, std::string& error );
}
