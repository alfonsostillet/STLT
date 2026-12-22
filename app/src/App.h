#pragma once
#include <deque>
#include <functional>
#include <map>
#include <future>
#include <string>
#include <vector>
#include <memory>
#include "Composition.h"
#include "Preferences.h"
#include "History.h"
#include "Relink.h"
#include "audio/AudioEngine.h"
#include "audio/AudioInput.h"
#include "control/TempoSync.h"
#include "control/TimecodeInput.h"
#include "control/Feedback.h"
#include "control/RemoteInputs.h"
#include "fx/EffectRegistry.h"
#include "render/ClipLoader.h"
#include "render/Compositor.h"
#include "render/Fbo.h"
#include "render/FrameClock.h"
#include "output/AdvancedOutput.h"
#include "output/OutputRenderer.h"
#include "ui/Workspaces.h"
#include "nimslink/Library.h"
#include "nimslink/Link.h"

struct GLFWwindow;

namespace stltvj
{
struct LaunchOptions
{
	std::string capturePath; // write the window to this .bmp after `captureFrames` frames, then quit
	int captureFrames = 60;
	bool captureComposition = false; // the composition (at its own size) rather than the window
	int captureScreen       = 0;     // --capture-screen N: what screen N of the Advanced Output shows (from 1)
	struct ClipArg
	{
		int layer, column;
		std::string path;
		bool launch = true;
	};
	std::vector< ClipArg > clips;     // --clip layer,column,path (1-based, launched right away; --place: not launched)
	std::vector< ClipArg > trackLinks; // --link-track layer,column,"artist - title" (path holds the track)
	std::vector< ClipArg > sources;   // --source layer,column,effect-id (a generator, launched right away)
	struct EffectArg
	{
		std::string scope; // "comp", "layer:L" or "clip:L,C"
		std::string id;
	};
	std::vector< EffectArg > effects; // --fx scope=effect-id
	std::vector< std::pair< int, int > > launches; // --launch layer,column: clips of the restored session
	bool fresh = false;               // ignore the last session
	std::string composition;          // a composition to open at start (instead of the last session)
	bool listEffects = false;         // print the effect ids and plugin problems at start
	bool checkIsf    = false;         // --check-isf [FOLDER]: build and run every ISF shader found, then quit
	std::string isfFolder;            // and those in this folder too
	std::string outputSetup;          // --output-setup: an output setup (.json) or Resolume AdvancedOutput.xml to load
	int advancedOutputTab = -1;       // --advanced-output input|output: open the editor on that tab
	int width = 0, height = 0;        // window size override
	int oscPort = 0;                  // --osc PORT: listen for OSC on this port
	// --control-at FRAME,ADDRESS: the control (an address of control/Control.h, pressed) at that frame, as if the VJ
	// pressed its key then (for tests).
	std::vector< std::pair< int, std::string > > controlsAt;
	std::vector< std::string > drops; // --drop PATH (repeated): files dropped on the window at frame 3 (for tests)
};

// What the outputs show, as in Resolume's Output menu: nothing, the composition in a window or fullscreen on one
// display, or the Advanced Output setup (screens, slices, warps, masks). The setup is kept whatever the mode.
enum class OutputMode
{
	Off,
	Window,
	Fullscreen,
	Advanced,
};

class App
{
public:
	bool Init( const LaunchOptions& options );
	void Run();
	void Shutdown();
	// Builds and runs every ISF shader in the registry; prints each one's result and returns how many failed.
	int CheckIsf();

	// Actions shared by the panels and shortcuts.
	void LoadClip( int layer, int column, const std::string& path );
	void RemoveClip( int layer, int column );
	void MoveClip( int fromLayer, int fromColumn, int toLayer, int toColumn );
	// The two views, as in Ableton: Session (the deck of clips to launch) and Arrangement (the timeline). The
	// output shows the one in use.
	enum class View
	{
		Session,
		Arrangement
	};
	View view = View::Session;
	void SetView( View v );
	// Preferences (the Preferences window, Ctrl+,): saved at once; Apply passes them on (audio output, decoding,
	// layer defaults).
	Preferences prefs;
	bool showPreferences = false;
	void SavePreferences();
	void ApplyPreferences( bool restartAudio );
	int startViewPending = -1; // a view to switch to once the first frame is drawn (the start view)
	// The interface's size: the display's own scale times the user's zoom (prefs.interfaceScale). ZoomInterface
	// steps it by 10 % (+1 bigger, -1 smaller, 0 back to 100 %); the fonts and the style are rebuilt before the
	// next frame, and the panels keep their place.
	void ZoomInterface( int step );
	void SetInterfaceScale( float scale );
	float displayScale   = 1;
	float appliedUiScale = 0;
	double zoomShownUntil = 0; // the new size shows in the middle of the window for a moment
	double prefsSaveAt    = 0; // after a zoom: preferences.json is written once it has settled (and on quit)
	// STLT-CHASER (Output > Chaser): opens its editor on the Advanced Output's slices, which are kept written to
	// chaserStage for it.
	void OpenChaser();
	void UpdateChaserStage();
	std::string chaserStage, chaserStageText;
	double chaserStageChecked = 0;
	// STLT-CHASER's panels (Open Panel on the effect in a chain): the effects they show, drawn apart from the chains.
	std::vector< const Effect* > chaserPanels;
	// Every effect chain of the composition, layers and clips (all decks) with its remote-control scope ("" for a
	// deck not on show) and where it is, in words ("Layer 2", "Clip 1.3 Name").
	void ForEachEffectChain( const std::function< void( EffectChain&, const std::string& scope, const std::string& where ) >& f );
	bool HasEffect( const Effect* effect );
	// A chaser's sequence (0-based): at once, or with launch quantize on the next beat or bar, as clips go. The
	// panel, its sequence buttons and MIDI all go through here.
	void SetChaserSequence( Effect& effect, int sequence, bool now = false );
	int QueuedChaserSequence( const Effect* effect ) const; // the sequence waiting for its beat, -1: none
	// Every clip (all decks, and the timeline) to this fit; the number changed.
	int ResizeAllClips( FitMode fit );
	// The selected deck clip to the clipboard (Ctrl+C; with `cut`, Ctrl+X, it leaves the deck); pasted into the
	// selected cell (Ctrl+V). Its effects alone: Copy / Paste Effects (added after the target's own).
	void CopyClip( bool cut );
	void PasteClip();
	void CopyEffects();
	void PasteEffects();
	bool HasClipboardClip() const { return clipboard != nullptr; }
	bool HasClipboardEffects() const { return effectsClipboard != nullptr; }
	// Players, sounds, effects and sources of a clip made from saved settings (a copy, a paste). Later: its movie
	// and sound open in the background (RequestClip) instead of now.
	void PrepareClip( Clip& clip, bool later = false );
	// Has the ClipLoader open a clip's movie and sound; it shows as loading until TakeLoadedClips puts them in.
	void RequestClip( Clip& clip, bool urgent = false, bool soundAlone = false );
	void TakeLoadedClips();
	Clip* LoadingClip( uint64_t id );
	std::unique_ptr< Clip > clipboard, effectsClipboard;
	// The timeline: clips placed in time on tracks (see Timeline). Its playhead runs in either view.
	void TimelinePlay( bool play );
	void TimelineStop(); // stops and goes back to the start
	void TimelineCue( int block );
	void TimelineNextCue( int step );
	// A new timeline clip from a deck clip, a file or a source, at `start` on `track` (overwriting what it covers).
	int AddTimelineClip( int track, double start, Clip clip );
	int AddTimelineFile( int track, double start, const std::string& path );
	void UpdateTimeline( double dt );
	void PrepareTimelineClip( TimelineClip& clip, bool later = false );
	// A clip's trigger pressed (`down`) or released: a click on its picture, its key, MIDI pad or OSC message. What
	// it does depends on the clip's trigger style: Normal launches, Toggle launches or stops, Piano plays while held.
	void TriggerClip( int row, int column, bool down );
	// Decks: pages of clips over the same layers. What plays keeps playing when another deck is shown.
	void ShowDeck( int deck );
	void AddDeck(); // a new empty deck, shown
	void RemoveDeck( int deck );
	void DeleteLayer( int layer );
	// Move mode (the Move menu): clips are picked in the deck, then moved together. Playing clips keep playing.
	bool moveMode = false;
	std::vector< std::pair< int, int > > movePicked; // (row, column) of the picked clips
	void SetMoveMode( bool on );
	bool IsPicked( int row, int column ) const;
	void TogglePicked( int row, int column );
	void PickAllClips();
	// Moves the picked clips by `rows` and `columns` (columns are added when needed); false, with the reason in the
	// status bar, when they would leave the deck or land on clips that are not picked.
	bool MovePicked( int rows, int columns );
	// Launches the clip at row/column: on `onLayer`, else where the composition's clip target says (its own row's
	// layer, or the selected layer). With launch quantize set it waits for the next beat or bar unless `now`.
	// `fromDeck`: the deck the clip is in (-1: the one on show; another deck's clip is launched at once, unselected).
	// A launch or a clear is the VJ's: on a layer NIMS PRO LINK has (Layer::hand), NIMS goes off unless linkQuiet.
	void Launch( int row, int column, bool now = false, int onLayer = -1, int fromDeck = -1 );
	void LaunchColumn( int column, bool now = false );
	bool IsQueued( int row, int column ) const; // waiting for its beat (row -1: a column launch)
	// Plays the clip from cue point `cue` (0..7), launching it if it is not playing; nothing if the cue is not set.
	void JumpToCue( int row, int column, int cue );
	// Launches the next (step 1) or previous (-1) clip of a layer after the one playing, wrapping around.
	void LaunchNextClip( int layer, int step );
	// Launches the next or previous column after the one launched last.
	void LaunchNextColumn( int step );
	// The composition's transport: every playing clip backwards or forwards, or the whole composition paused.
	void SetAllDirections( int direction );
	void ClearLayer( int layer );
	// Selects the clip at row/column (and, with clips on their own rows' layers, its layer).
	void Select( int row, int column );
	void NewComposition();
	bool SaveCompositionTo( const std::string& path );
	bool OpenComposition( const std::string& path );
	void SetStatus( const std::string& message, bool error = false );
	void TapTempo();
	void ResyncBeat();

	// Effects and sources.
	void AddEffect( EffectChain& chain, const std::string& id, int position = -1 );
	void LoadGenerator( int layer, int column, const std::string& id );
	void RescanPlugins();
	std::vector< std::string > PluginFolders() const;
	void AddPluginFolder( const std::string& folder );
	void RemovePluginFolder( const std::string& folder );
	// Media files that moved (a disk with another letter or name, a folder copied elsewhere). The folders searched
	// for them, saved; the files the clips (every deck, the timeline) do not find; and finding them: RelinkClips
	// points the clips at the files found and, with `reload`, loads them again. It returns how many clips.
	std::vector< std::string > mediaFolders;
	void AddMediaFolder( const std::string& folder );
	void RemoveMediaFolder( const std::string& folder );
	struct MissingFile
	{
		std::string path;
		int clips = 0;
	};
	std::vector< MissingFile > MissingFiles();
	Relinker MakeRelinker( const std::vector< std::string >& extraFolders = {} ) const;
	int RelinkClips( Relinker& relinker, bool reload = true );
	std::string RelinkReport( const Relinker& relinker, int relinked ) const;
	bool showRelink = false; // the Missing Files window opens on the next frame

	// Outputs. SetOutputMode switches what is shown (`display`: the monitor for Fullscreen); ShowScreenOn puts a
	// screen of the Advanced Output setup on a display or in a window, and makes Advanced the mode.
	void SetOutputMode( OutputMode mode, const std::string& display = {} );
	// Advanced on; or, when it is on, back to the mode before it (Fullscreen on the same display, a window...).
	void ToggleAdvancedOutput();
	OutputMode beforeAdvanced = OutputMode::Off;
	std::string OutputModeLabel() const; // "Off", "Window", "Fullscreen on DELL U2415", "Advanced"
	void ShowScreenOn( size_t screen, OutputDevice device, const std::string& display = {} );
	void StopOutputs() { SetOutputMode( OutputMode::Off ); }
	OutputMode outputMode = OutputMode::Off;
	std::string outputDisplay; // the display of Fullscreen, or the one a Window opens on ("": the system's choice)
	// The composition to other programs whatever the mode (Output > Composition output sharing): over the network
	// (NDI), and on this computer (Spout on Windows, Syphon on macOS). Kept with the output mode.
	bool shareCompositionNdi   = false;
	bool shareCompositionLocal = false;
	void SetCompositionSharing( bool ndi, bool local );
	bool testCard = false;          // every output draws its slices as numbered grids (Output > Show Test Card)
	double identifyUntil = 0;       // until then, each display shows its number, name and size (Output > Identify Displays)
	// The composition as a PNG in Documents/STLT/Snapshots, written on a thread of its own (the show goes on): its
	// path, "" if it cannot be taken. The status line says when it is saved.
	std::string TakeSnapshot();
	std::future< bool > snapshotJob;
	std::string snapshotPath;
	bool SaveOutputPreset( const std::string& name );
	bool LoadOutputPreset( const std::string& name );
	std::vector< std::string > OutputPresets() const;
	bool ImportResolumeOutput( const std::string& path );
	std::string OutputPresetDirectory() const;
	// The Advanced Output setup is edited live, and kept only when saved: SaveOutputSetup writes it,
	// RevertOutputSetup goes back to the saved one. Unsaved edits are not kept when the app closes.
	bool OutputUnsaved() const;
	void SaveOutputSetup();
	void RevertOutputSetup();
	std::string savedOutput;            // the setup as last saved
	int outputSavePrompt     = 0;       // asking whether to save the setup: 1 the editor is closing, 2 the app is quitting
	bool advancedEditorWasOpen = false; // to catch the editor closing with unsaved edits

	// Undo and redo of the composition and the output setup (Ctrl+Z, Ctrl+Shift+Z or Ctrl+Y). Steps are recorded
	// when an edit ends: a value dragged, a field left, a menu choice, a drop.
	bool Undo();
	bool Redo();
	History history;

	// Remote control: OSC, MIDI and the computer's keyboard (see control/Control.h for the addresses). Learning:
	// the next key, MIDI note or controller is mapped to learnTarget, the control last clicked.
	bool ApplyControl( const std::string& address, bool hasValue, float value, bool momentary = false, float previous = 0 );
	void SaveControlSettings() const;
	// Shortcut presets: the key and MIDI maps saved by name (in the settings folder) or to a file. The maps in use
	// are kept between sessions whatever project is open; `shortcutPreset` names the preset they came from.
	std::vector< std::string > ShortcutPresets() const;
	bool SaveShortcutPreset( const std::string& name );
	bool LoadShortcutPreset( const std::string& name );
	bool DeleteShortcutPreset( const std::string& name );
	bool ExportShortcuts( const std::string& path );
	bool ImportShortcuts( const std::string& path );
	// Whether the maps differ from the preset they came from (or there is none and they are not empty).
	bool ShortcutsChanged() const { return control.SaveShortcuts() != shortcutPresetText; }
	std::string ShortcutPresetDirectory() const;
	std::string shortcutPresetText; // the maps of the preset in use (control.preset), as loaded or saved
	ControlSettings control;
	// Tempo and beat from Ableton Link or a MIDI clock (Preferences > Sync). Before `remote`, whose MIDI threads
	// feed it, so that it outlives them.
	TempoSync tempoSync;
	// The timecode the timeline can follow (Preferences > Sync; the timeline's TC button). Before `remote` too.
	TimecodeInput timecode;
	bool timecodeLocked = false; // the timeline follows a timecode that is coming in
	double timecodeRetried = 0;  // when a source that would not open was last tried again
	bool FollowTimecode( double dt );
	RemoteInputs remote;
	AudioEngine audio;
	// The sound coming in, for parameters that follow it: opened while an animation listens (and closed ten seconds
	// after the last stops), measured every frame into the animations' clock.
	AudioInput audioInput;
	double audioInputTried = -1e9;
	int audioInputViewed   = 0; // frames for which the input stays open because its meters are on screen
	double undoBpm = 120; // the BPM undo steps hold: frozen while the tempo comes from outside
	void ApplySync();
	void UpdateAudioInput( double now, double dt );
	// NIMS PRO LINK (AppNimsLink.cpp): Traktor's decks from the DJ's computer. Clips linked to a track play on their layer
	// when it plays, at its place; the deck that is on can lead the tempo and its stems move parameters.
	nimslink::Receiver nimslink;
	double nimslinkTried = -1e9;
	std::vector< nimslink::Source > linkSources; // as of this frame
	uint32_t linkLeadSource = 0; // the deck that is on: its transmitter and deck (linkLeadDeck -1: none)
	int linkLeadDeck        = -1;
	float linkStems[ 5 ]    = {}; // its stems and level, for the animations
	struct LinkFollow
	{
		double shown = 0; // the track position the clip shows, moving smoothly towards the deck's
		int jumps    = -1;
		uint32_t source = 0;
		int deck        = -1;
	};
	std::map< int, LinkFollow > linkFollow; // by layer
	void UpdateNimsLink( double dt );
	// The NIMS switch (the toolbar's NIMS button, like Ableton Link's LINK): on, each layer plays the clip linked to the
	// track that plays, following it and its fader; off, NIMS PRO LINK touches no clip (the decks still show, and the
	// tempo and stems still follow Traktor as Preferences > Sync says). A clip launched or stopped by hand on a layer NIMS
	// has (Layer::hand) turns it off, so the VJ is never locked out; on again, every linked clip comes back at its
	// track's place. Its own launches, and clears that are nobody's doing (a deck or a layer removed), run with linkQuiet.
	bool nimsActive = true;
	void SetNimsActive( bool on );
	bool linkQuiet = false;
	struct QuietLink
	{
		bool& flag;
		bool was;
		explicit QuietLink( bool& f ) : flag( f ), was( f ) { flag = true; }
		~QuietLink() { flag = was; }
	};
	// Links a clip to a track: the clip plays when the track does. A track has one clip: any other clip linked to it is
	// unlinked (in every deck).
	void LinkClipToTrack( Clip& clip, nimslink::TrackId track ); // by value: it may be another clip's, unlinked here
	// Unlinks every clip linked to `track`.
	void UnlinkTrack( nimslink::TrackId track );
	// The tracks the decks have had, remembered between sessions (traktor-tracks.json in the settings folder) for the
	// NIMS Links panel.
	nimslink::TrackLibrary trackLibrary;
	bool trackLibraryLoaded = false;
	std::map< std::pair< uint32_t, int >, std::string > linkRemembered; // by transmitter and deck: what was last remembered
	void SaveTrackLibrary();
	// The deck (transmitter index in linkSources, deck) whose loaded track `clip` belongs to; false when none.
	bool LinkDeckFor( const Clip& clip, int& source, int& deck ) const;
	std::string LinkDeckName( int source, int deck ) const; // "A", or "DJ-LAPTOP A" with more than one transmitter
	void ReleaseStuckMouse(); // clears a mouse button left held when its window closed mid-press
	// Drops whatever the interface still holds from a window that went away (a press, an item being dragged, a
	// menu, keys) and gives the main window the focus back: after the Advanced Output editor closes, and on Ctrl+T.
	void ResetInterfaceInput();
	// Ctrl+T, from the interface or an output window: the way back when an output covers the screen or the
	// interface stops answering. The Advanced Output editor closes (its edits kept), a fullscreen or Advanced
	// output goes to a window, and the interface gets the mouse and keyboard back.
	void SafetyExit();
	void RestartAudioInput() { audioInput.Stop(); audioInputTried = -1e9; }
	bool learning  = false; // mapping mode: a click picks a control, the next key or MIDI message maps it
	bool learnKeys = false; // mapping keys of the computer's keyboard (Ctrl+K), else MIDI (Ctrl+M)
	// Turns keyboard or MIDI mapping on, or off when it is the one on.
	void ToggleMapping( bool keys );
	std::string learnTarget;
	MappingTarget learnMapTarget = MappingTarget::Position; // what new mappings act on (when their control can follow it)
	// The address a mapping acts on now (its target applied to the selection).
	std::string MappedAddress( const std::string& address, MappingTarget target ) const
	{
		return Retarget( address, target, composition.selectedLayer, composition.selectedRow, composition.selectedColumn );
	}
	std::string lastControl; // the last message, for the panel

	// Panel state.
	Composition composition;
	Compositor compositor;
	std::unique_ptr< ClipLoader > clipLoader;
	// The clips that played when the composition was saved: they play again once loaded (if their layer is free).
	struct Resume
	{
		uint64_t id = 0;
		int layer = -1, deck = 0, row = -1, column = -1;
	};
	std::vector< Resume > resumes;
	// The composition being opened: its report waits for its clips.
	struct Opening
	{
		std::string path;
		int clips = 0, loaded = 0, failures = 0;
		std::string relinked; // what was found in a new place, for the status
		double start = 0, workerSeconds = 0;
		bool active = false;
	};
	Opening opening;
	std::unique_ptr< EffectRegistry > registry;
	std::vector< std::string > extraPluginFolders; // added by the user, besides the default ones
	FrameInfo frame;
	// The Advanced Output has two setups: the deck's (Grid) for the Session view and the timeline's for the
	// Arrangement view, whose tracks can go to its screens. The one of the view in use is on show.
	AdvancedOutputSetup advancedOutput; // the Grid's
	AdvancedOutputSetup timelineOutput;
	AdvancedOutputSetup& LiveOutput() { return view == View::Arrangement ? timelineOutput : advancedOutput; }
	// The setup the Advanced Output editor works on (its Grid and Timeline tabs): 0 the Grid's, 1 the timeline's.
	int outputTab = 0;
	AdvancedOutputSetup& EditedOutput() { return outputTab == 1 ? timelineOutput : advancedOutput; }
	bool EditingLive() const { return ( outputTab == 1 ) == ( view == View::Arrangement ); }
	// What draws the edited setup's screens: the live renderer, or one of its own for the setup not on show.
	OutputRenderer& EditedRenderer() { return EditingLive() ? outputs : editOutputs; }
	std::string OutputText() const { return SaveOutputSetups( advancedOutput, timelineOutput ); }
	// The Composition Monitor's source (Modul8 style buttons): the composition, every screen side by side, one
	// screen, or one layer (a timeline track in the Arrangement view) alone.
	enum class MonitorSource
	{
		Composition,
		Multiview,
		Screen,
		Layer
	};
	MonitorSource monitorSource = MonitorSource::Multiview;
	int monitorScreen = 0, monitorLayer = 0;
	bool monitorShown = false; // the monitor drew last frame (its screens and layer are drawn for it)
	OutputRenderer outputs;      // the setup on show: shown in Advanced mode, drawn for the editor's views and the monitor
	OutputRenderer editOutputs;  // the other setup, while the editor works on it
	OutputRenderer quickOutputs; // the composition alone, in a window or fullscreen (Window and Fullscreen modes)
	AdvancedOutputSetup quickOutput;
	Workspaces workspaces;
	PanelVisibility panels;
	Fbo preview;
	GLFWwindow* window = nullptr;

	std::string compositionPath;
	std::string browserDirectory;
	std::vector< std::string > droppedPaths; // from the OS, placed by the clip grid on the next frame
	float dropX = 0, dropY = 0;              // where they were dropped, in screen coordinates
	std::string status;
	bool statusIsError     = false;
	double statusTime      = 0;
	std::deque< float > frameTimes;   // ms, for the performance panel
	std::deque< float > compositionTimes; // ms between the composition's own frames (its frame rate, top right)
	double lastCompositionFrame = 0;
	std::vector< double > taps;
	std::string configDir;
	bool quitRequested = false;

private:
	void Frame();
	void ApplyUiScale();
	void UpdatePlayback( double dt );
	// How far the composition moves this frame, given what the system clock measured (render/FrameClock.h).
	double FrameStep( double measured );
	std::unique_ptr< FrameClock > frameClock;

	// The composition's own frame rate (Composition.frameRate): time gathered since its last picture.
	double compositionTime = 0;

public:
	double FramePeriod() const { return frameClock ? frameClock->Period() : 0; }
	bool ClockLocked() const { return frameClock && frameClock->Locked(); }
	// The display's refresh rate, as the frame clock measured it (60 until it knows).
	double DisplayRate() const { return FramePeriod() > 0 ? 1.0 / FramePeriod() : 60.0; }
	// The rate the composition and the outputs get new pictures at: its own, or the display's.
	double CompositionRate() const { return composition.frameRate > 0 ? composition.frameRate : DisplayRate(); }

private:
	void DrawUi();
	void Capture();
	ClipPlayer* PlayerAt( int layer, int column );
	void RestoreEffects(); // turns the effects of a just-loaded composition into live ones
	void SavePluginFolders() const;
	void SaveMediaFolders() const;
	History::State Snapshot() const;
	void PollRemote();
	// Controllers' lights for the MIDI mappings (control/Feedback.h): what each mapped pad shows, sent when it
	// changes; `off` turns them all off (when the app closes).
	void UpdateLights( bool off = false );
	Light LightFor( const std::string& address );
	struct LightSent
	{
		std::string device;
		MidiKey key;
		std::vector< unsigned char > message;
	};
	std::map< std::string, LightSent > lightsSent; // by device and key
	int lightsVersion = -1;
	void PollKeyboard();
	void UpdateAudio();
	// The Preview Monitor plays the selected clip even when it is not playing on its layer, with the clip's own
	// player (started for the preview and stopped when another clip is selected).
	void UpdatePreview( double dt );
	ClipPlayer* previewPlayer = nullptr;
	void UpdateQuickOutput();
	// Ends a layer's transition: the outgoing clip stops.
	void FinishTransition( int layer );
	// Stops the clip at row/column wherever it plays or fades out.
	void StopCell( int row, int column, int deck = -1 ); // deck -1: the one on show
	struct QueuedLaunch
	{
		int layer;       // the layer it goes to (-1: the whole column)
		int row, column; // the clip
		double beat;     // when it goes
	};
	std::vector< QueuedLaunch > queuedLaunches;
	struct QueuedParam
	{
		const Effect* effect;
		int param;
		float value;
		double beat;
	};
	std::vector< QueuedParam > queuedParams; // effect values waiting for their beat (a chaser's sequence)
	void RunQueuedLaunches( bool all );
	void SaveOutputMode() const;
	std::string quickOutputKey; // what quickOutput was made for
	std::vector< std::pair< int, std::string > > keysHeld; // mapped keys down (ImGuiKey), to release them
	double lastRemoteConfigure = -1e9;
	std::map< int, float > lastMidiValues; // by note or controller: buttons act on the press
	std::map< std::pair< int, size_t >, std::string > midiHeld; // by note or controller and map held: the address it pressed
	std::map< std::string, float > lastOscValues; // by address: a 0 after a press is a release (Piano clips)
	// Takes a composition back to an earlier state, keeping the players, generators and effects that are still
	// there (playback goes on) and opening the rest.
	void RestoreComposition( const std::string& text );
	bool wasEditing   = false;
	double lastRecord = 0;

	LaunchOptions options;
	double lastTime  = 0;
	double startTime = 0;
	int frameCount  = 0;
	bool outputVsync = false;
};
}
