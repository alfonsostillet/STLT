#pragma once

namespace stltvj
{
class App;
class Effect;

// STLT-CHASER's own panel. In an effect chain the chaser shows only its Mix and an Open Panel button; the panel is
// a narrow window of its own (floating or docked) with, top to bottom: the sequence knob (one dot per sequence of
// the editor's document, the name beside it), the sequence buttons, Driver and Scaling as buttons, Step with its
// beat animation, View and Envelope, and the Delayer, Wiper and Outliner, off until switched on.
bool IsChaser( const Effect& effect );
// The Open Panel button, in place of the parameters in a chain.
void DrawChaserOpenButton( App& app, const Effect& effect );
// Every open chaser panel; one whose effect has gone closes.
void DrawChaserPanels( App& app );
}
