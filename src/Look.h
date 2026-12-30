/*
 * Copyright 2026 idumych
 * Distributed under the terms of the MIT License.
 */
#ifndef DESK_LOOK_H
#define DESK_LOOK_H


#include <Font.h>
#include <InterfaceDefs.h>
#include <Rect.h>


class BView;


#ifdef APP_VOS
// VitruvianOS 0.7 has no ui_is_dark() yet (VitruvianOS/Vitruvian#354): the
// same test as Renku's, under its own name so it can't clash with V\OS's.
static inline bool
desk_ui_is_dark()
{
	return ui_color(B_PANEL_TEXT_COLOR).Brightness()
		> ui_color(B_PANEL_BACKGROUND_COLOR).Brightness();
}
#define ui_is_dark desk_ui_is_dark
#endif


/*!	The bar's colours, from the running theme's menu colours, with the
	theme's highlight colour as the accent; ui_is_dark() decides which way
	its shades go. Menus that open from the bar keep the theme's look.
*/
struct desk_look {
	rgb_color	background;
	rgb_color	text;
	rgb_color	dim;		// secondary text: dates, counts
	rgb_color	separator;
	rgb_color	hover;
	rgb_color	tint;		// the leaf button
	rgb_color	accent;
};


desk_look	current_desk_look();

// The system font in another weight ("Medium", "SemiBold"), if the family
// has it, and scaled.
BFont		desk_font(const char* style, float scale = 1.0f);

// The view colour and low colour of the bar's own views.
void		apply_desk_look(BView* view);

// An item under the mouse or open: a rounded fill with an accent bar on its
// left edge in a vertical bar, along its bottom in a horizontal one.
void		draw_desk_highlight(BView* view, BRect frame, bool vertical);


// the window flag for rounded corners: B_ROUNDED_WINDOW, until Renku's
// headers have it; V\OS's app_server doesn't round windows
#ifdef APP_VOS
static const uint32 kRoundedWindow = 0;
#else
static const uint32 kRoundedWindow = 0x20000000;
#endif


#endif	// DESK_LOOK_H
