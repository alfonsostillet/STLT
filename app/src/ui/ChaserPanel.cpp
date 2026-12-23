#include "ui/ChaserPanel.h"
#include <imgui.h>
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <functional>
#include <string>
#include <vector>
#include "App.h"
#include "control/Control.h"
#include "ui/ControlUi.h"
#include "ui/EffectsUi.h"
#include "ui/Theme.h"
#include "ui/Widgets.h"

namespace stltvj
{
namespace
{
constexpr float IM_PI = 3.14159265358979f;
const char* const kPlayingMark = "\xe2\x96\xb6 "; // the plugin marks the playing sequence's button with "▶ "

// What the panel being drawn acts on.
struct Ctx
{
	App& app;
	Effect& effect;
	std::string scope; // the chain's remote-control address ("" for a deck not on show: nothing to map)
	int slot;
	void Map( const std::string& paramName ) const
	{
		if( !scope.empty() )
			MapTarget( app, EffectParamAddress( scope, slot, paramName ) );
	}
	// One button of a parameter's row, mapped on its own (row "": its own choices; "animate", "unit", "beats").
	void MapButton( const std::string& paramName, const std::string& row, int choice ) const
	{
		if( !scope.empty() )
			MapTarget( app, EffectButtonAddress( scope, slot, paramName, row, choice ) );
	}
};

int OptionIndex( const ParamInfo& p, float value )
{
	int current = 0;
	float best  = 1e30f;
	for( int k = 0; k < (int)p.optionValues.size(); ++k )
		if( std::fabs( p.optionValues[ k ] - value ) < best )
		{
			best    = std::fabs( p.optionValues[ k ] - value );
			current = k;
		}
	return current;
}

std::string Plain( const std::string& name )
{
	return name.rfind( kPlayingMark, 0 ) == 0 ? name.substr( std::char_traits< char >::length( kPlayingMark ) ) : name;
}

// A row of buttons side by side filling the width, the chosen one lit. Returns the one clicked, or -1. `map`, after
// each button, gives it a MIDI or key mapping of its own.
int Segmented( const std::vector< std::string >& labels, int chosen, const std::vector< const char* >& tips = {},
               const std::function< void( int ) >& map = {} )
{
	int clicked   = -1;
	float spacing = Ui( 2 );
	float width   = ( ImGui::GetContentRegionAvail().x - spacing * ( labels.size() - 1 ) ) / (float)labels.size();
	for( int k = 0; k < (int)labels.size(); ++k )
	{
		if( k > 0 )
			ImGui::SameLine( 0, spacing );
		bool on = k == chosen;
		if( on )
		{
			ImGui::PushStyleColor( ImGuiCol_Button, ImGui::ColorConvertU32ToFloat4( theme::Accent ) );
			ImGui::PushStyleColor( ImGuiCol_ButtonHovered, ImGui::ColorConvertU32ToFloat4( theme::Accent ) );
			ImGui::PushStyleColor( ImGuiCol_Text, ImGui::ColorConvertU32ToFloat4( theme::OnAccent ) );
		}
		ImGui::PushID( k );
		if( ImGui::Button( labels[ k ].c_str(), ImVec2( width, 0 ) ) )
			clicked = k;
		ImGui::PopID();
		if( on )
			ImGui::PopStyleColor( 3 );
		if( k < (int)tips.size() && tips[ k ] && ImGui::IsItemHovered( ImGuiHoveredFlags_DelayNormal ) )
			Tip( "%s", tips[ k ] );
		if( map )
			map( k );
	}
	return clicked;
}

// A small knob beside a menu: a click steps to the next choice (round), the wheel steps either way (stopping at the
// ends). Returns whether `current` changed.
bool OptionKnob( int& current, int count )
{
	float size = ImGui::GetFrameHeight();
	ImVec2 at  = ImGui::GetCursorScreenPos();
	ImGui::InvisibleButton( "##knob", ImVec2( size, size ) );
	ImGui::SetItemKeyOwner( ImGuiKey_MouseWheelY );
	bool changed = false;
	if( ImGui::IsItemClicked( ImGuiMouseButton_Left ) && count > 0 )
	{
		current = ( current + 1 ) % count;
		changed = true;
	}
	if( ImGui::IsItemHovered() && ImGui::GetIO().MouseWheel != 0 && count > 0 )
	{
		int next = std::clamp( current + ( ImGui::GetIO().MouseWheel > 0 ? 1 : -1 ), 0, count - 1 );
		changed  = next != current;
		current  = next;
	}
	if( ImGui::IsItemHovered( ImGuiHoveredFlags_DelayNormal ) )
		Tip( "Click: the next choice. Wheel: up or down the list." );
	ImDrawList* draw = ImGui::GetWindowDrawList();
	ImVec2 c( at.x + size * 0.5f, at.y + size * 0.5f );
	float r = size * 0.5f - Ui( 1.5f );
	draw->AddCircleFilled( c, r, ImGui::IsItemHovered() ? theme::RaisedHover : theme::Raised );
	draw->AddCircle( c, r, theme::Edge, 0, Ui( 1 ) );
	float t     = count > 1 ? (float)current / (float)( count - 1 ) : 0.5f;
	float angle = 0.75f * IM_PI + 1.5f * IM_PI * t;
	draw->AddLine( c, ImVec2( c.x + std::cos( angle ) * r * 0.8f, c.y + std::sin( angle ) * r * 0.8f ), theme::Accent, Ui( 2 ) );
	return changed;
}

void Label( const char* text )
{
	ImGui::TableNextRow();
	ImGui::TableSetColumnIndex( 0 );
	ImGui::AlignTextToFramePadding();
	ImGui::TextColored( ImGui::ColorConvertU32ToFloat4( theme::TextSoft ), "%s", text );
	ImGui::TableSetColumnIndex( 1 );
}

// A parameter's name that opens its menu: reset and beat animation (as in the chains).
void NameWithMenu( Effect& effect, int i )
{
	const ParamInfo& p = effect.Params()[ i ];
	ImGui::TableNextRow();
	ImGui::TableSetColumnIndex( 0 );
	ImGui::AlignTextToFramePadding();
	bool moving = effect.Anim( i ).mode != AnimMode::Off;
	ImGui::PushStyleColor( ImGuiCol_Text, ImGui::ColorConvertU32ToFloat4( moving ? theme::Accent : theme::TextSoft ) );
	std::string label = p.displayName;
	ImVec2 size       = ImGui::CalcTextSize( label.c_str() );
	if( ImGui::Selectable( label.c_str(), false, 0, ImVec2( size.x, 0 ) ) )
		ImGui::OpenPopup( "##menu" );
	ImGui::PopStyleColor();
	if( ImGui::BeginPopup( "##menu" ) )
	{
		ImGui::TextDisabled( "%s", label.c_str() );
		if( ImGui::MenuItem( "Reset to Default" ) )
		{
			effect.SetValue( i, p.defaultValue );
			effect.Anim( i ) = Animation{};
		}
		if( p.IsAnimatable() )
			AnimationControls( effect.Anim( i ), p.min, p.max );
		ImGui::EndPopup();
	}
	ImGui::TableSetColumnIndex( 1 );
}

// One parameter as a row of the panel's table: menus with their knob, switches as buttons, colours, faders. Returns
// how many parameters it drew (a colour takes three).
int ParamRow( const Ctx& ctx, int i )
{
	Effect& effect                         = ctx.effect;
	const std::vector< ParamInfo >& params = effect.Params();
	const ParamInfo& p                     = params[ i ];
	ImGui::PushID( i );
	int used = 1;
	auto kindAt = [ & ]( int k ) { return k < (int)params.size() ? params[ k ].kind : ParamKind::Float; };
	if( p.kind == ParamKind::Red && kindAt( i + 1 ) == ParamKind::Green && kindAt( i + 2 ) == ParamKind::Blue )
	{
		used              = 3;
		std::string label = p.displayName;
		if( label.size() > 4 && label.compare( label.size() - 4, 4, " Red" ) == 0 )
			label = label.substr( 0, label.size() - 4 ) + " Color";
		Label( label.c_str() );
		float c[ 3 ] = { effect.Value( i ), effect.Value( i + 1 ), effect.Value( i + 2 ) };
		ImGui::SetNextItemWidth( -FLT_MIN );
		if( ImGui::ColorEdit3( "##colour", c, ImGuiColorEditFlags_Float | ImGuiColorEditFlags_NoOptions ) )
			for( int k = 0; k < 3; ++k )
				effect.SetValue( i + k, c[ k ] );
		ImGui::PopID();
		return used;
	}
	switch( p.kind )
	{
	case ParamKind::Option:
	{
		Label( p.displayName.c_str() );
		int current = OptionIndex( p, effect.Value( i ) );
		int count   = (int)p.options.size();
		float knob  = ImGui::GetFrameHeight();
		ImGui::SetNextItemWidth( ImGui::GetContentRegionAvail().x - knob - Ui( 4 ) );
		const char* preview = current < count ? p.options[ current ].c_str() : "";
		if( ImGui::BeginCombo( "##v", preview ) )
		{
			for( int k = 0; k < count; ++k )
			{
				ImGui::PushID( k );
				if( ImGui::Selectable( p.options[ k ].empty() ? " " : p.options[ k ].c_str(), k == current ) && k < (int)p.optionValues.size() )
					effect.SetValue( i, p.optionValues[ k ] );
				ImGui::PopID();
			}
			ImGui::EndCombo();
		}
		ctx.Map( p.name );
		ImGui::SameLine( 0, Ui( 4 ) );
		if( OptionKnob( current, count ) && current < (int)p.optionValues.size() )
			effect.SetValue( i, p.optionValues[ current ] );
		break;
	}
	case ParamKind::Bool:
	{
		Label( p.displayName.c_str() );
		bool on = effect.Value( i ) >= 0.5f;
		int hit = Segmented( { "Off", "On" }, on ? 1 : 0, {}, [ & ]( int k ) { ctx.MapButton( p.name, "", k ); } );
		if( hit >= 0 )
			effect.SetValue( i, hit == 1 ? 1.0f : 0.0f );
		break;
	}
	case ParamKind::Event:
		Label( "" );
		if( ImGui::Button( p.displayName.c_str(), ImVec2( -FLT_MIN, 0 ) ) )
			effect.Trigger( i );
		ctx.Map( p.name );
		break;
	case ParamKind::Text:
	case ParamKind::File:
	case ParamKind::Buffer: break;
	default:
	{
		NameWithMenu( effect, i );
		bool animated = effect.Anim( i ).mode != AnimMode::Off;
		bool integer  = p.kind == ParamKind::Integer;
		float value   = effect.EffectiveValue( i );
		float lo = std::min( p.min, p.max ), hi = std::max( p.min, p.max );
		ImGui::SetNextItemWidth( -FLT_MIN );
		if( FilledSlider( "##v", &value, lo, hi, integer ? "%.0f" : ( hi - lo > 50 ? "%.1f" : "%.3f" ) ) && !animated )
			effect.SetValue( i, integer ? std::round( value ) : value );
		float reset = effect.Value( i );
		if( ResetValue( &reset, p.defaultValue ) )
		{
			effect.SetValue( i, reset );
			effect.Anim( i ) = Animation{};
		}
		ctx.Map( p.name );
		break;
	}
	}
	ImGui::PopID();
	return used;
}

// The sequence knob: one dot per sequence on a 270-degree arc (the first at the far left, the last at the far
// right), the pointer on the one playing. Drag up or down, turn the wheel or click a dot; with launch quantize the
// choice waits for its beat (its dot blinks cyan). Mapped to one MIDI knob: its travel split into as many parts.
void SequenceKnob( const Ctx& ctx, int sequenceParam, const std::vector< std::string >& names )
{
	App& app        = ctx.app;
	Effect& effect  = ctx.effect;
	int count       = (int)names.size();
	int current     = std::clamp( (int)std::lround( effect.Value( sequenceParam ) ), 0, std::max( count - 1, 0 ) );
	int queued      = app.QueuedChaserSequence( &effect );
	float size      = Ui( 76 );
	ImVec2 at       = ImGui::GetCursorScreenPos();
	ImVec2 c( at.x + size * 0.5f, at.y + size * 0.5f );
	float r = size * 0.5f - Ui( 2 );

	// Dragging: where the pointer is, chosen when the mouse lets go.
	static float dragAccum = 0, dragTravel = 0;
	static int dragStart   = 0;
	ImGui::InvisibleButton( "##sequenceKnob", ImVec2( size, size ) );
	ImGui::SetItemKeyOwner( ImGuiKey_MouseWheelY );
	ctx.Map( effect.Params()[ sequenceParam ].name );
	ImGuiIO& io  = ImGui::GetIO();
	int pointing = -1;
	if( ImGui::IsItemActivated() )
	{
		dragAccum  = 0;
		dragTravel = 0;
		dragStart  = queued >= 0 ? queued : current;
	}
	float stepPixels = Ui( 14 );
	if( ImGui::IsItemActive() && count > 0 )
	{
		dragAccum -= io.MouseDelta.y;
		dragTravel += std::fabs( io.MouseDelta.x ) + std::fabs( io.MouseDelta.y );
		pointing = std::clamp( dragStart + (int)std::lround( dragAccum / stepPixels ), 0, count - 1 );
	}
	if( ImGui::IsItemDeactivated() && count > 0 )
	{
		int chosen;
		if( dragTravel < Ui( 3 ) )
		{
			// A click: the dot nearest the mouse.
			ImVec2 m    = io.MousePos;
			float angle = std::atan2( m.y - c.y, m.x - c.x );
			if( angle < 0.75f * IM_PI )
				angle += 2 * IM_PI;
			float t = ( angle - 0.75f * IM_PI ) / ( 1.5f * IM_PI );
			if( t > 1 ) // in the gap at the bottom: the nearer end
				t = t < 1 + 1.0f / 6.0f ? 1.0f : 0.0f;
			chosen = count > 1 ? (int)std::lround( t * ( count - 1 ) ) : 0;
		}
		else
			chosen = std::clamp( dragStart + (int)std::lround( dragAccum / stepPixels ), 0, count - 1 );
		app.SetChaserSequence( effect, chosen );
		queued = app.QueuedChaserSequence( &effect );
	}
	if( ImGui::IsItemHovered() && io.MouseWheel != 0 && count > 0 )
	{
		int from = queued >= 0 ? queued : current;
		int next = std::clamp( from + ( io.MouseWheel > 0 ? 1 : -1 ), 0, count - 1 );
		if( next != from )
			app.SetChaserSequence( effect, next );
		queued = app.QueuedChaserSequence( &effect );
	}
	if( ImGui::IsItemHovered( ImGuiHoveredFlags_DelayNormal ) && !ImGui::IsItemActive() )
		Tip( "The sequence: drag up or down, turn the wheel, or click a dot.\n"
		     "Map one MIDI knob to it (Ctrl+M): its travel is split into one part per sequence.\n"
		     "With Launch on the beat or bar the new sequence waits for it, as clips do." );

	ImDrawList* draw = ImGui::GetWindowDrawList();
	draw->AddCircleFilled( c, r, ImGui::IsItemHovered() || ImGui::IsItemActive() ? theme::RaisedHover : theme::Raised );
	draw->AddCircle( c, r, theme::Edge, 0, Ui( 1 ) );
	float ring = r * 0.8f;
	auto angleOf = [ & ]( int k ) { return count > 1 ? 0.75f * IM_PI + 1.5f * IM_PI * (float)k / (float)( count - 1 ) : 1.5f * IM_PI; };
	auto onRing  = [ & ]( float angle, float radius ) { return ImVec2( c.x + std::cos( angle ) * radius, c.y + std::sin( angle ) * radius ); };
	draw->PathArcTo( c, ring, 0.75f * IM_PI, 2.25f * IM_PI, 48 );
	draw->PathStroke( theme::Line, 0, Ui( 1 ) );
	float spacing = count > 1 ? ring * 1.5f * IM_PI / (float)( count - 1 ) : ring;
	float dot     = std::clamp( spacing * 0.32f, Ui( 1.2f ), Ui( 2.6f ) );
	bool blink    = std::fmod( ImGui::GetTime(), 0.5 ) < 0.25;
	for( int k = 0; k < count; ++k )
	{
		ImVec2 p = onRing( angleOf( k ), ring );
		if( k == current )
			draw->AddCircleFilled( p, dot * 1.45f, theme::Accent );
		else if( k == queued )
			draw->AddCircleFilled( p, dot * 1.35f, blink ? theme::Queued : theme::TextFaint );
		else
			draw->AddCircleFilled( p, dot, theme::TextFaint );
		if( k == pointing && k != current )
			draw->AddCircle( p, dot * 2.0f, theme::Text, 0, Ui( 1 ) );
	}
	int shown   = pointing >= 0 ? pointing : current;
	float angle = angleOf( shown );
	ImU32 hand  = pointing >= 0 && pointing != current ? theme::Text : theme::Accent;
	draw->AddLine( c, onRing( angle, r * 0.58f ), hand, Ui( 2.5f ) );
	draw->AddCircleFilled( c, Ui( 3.5f ), hand );

	// Beside it: the name, and under it the one pointed at or waiting.
	ImGui::SameLine( 0, Ui( 10 ) );
	ImGui::BeginGroup();
	ImGui::Dummy( ImVec2( 0, size * 0.5f - ImGui::GetTextLineHeight() * 1.2f ) );
	ImGui::PushTextWrapPos( 0 );
	ImGui::PushFont( Fonts().bold );
	if( count == 0 )
		ImGui::TextColored( ImGui::ColorConvertU32ToFloat4( theme::TextDim ), "No sequences" );
	else
		ImGui::TextColored( ImGui::ColorConvertU32ToFloat4( theme::Accent ), "%s", names[ current ].c_str() );
	ImGui::PopFont();
	if( count == 0 )
		ImGui::TextColored( ImGui::ColorConvertU32ToFloat4( theme::TextFaint ), "Draw them in Output > Chaser..." );
	else if( pointing >= 0 && pointing != current )
		ImGui::TextColored( ImGui::ColorConvertU32ToFloat4( theme::Text ), "-> %s", names[ pointing ].c_str() );
	else if( queued >= 0 && queued < count )
	{
		const char* when = app.composition.quantize == LaunchQuantize::Bar ? "bar" : "beat";
		ImGui::TextColored( ImGui::ColorConvertU32ToFloat4( blink ? theme::Queued : theme::TextDim ), "%s on the next %s", names[ queued ].c_str(), when );
	}
	else
		ImGui::TextColored( ImGui::ColorConvertU32ToFloat4( theme::TextFaint ), "%d of %d", current + 1, count );
	ImGui::PopTextWrapPos();
	ImGui::EndGroup();
	ImGui::SetCursorScreenPos( ImVec2( at.x, at.y + size ) );
	ImGui::Dummy( ImVec2( 0, Ui( 2 ) ) );
}

// Step and its movement: a fader, then the animation's shapes as buttons and its period, in beats or seconds.
void StepRows( const Ctx& ctx, int i )
{
	Effect& effect     = ctx.effect;
	const ParamInfo& p = effect.Params()[ i ];
	ImGui::PushID( i );
	Animation& a  = effect.Anim( i );
	bool animated = a.mode != AnimMode::Off;
	Label( p.displayName.c_str() );
	float value = effect.EffectiveValue( i );
	ImGui::SetNextItemWidth( -FLT_MIN );
	if( FilledSlider( "##v", &value, p.min, p.max, "%.3f" ) && !animated )
		effect.SetValue( i, value );
	float reset = effect.Value( i );
	if( ResetValue( &reset, p.defaultValue ) )
	{
		effect.SetValue( i, reset );
		a = Animation{};
	}
	ctx.Map( p.name );

	// Every button of these rows has a mapping of its own (EffectButtonAddress), as the buttons of Driver and Scaling.
	auto lit = [ & ]( const char* row, int count ) {
		for( int k = 0; k < count; ++k )
			if( AnimationButtonOn( a, row, k ) )
				return k;
		return -1;
	};
	auto mapRow = [ & ]( const char* row ) { return [ &ctx, &p, row ]( int k ) { ctx.MapButton( p.name, row, k ); }; };
	Label( "Animate" );
	int hit = Segmented( { "Off", "Saw", "P-P", "Sin", "Sq", "Rnd" }, lit( "animate", (int)std::size( kAnimButtonModes ) ),
	                     { "Not moving", "Saw: 0 to 1, then back to 0", "Ping-pong: 0 to 1 and back", "Sine", "Square: 0 and 1 in turn",
	                       "Random: a new place every period" },
	                     mapRow( "animate" ) );
	if( hit >= 0 )
		PressAnimationButton( a, "animate", hit );
	if( a.mode != AnimMode::Off && !IsAudioMode( a.mode ) && !IsTraktorMode( a.mode ) )
	{
		Label( "" );
		int unit = Segmented( { "Beats", "Sec" }, a.seconds ? 1 : 0, { "The period follows the tempo", "The period in seconds, at its own pace" },
		                      mapRow( "unit" ) );
		if( unit >= 0 )
			PressAnimationButton( a, "unit", unit );
		Label( "" );
		if( a.seconds )
		{
			ImGui::SetNextItemWidth( -FLT_MIN );
			if( ImGui::InputFloat( "##seconds", &a.beats, 0.5f, 1.0f, "%.1f s" ) )
				a.beats = std::clamp( a.beats, 0.1f, 600.0f );
		}
		else
		{
			int pick = Segmented( { "\xc2\xbc", "\xc2\xbd", "1", "2", "4", "8", "16" }, lit( "beats", (int)std::size( kAnimButtonBeats ) ), {},
			                      mapRow( "beats" ) );
			if( pick >= 0 )
				PressAnimationButton( a, "beats", pick );
		}
	}
	ImGui::PopID();
}

bool BeginRows( const char* id )
{
	if( !ImGui::BeginTable( id, 2, ImGuiTableFlags_SizingStretchProp ) )
		return false;
	ImGui::TableSetupColumn( "label", ImGuiTableColumnFlags_WidthFixed, Ui( 74 ) );
	ImGui::TableSetupColumn( "value", ImGuiTableColumnFlags_WidthStretch );
	return true;
}

void DrawPanel( App& app, Effect& effect, const std::string& scope, int slot )
{
	Ctx ctx{ app, effect, scope, slot };
	const std::vector< ParamInfo >& params = effect.Params();
	if( !effect.Error().empty() )
	{
		ImGui::PushTextWrapPos( 0 );
		ImGui::TextColored( ImGui::ColorConvertU32ToFloat4( theme::Error ), "%s", effect.Error().c_str() );
		ImGui::PopTextWrapPos();
	}

	// The sequence knob, with the editor's sequences (the Sequence menu's choices; "-" alone: none yet).
	int sequenceParam = effect.FindParam( "Sequence" );
	std::vector< std::string > names;
	if( sequenceParam >= 0 )
	{
		const ParamInfo& p = params[ sequenceParam ];
		if( !( p.options.size() == 1 && p.options[ 0 ] == "-" ) )
			names = p.options;
		SequenceKnob( ctx, sequenceParam, names );
	}

	// Launch quantize, as the toolbar has it: a click changes it.
	{
		const char* names3[] = { "now", "on the beat", "on the bar" };
		int q                = std::clamp( (int)app.composition.quantize, 0, 2 );
		ImGui::TextColored( ImGui::ColorConvertU32ToFloat4( theme::TextFaint ), "Sequence changes" );
		ImGui::SameLine( 0, Ui( 4 ) );
		ImGui::PushStyleColor( ImGuiCol_Text, ImGui::ColorConvertU32ToFloat4( q == 0 ? theme::TextSoft : theme::Queued ) );
		if( ImGui::SmallButton( names3[ q ] ) )
			app.composition.quantize = (LaunchQuantize)( ( q + 1 ) % (int)LaunchQuantize::Count );
		ImGui::PopStyleColor();
		if( ImGui::IsItemHovered( ImGuiHoveredFlags_DelayNormal ) )
			Tip( "The toolbar's Launch setting, shared with clips. Click: now, on the beat, on the bar." );
	}

	// The sequences as buttons, for pads: folded until wanted.
	if( !names.empty() && ImGui::TreeNodeEx( "Sequences##buttons", ImGuiTreeNodeFlags_SpanAvailWidth ) )
	{
		int current   = std::lround( effect.Value( sequenceParam ) );
		int queued    = app.QueuedChaserSequence( &effect );
		float right   = ImGui::GetCursorScreenPos().x + ImGui::GetContentRegionAvail().x;
		bool first    = true;
		bool blink    = std::fmod( ImGui::GetTime(), 0.5 ) < 0.25;
		for( int i = 0; i < (int)params.size(); ++i )
		{
			const ParamInfo& e = params[ i ];
			if( e.kind != ParamKind::Event || e.group != "Sequences" || e.name.rfind( "Sequence ", 0 ) != 0 )
				continue;
			int index = std::atoi( e.name.c_str() + 9 ) - 1;
			if( index < 0 || index >= (int)names.size() )
				continue;
			const std::string& label = names[ index ];
			float width              = ImGui::CalcTextSize( label.c_str() ).x + ImGui::GetStyle().FramePadding.x * 2;
			if( !first )
			{
				ImGui::SameLine( 0, Ui( 4 ) );
				if( ImGui::GetCursorScreenPos().x + width > right )
					ImGui::NewLine();
			}
			first      = false;
			bool on    = index == current;
			bool wait  = index == queued;
			int colours = 0;
			if( on || ( wait && blink ) )
			{
				ImU32 fill = on ? theme::Accent : theme::Queued;
				ImGui::PushStyleColor( ImGuiCol_Button, ImGui::ColorConvertU32ToFloat4( fill ) );
				ImGui::PushStyleColor( ImGuiCol_Text, ImGui::ColorConvertU32ToFloat4( theme::OnAccent ) );
				colours = 2;
			}
			ImGui::PushID( i );
			if( ImGui::Button( label.c_str() ) )
				app.SetChaserSequence( effect, index );
			ImGui::PopID();
			ImGui::PopStyleColor( colours );
			ctx.Map( e.name );
		}
		ImGui::TreePop();
	}
	ImGui::Separator();

	// The chase itself. Scaling first: it is for Chaser and All alike, so it stays in one place above Driver.
	if( BeginRows( "##chase" ) )
	{
		// A menu as a row of buttons, each with a MIDI or key mapping of its own.
		auto buttons = [ & ]( int i ) {
			const ParamInfo& p = params[ i ];
			ImGui::PushID( i );
			Label( p.displayName.c_str() );
			int hit = Segmented( p.options, OptionIndex( p, effect.Value( i ) ), {}, [ & ]( int k ) { ctx.MapButton( p.name, "", k ); } );
			if( hit >= 0 && hit < (int)p.optionValues.size() )
				effect.SetValue( i, p.optionValues[ hit ] );
			ImGui::PopID();
		};
		int scalingParam = effect.FindParam( "Scaling" );
		if( scalingParam >= 0 && params[ scalingParam ].group.empty() && params[ scalingParam ].kind == ParamKind::Option && params[ scalingParam ].visible )
			buttons( scalingParam );
		for( int i = 0; i < (int)params.size(); )
		{
			const ParamInfo& p = params[ i ];
			if( !p.group.empty() || i == sequenceParam || i == scalingParam || !p.visible )
			{
				++i;
				continue;
			}
			if( p.name == "Driver" )
			{
				buttons( i );
				++i;
			}
			else if( p.name == "Step" )
			{
				StepRows( ctx, i );
				++i;
			}
			else
				i += ParamRow( ctx, i );
		}
		ImGui::EndTable();
	}

	// The modules: each one off until its switch (the group's own name) is on; then every control of it that does
	// something with the current choices.
	for( int i = 0; i < (int)params.size(); )
	{
		const std::string group = params[ i ].group;
		if( group.empty() || group == "Sequences" )
		{
			++i;
			continue;
		}
		int end = i;
		while( end < (int)params.size() && params[ end ].group == group )
			++end;
		int toggle = -1;
		for( int k = i; k < end; ++k )
			if( params[ k ].kind == ParamKind::Bool && params[ k ].name == group )
				toggle = k;
		ImGui::PushID( group.c_str() );
		ImGui::Spacing();
		bool on = toggle < 0 || effect.Value( toggle ) >= 0.5f;
		if( toggle >= 0 )
		{
			if( on )
			{
				ImGui::PushStyleColor( ImGuiCol_Button, ImGui::ColorConvertU32ToFloat4( theme::AccentDim ) );
				ImGui::PushStyleColor( ImGuiCol_ButtonHovered, ImGui::ColorConvertU32ToFloat4( theme::AccentHover ) );
			}
			std::string label = group + ( on ? "  ON" : "  OFF" );
			if( ImGui::Button( label.c_str(), ImVec2( -FLT_MIN, 0 ) ) )
				effect.SetValue( toggle, on ? 0.0f : 1.0f );
			if( on )
				ImGui::PopStyleColor( 2 );
			ctx.Map( params[ toggle ].name );
		}
		else
			ImGui::SeparatorText( group.c_str() );
		if( on && BeginRows( "##module" ) )
		{
			for( int k = i; k < end; )
			{
				if( k == toggle || !params[ k ].visible )
				{
					++k;
					continue;
				}
				k += ParamRow( ctx, k );
			}
			ImGui::EndTable();
		}
		ImGui::PopID();
		i = end;
	}
}
}

bool IsChaser( const Effect& effect )
{
	return effect.Name() == "STLT-CHASER";
}

void DrawChaserOpenButton( App& app, const Effect& effect )
{
	auto& open  = app.chaserPanels;
	bool isOpen = std::find( open.begin(), open.end(), &effect ) != open.end();
	if( ImGui::Button( isOpen ? "Close Panel" : "Open Panel", ImVec2( -FLT_MIN, ImGui::GetFrameHeight() * 1.3f ) ) )
	{
		if( isOpen )
			open.erase( std::remove( open.begin(), open.end(), &effect ), open.end() );
		else
			open.push_back( &effect );
	}
	if( ImGui::IsItemHovered( ImGuiHoveredFlags_DelayNormal ) )
		Tip( "STLT-CHASER's controls, in a panel of their own: dock it anywhere or let it float." );
}

void DrawChaserPanels( App& app )
{
	if( app.chaserPanels.empty() )
		return;
	struct Found
	{
		Effect* effect;
		std::string scope, where;
		int slot;
	};
	std::vector< Found > found;
	app.ForEachEffectChain( [ & ]( EffectChain& chain, const std::string& scope, const std::string& where ) {
		for( int s = 0; s < (int)chain.size(); ++s )
		{
			Effect* e = chain[ s ].effect.get();
			if( e && std::find( app.chaserPanels.begin(), app.chaserPanels.end(), e ) != app.chaserPanels.end() )
				found.push_back( { e, scope, where, s } );
		}
	} );
	std::vector< const Effect* > still;
	for( const Effect* wanted : app.chaserPanels )
		for( Found& f : found )
			if( f.effect == wanted )
			{
				bool open = true;
				char id[ 32 ];
				std::snprintf( id, sizeof( id ), "###chaser%p", (const void*)f.effect );
				std::string title = "STLT-CHASER  " + f.where + id;
				ImGui::SetNextWindowSize( ImVec2( Ui( 290 ), Ui( 600 ) ), ImGuiCond_FirstUseEver );
				if( ImGui::Begin( title.c_str(), &open ) )
					DrawPanel( app, *f.effect, f.scope, f.slot );
				ImGui::End();
				if( open )
					still.push_back( wanted );
				break;
			}
	app.chaserPanels = still;
}
}
