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
#include <PopUpMenu.h>
#include <Screen.h>
#include <String.h>
#include <Window.h>
#include <WindowInfo.h>

#include "Look.h"
#include "WindowMenu.h"


#undef B_TRANSLATION_CONTEXT
#define B_TRANSLATION_CONTEXT "Workspaces"


static const uint32 kRefresh = 'WsRf';
static const float kTileGap = 2;
static const float kMinTileWidth = 14;
	// narrower can't be read: fewer tiles are shown instead
static const int32 kShownChoices[] = { 3, 4, 5, 7, 9 };


TWorkspacesView::TWorkspacesView(float height)
	:
	BView(BRect(0, 0, 0, height - 1), "_deskbar_workspaces_",
		B_FOLLOW_LEFT | B_FOLLOW_TOP, B_WILL_DRAW),
	fRunner(NULL),
	fShown(5),
	fMaxWidth(10000),
	fHover(-1)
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
	SetViewColor(B_TRANSPARENT_COLOR);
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
TWorkspacesView::SetShown(int32 shown, float maxWidth)
{
	fShown = std::max((int32)1, shown);
	fMaxWidth = maxWidth;

	const int32 tiles = _Shown();
	ResizeTo(tiles * _TileWidth() + (tiles - 1) * kTileGap,
		Bounds().Height());
	Invalidate();
}


//!	After a switch: the current workspace moved, and with it the range.
void
TWorkspacesView::Update()
{
	_ReadWindows();
	const int32 tiles = _Shown();
	const float width = tiles * _TileWidth() + (tiles - 1) * kTileGap;
	if (width != Bounds().Width())
		ResizeTo(width, Bounds().Height());
	Invalidate();
}


void
TWorkspacesView::Draw(BRect updateRect)
{
	const desk_look look = current_desk_look();
	BScreen screen(Window());
	const BRect screenFrame = screen.Frame();
	const int32 current = current_workspace();
	const int32 first = _First();

	SetDrawingMode(B_OP_ALPHA);
	for (int32 tile = 0; tile < _Shown(); tile++) {
		const int32 workspace = first + tile;
		const BRect frame = _TileFrame(tile);
		const bool isCurrent = workspace == current;

		// the workspace's own desktop colour, faded unless it's the
		// current one
		rgb_color fill = screen.DesktopColor(workspace);
		if (!isCurrent)
			fill = mix_color(fill, look.background, 150);
		if (tile == fHover)
			fill = tint_color(fill, B_LIGHTEN_1_TINT);
		SetHighColor(fill);
		FillRoundRect(frame, 2, 2);
		SetHighColor(isCurrent ? look.accent : look.separator);
		StrokeRoundRect(frame, 2, 2);

		// its windows, scaled down
		const float scaleX = (frame.Width() - 2) / (screenFrame.Width() + 1);
		const float scaleY = (frame.Height() - 2) / (screenFrame.Height() + 1);
		BRect clip = frame.InsetByCopy(1, 1);
		// the list runs front to back: draw it the other way
		for (size_t i = fWindows.size(); i-- > 0;) {
			if ((fWindows[i].workspaces & (1UL << workspace)) == 0)
				continue;
			const BRect& w = fWindows[i].frame;
			BRect outline(frame.left + 1 + floorf(w.left * scaleX),
				frame.top + 1 + floorf(w.top * scaleY),
				frame.left + 1 + ceilf(w.right * scaleX),
				frame.top + 1 + ceilf(w.bottom * scaleY));
			outline = outline & clip;
			if (!outline.IsValid())
				continue;
			SetHighColor(255, 255, 255, isCurrent ? 220 : 140);
			FillRect(outline);
			SetHighColor(0, 0, 0, isCurrent ? 160 : 90);
			StrokeRect(outline);
		}
	}
	SetDrawingMode(B_OP_COPY);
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
		// the tray keeps the setting and lays itself out again
		menu->SetTargetForItems(Parent());

		BPoint screenWhere = ConvertToScreen(where);
		menu->Go(screenWhere, true, true, BRect(screenWhere - BPoint(4, 4),
			screenWhere + BPoint(4, 4)), true);
		return;
	}

	const int32 workspace = _WorkspaceAt(where);
	if (workspace >= 0 && workspace != current_workspace())
		activate_workspace(workspace);
}


void
TWorkspacesView::MouseMoved(BPoint where, uint32 transit,
	const BMessage* dragMessage)
{
	int32 hover = -1;
	if (transit != B_EXITED_VIEW && transit != B_OUTSIDE_VIEW) {
		const int32 workspace = _WorkspaceAt(where);
		if (workspace >= 0)
			hover = workspace - _First();
	}
	if (hover != fHover) {
		fHover = hover;
		Invalidate();
	}
	BView::MouseMoved(where, transit, dragMessage);
}


void
TWorkspacesView::MessageReceived(BMessage* message)
{
	if (message->what == kRefresh) {
		_ReadWindows();
		Invalidate();
		return;
	}
	BView::MessageReceived(message);
}


bool
TWorkspacesView::GetToolTipAt(BPoint point, BToolTip** _tip)
{
	const int32 workspace = _WorkspaceAt(point);
	if (workspace < 0) {
		SetToolTip((const char*)NULL);
		return BView::GetToolTipAt(point, _tip);
	}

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
	const int32 fit = (int32)((fMaxWidth + kTileGap)
		/ (kMinTileWidth + kTileGap));
	return std::max((int32)1,
		std::min(std::min(fShown, count_workspaces()), fit));
}


//!	The screen's shape at the tray's height, narrower if room is short.
float
TWorkspacesView::_TileWidth() const
{
	BScreen screen(B_MAIN_SCREEN_ID);
	const BRect frame = screen.Frame();
	float width = floorf(Bounds().Height() * (frame.Width() + 1)
		/ (frame.Height() + 1));
	const int32 tiles = _Shown();
	const float room = floorf((fMaxWidth - (tiles - 1) * kTileGap) / tiles);
	return std::max(6.0f, std::min(width, room));
}


int32
TWorkspacesView::_WorkspaceAt(BPoint where) const
{
	for (int32 tile = 0; tile < _Shown(); tile++) {
		if (_TileFrame(tile).Contains(where))
			return _First() + tile;
	}
	return -1;
}


BRect
TWorkspacesView::_TileFrame(int32 tile) const
{
	const float width = _TileWidth();
	const float left = tile * (width + kTileGap);
	return BRect(left, 0, left + width - 1, Bounds().Height());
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
