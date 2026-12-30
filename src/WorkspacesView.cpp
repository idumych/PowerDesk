/*
 * Copyright 2026 idumych
 * Distributed under the terms of the MIT License.
 */


#include "WorkspacesView.h"

#include <algorithm>
#include <stdlib.h>

#include <Application.h>
#include <Catalog.h>
#include <InterfaceDefs.h>
#include <MenuItem.h>
#include <MessageRunner.h>
#include <Messenger.h>
#include <PopUpMenu.h>
#include <Screen.h>
#include <String.h>
#include <Window.h>
#include <WindowInfo.h>

#include <MessengerPrivate.h>

#include "Look.h"
#include "WindowMenu.h"


#undef B_TRANSLATION_CONTEXT
#define B_TRANSLATION_CONTEXT "Workspaces"


static const uint32 kRefresh = 'WsRf';
static const float kPadding = 8;
	// from the section's edges to the tiles
static const float kTileGap = 6;
static const float kRadius = 3;
static const float kMinTileWidth = 24;
	// in a corner: narrower can't be read, so fewer tiles are shown
static const float kMaxTileHeight = 40;
static const int32 kShownChoices[] = { 3, 4, 5, 7, 9 };


static float
screen_aspect()
{
	const BRect frame = BScreen(B_MAIN_SCREEN_ID).Frame();
	return (frame.Width() + 1) / (frame.Height() + 1);
}


TWorkspacesView::TWorkspacesView()
	:
	BView(BRect(0, 0, 0, 0), "_deskbar_workspaces_",
		B_FOLLOW_LEFT | B_FOLLOW_TOP, B_WILL_DRAW),
	fRunner(NULL),
	fVertical(false),
	fSize(0),
	fShown(4),
	fHover(-1),
	fDropTarget(-1)
{
}


TWorkspacesView::~TWorkspacesView()
{
	delete fRunner;
}


void
TWorkspacesView::AttachedToWindow()
{
	BView::AttachedToWindow();
	apply_desk_look(this);
	_ReadWindows();

	// windows open, close and move without telling the bar: look again
	// every second, which is cheap for the few windows a desktop has
	BMessage refresh(kRefresh);
	fRunner = new BMessageRunner(BMessenger(this), &refresh, 1000000);
}


void
TWorkspacesView::DetachedFromWindow()
{
	delete fRunner;
	fRunner = NULL;
	BView::DetachedFromWindow();
}


void
TWorkspacesView::SetLayout(bool vertical, float size, int32 shown)
{
	fVertical = vertical;
	fSize = size;
	fShown = std::max((int32)1, shown);
	_Resize();
}


void
TWorkspacesView::Update()
{
	_ReadWindows();
	_Resize();
}


void
TWorkspacesView::Draw(BRect updateRect)
{
	const desk_look look = current_desk_look();
	BScreen screen(B_MAIN_SCREEN_ID);
	const BRect screenFrame = screen.Frame();
	const int32 current = current_workspace();
	const int32 first = _First();
	const rgb_color empty = tint_color(look.background, B_LIGHTEN_1_TINT);
	const rgb_color border = tint_color(look.background, B_DARKEN_2_TINT);

	// dividers: along the bottom between the apps and the workspaces, in a
	// corner above and below their row
	const BRect bounds = Bounds();
	SetHighColor(look.separator);
	if (fVertical) {
		StrokeLine(bounds.LeftTop(), bounds.RightTop());
		StrokeLine(bounds.LeftBottom(), bounds.RightBottom());
	} else {
		const float inset = floorf(bounds.Height() / 4);
		StrokeLine(BPoint(0, inset), BPoint(0, bounds.bottom - inset));
	}

	for (int32 tile = 0; tile < _Shown(); tile++) {
		const int32 workspace = first + tile;
		const BRect frame = _TileFrame(tile);
		const bool isCurrent = workspace == current;
		const rgb_color desktop = screen.DesktopColor(workspace);

		// the current one in its desktop's colour, the others light
		rgb_color fill = isCurrent ? desktop : empty;
		if (!isCurrent && tile == fHover)
			fill = tint_color(look.background, B_LIGHTEN_2_TINT);
		SetHighColor(fill);
		FillRoundRect(frame, kRadius, kRadius);

		// its windows, scaled down, back to front
		const BRect inside = frame.InsetByCopy(2, 2);
		const float scaleX = (inside.Width() + 1) / (screenFrame.Width() + 1);
		const float scaleY = (inside.Height() + 1)
			/ (screenFrame.Height() + 1);
		const rgb_color windowFill = isCurrent
			? make_color(255, 255, 255) : mix_color(empty, desktop, 50);
		const rgb_color windowBorder = isCurrent
			? tint_color(desktop, B_DARKEN_4_TINT)
			: tint_color(look.background, B_DARKEN_3_TINT);
		for (size_t i = fWindows.size(); i-- > 0;) {
			if ((fWindows[i].workspaces & (1UL << workspace)) == 0)
				continue;
			const BRect& w = fWindows[i].frame;
			BRect outline(inside.left + floorf(w.left * scaleX),
				inside.top + floorf(w.top * scaleY),
				inside.left + ceilf(w.right * scaleX),
				inside.top + ceilf(w.bottom * scaleY));
			// a tiny window still shows
			outline.right = std::max(outline.right, outline.left + 3);
			outline.bottom = std::max(outline.bottom, outline.top + 2);
			outline = outline & inside;
			if (!outline.IsValid())
				continue;
			SetHighColor(windowFill);
			FillRect(outline);
			SetHighColor(windowBorder);
			StrokeRect(outline);
		}

		SetHighColor(isCurrent ? tint_color(desktop, B_DARKEN_2_TINT)
			: border);
		StrokeRoundRect(frame, kRadius, kRadius);
		if (tile == fDropTarget) {
			// an app's button over it: where its windows would go
			SetHighColor(look.accent);
			StrokeRoundRect(frame, kRadius, kRadius);
			StrokeRoundRect(frame.InsetByCopy(1, 1), kRadius - 1,
				kRadius - 1);
		}
	}
}


void
TWorkspacesView::MouseDown(BPoint where)
{
	uint32 buttons = 0;
	Window()->CurrentMessage()->FindInt32("buttons", (int32*)&buttons);

	if (buttons == B_SECONDARY_MOUSE_BUTTON) {
		BPopUpMenu* menu = new BPopUpMenu("", false, false);
		menu->SetFont(be_plain_font);
		for (size_t i = 0; i < B_COUNT_OF(kShownChoices); i++) {
			BString label;
			label.SetToFormat(B_TRANSLATE("Show %d workspaces"),
				(int)kShownChoices[i]);
			BMessage* message = new BMessage(kWorkspacesShown);
			message->AddInt32("count", kShownChoices[i]);
			BMenuItem* item = new BMenuItem(label.String(), message);
			item->SetMarked(fShown == kShownChoices[i]);
			menu->AddItem(item);
		}
		menu->AddSeparatorItem();
		menu->AddItem(new BMenuItem(B_TRANSLATE("Hide workspaces"),
			new BMessage(kToggleWorkspaces)));
		// the bar keeps the setting and lays itself out again
		menu->SetTargetForItems(Parent());

		BPoint screenWhere = ConvertToScreen(where);
		menu->Go(screenWhere, true, true, BRect(screenWhere - BPoint(4, 4),
			screenWhere + BPoint(4, 4)), true);
		return;
	}

	const int32 tile = _TileAt(where);
	if (tile >= 0 && _First() + tile != current_workspace())
		activate_workspace(_First() + tile);
}


void
TWorkspacesView::MouseMoved(BPoint where, uint32 transit,
	const BMessage* dragMessage)
{
	const bool inside = transit != B_EXITED_VIEW && transit != B_OUTSIDE_VIEW;
	const int32 tile = inside ? _TileAt(where) : -1;
	const bool appDrag = dragMessage != NULL
		&& dragMessage->what == kMoveTeamToWorkspace;

	const int32 hover = dragMessage == NULL ? tile : -1;
	const int32 dropTarget = appDrag ? tile : -1;
	if (hover != fHover || dropTarget != fDropTarget) {
		fHover = hover;
		fDropTarget = dropTarget;
		Invalidate();
	}
	BView::MouseMoved(where, transit, dragMessage);
}


void
TWorkspacesView::MessageReceived(BMessage* message)
{
	switch (message->what) {
		case kRefresh:
			_ReadWindows();
			Invalidate();
			break;

		case kMoveTeamToWorkspace:
		{
			if (!message->WasDropped())
				break;
			const int32 tile = _TileAt(ConvertFromScreen(
				message->DropPoint()));
			fDropTarget = -1;
			if (tile >= 0)
				_MoveTeams(message, _First() + tile);
			Invalidate();
			break;
		}

		default:
			BView::MessageReceived(message);
			break;
	}
}


bool
TWorkspacesView::GetToolTipAt(BPoint point, BToolTip** _tip)
{
	const int32 tile = _TileAt(point);
	if (tile < 0) {
		SetToolTip((const char*)NULL);
		return BView::GetToolTipAt(point, _tip);
	}

	const int32 workspace = _First() + tile;
	int32 windows = 0;
	for (size_t i = 0; i < fWindows.size(); i++) {
		if ((fWindows[i].workspaces & (1UL << workspace)) != 0)
			windows++;
	}
	BString text;
	if (windows == 1) {
		text.SetToFormat(B_TRANSLATE("Workspace %d · 1 window"),
			(int)workspace + 1);
	} else {
		text.SetToFormat(B_TRANSLATE("Workspace %d · %d windows"),
			(int)workspace + 1, (int)windows);
	}
	SetToolTip(text.String());
	return BView::GetToolTipAt(point, _tip);
}


//!	The first workspace shown: the current one in the middle, where it can be.
int32
TWorkspacesView::_First() const
{
	const int32 count = count_workspaces();
	const int32 shown = _Shown();
	const int32 first = current_workspace() - shown / 2;
	return std::max((int32)0, std::min(first, count - shown));
}


int32
TWorkspacesView::_Shown() const
{
	int32 shown = std::min(fShown, count_workspaces());
	if (fVertical) {
		const int32 fit = (int32)((fSize - 2 * kPadding + kTileGap)
			/ (kMinTileWidth + kTileGap));
		shown = std::min(shown, fit);
	}
	return std::max((int32)1, shown);
}


BRect
TWorkspacesView::_TileFrame(int32 tile) const
{
	const int32 tiles = _Shown();
	float width, height, left, top;
	if (fVertical) {
		// the row's width shared out, the screen's shape, not too tall
		width = floorf((fSize - 2 * kPadding - (tiles - 1) * kTileGap)
			/ tiles);
		height = std::min(kMaxTileHeight, roundf(width / screen_aspect()));
		left = floorf((fSize - tiles * width - (tiles - 1) * kTileGap) / 2);
		top = kPadding;
	} else {
		// about two fifths of the bar's height, the screen's shape
		height = std::max(14.0f, std::min(30.0f, roundf(fSize * 0.38f)));
		width = roundf(height * screen_aspect());
		left = 1 + kPadding;
		top = floorf((fSize - height) / 2);
	}
	left += tile * (width + kTileGap);
	return BRect(left, top, left + width - 1, top + height - 1);
}


int32
TWorkspacesView::_TileAt(BPoint where) const
{
	for (int32 tile = 0; tile < _Shown(); tile++) {
		// half of each gap counts as the tile beside it, so a drop lands
		BRect frame = _TileFrame(tile);
		frame.InsetBy(-kTileGap / 2, -kTileGap / 2);
		if (frame.Contains(where))
			return tile;
	}
	return -1;
}


void
TWorkspacesView::_Resize()
{
	const BRect last = _TileFrame(_Shown() - 1);
	float width, height;
	if (fVertical) {
		width = fSize - 1;
		height = last.bottom + kPadding + 1;
	} else {
		width = last.right + kPadding;
		height = fSize - 1;
	}
	if (width != Bounds().Width() || height != Bounds().Height())
		ResizeTo(width, height);
	Invalidate();
}


void
TWorkspacesView::_ReadWindows()
{
	fWindows.clear();

	int32 tokenCount = 0;
	int32* tokens = get_token_list(-1, &tokenCount);
	if (tokens == NULL)
		return;

	for (int32 i = 0; i < tokenCount; i++) {
		client_window_info* info = get_window_info(tokens[i]);
		if (info == NULL)
			continue;
		// not the bar's own windows: they're on every workspace
		if (TWindowMenu::WindowShouldBeListed(info) && !info->is_mini
			&& info->team != be_app->Team()) {
			window_outline outline;
			outline.workspaces = info->workspaces;
			outline.frame.Set(info->window_left, info->window_top,
				info->window_right, info->window_bottom);
			fWindows.push_back(outline);
		}
		free(info);
	}
	free(tokens);
}


/*!	Moves the windows of the teams in \a message to \a workspace, through
	each window's "Workspaces" scripting property: another app's windows
	can't be moved directly. Windows on every workspace stay there.
*/
void
TWorkspacesView::_MoveTeams(const BMessage* message, int32 workspace)
{
	team_id team;
	for (int32 index = 0;
			message->FindInt32("be:team", index, &team) == B_OK; index++) {
		int32 tokenCount = 0;
		int32* tokens = get_token_list(team, &tokenCount);
		if (tokens == NULL)
			continue;
		for (int32 i = 0; i < tokenCount; i++) {
			client_window_info* info = get_window_info(tokens[i]);
			if (info == NULL)
				continue;
			if (TWindowMenu::WindowShouldBeListed(info)
				&& info->workspaces != B_ALL_WORKSPACES) {
				BMessenger messenger;
				BMessenger::Private(messenger).SetTo(info->team,
					info->client_port, info->client_token);
				BMessage set(B_SET_PROPERTY);
				set.AddSpecifier("Workspaces");
				set.AddInt32("data", 1L << workspace);
				messenger.SendMessage(&set, (BHandler*)NULL, 500000);
			}
			free(info);
		}
		free(tokens);
	}
	_ReadWindows();
}
