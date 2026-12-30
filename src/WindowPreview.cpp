/*
 * Copyright 2026 idumych
 * Distributed under the terms of the MIT License.
 */


#include "WindowPreview.h"

#include <algorithm>
#include <vector>

#include <Bitmap.h>
#include <Message.h>
#include <MessageRunner.h>
#include <Screen.h>
#include <String.h>
#include <View.h>
#include <WindowInfo.h>

#include "Look.h"
#include "WindowMenu.h"

// Renku's compositor draws the pictures; a system without the change, or
// without a compositor, keeps the icons.
namespace BPrivate {
	status_t get_window_preview(int32 windowToken, BBitmap* bitmap,
		uint32 flags, BRect* _used) __attribute__((weak));
	status_t keep_window_previews(bool keep) __attribute__((weak));
}


static const uint32 kMsgShow = 'pvsh';
static const uint32 kMsgRefresh = 'pvrf';

static const bigtime_t kShowDelay = 400000;
static const bigtime_t kRefreshInterval = 100000;
	// ten times a second, as the Renku Mobile task switcher refreshes

static const float kPad = 8.0f;
static const float kGap = 8.0f;
static const float kOffset = 8.0f;
	// how far the panel floats off the bar

// shortcut: at most six windows are shown, fewer when the room beside the
// bar is narrower; more than that wants a panel that scrolls.
static const int32 kMaxCards = 6;


struct preview_card {
	int32		token;
	BString		name;
	BBitmap*	bitmap;		// the window's picture, at the card's size
	BRect		used;		// the part of it the compositor drew
	bool		shown;		// it has had the window's contents
};


//	#pragma mark - TPreviewView


class TPreviewView : public BView {
public:
								TPreviewView();
	virtual						~TPreviewView();

	virtual	void				Draw(BRect updateRect);

			bool				SetWindows(const BList* team,
									const BBitmap* icon, float maxWidth);
			void				Refresh();

			BSize				PanelSize() const { return fPanelSize; };

private:
			void				_Clear();
			float				_ThumbHeight() const;
			float				_LabelHeight() const;

private:
			std::vector<preview_card>	fCards;
			BBitmap*			fIcon;
			BSize				fPanelSize;
			float				fCardWidth;
};


TPreviewView::TPreviewView()
	:
	BView(BRect(0, 0, 1, 1), "preview", B_FOLLOW_ALL_SIDES, B_WILL_DRAW),
	fIcon(NULL),
	fPanelSize(1, 1),
	fCardWidth(1)
{
}


TPreviewView::~TPreviewView()
{
	_Clear();
}


void
TPreviewView::_Clear()
{
	for (size_t index = 0; index < fCards.size(); index++)
		delete fCards[index].bitmap;

	fCards.clear();
	delete fIcon;
	fIcon = NULL;
}


float
TPreviewView::_ThumbHeight() const
{
	// with the font, as everything else in the bar is
	return ceilf(be_plain_font->Size() * 8.0f);
}


float
TPreviewView::_LabelHeight() const
{
	font_height height;
	be_plain_font->GetHeight(&height);

	return ceilf(height.ascent + height.descent + height.leading);
}


/*!	Takes the team's windows, one card each, and works out how big the panel
	has to be. False where the application has no window to show.
*/
bool
TPreviewView::SetWindows(const BList* team, const BBitmap* icon,
	float maxWidth)
{
	_Clear();

	const float thumbHeight = _ThumbHeight();
	float widest = thumbHeight;

	int32 teamCount = team != NULL ? team->CountItems() : 0;
	for (int32 i = 0; i < teamCount && (int32)fCards.size() < kMaxCards; i++) {
		int32 tokenCount = 0;
		int32* tokens = get_token_list((addr_t)team->ItemAt(i), &tokenCount);
		for (int32 j = 0; j < tokenCount
				&& (int32)fCards.size() < kMaxCards; j++) {
			client_window_info* info = get_window_info(tokens[j]);
			if (info == NULL)
				continue;

			if (TWindowMenu::WindowShouldBeListed(info)) {
				preview_card card;
				card.token = info->server_token;
				card.name = info->name;
				card.bitmap = NULL;
				card.used = BRect(0, 0, -1, -1);
				card.shown = false;

				// the window's own shape, so the picture isn't stretched
				float width = info->window_right - info->window_left;
				float height = info->window_bottom - info->window_top;
				if (height > 0 && width > 0) {
					widest = std::max(widest,
						ceilf(thumbHeight * width / height));
				}

				fCards.push_back(card);
			}
			free(info);
		}
		free(tokens);
	}

	if (fCards.empty())
		return false;

	// one width for every card, so the panel reads as a row
	fCardWidth = std::min(widest, ceilf(thumbHeight * 16.0f / 9.0f));

	// no wider than the room beside the bar: over the bar, the panel would
	// take the pointer off it, and hide and come back over and over
	while (fCards.size() > 1 && fCards.size() * (fCardWidth + kGap) - kGap
			+ 2 * kPad > maxWidth) {
		fCards.pop_back();
	}

	if (icon != NULL && icon->IsValid())
		fIcon = new BBitmap(icon);

	for (size_t index = 0; index < fCards.size(); index++) {
		fCards[index].bitmap = new BBitmap(BRect(0, 0, fCardWidth - 1,
			thumbHeight - 1), B_RGB32);
		if (fCards[index].bitmap->InitCheck() != B_OK) {
			delete fCards[index].bitmap;
			fCards[index].bitmap = NULL;
		}
	}

	fPanelSize.width = fCards.size() * fCardWidth
		+ (fCards.size() - 1) * kGap + 2 * kPad;
	fPanelSize.height = thumbHeight + _LabelHeight() + 2 * kPad + 4;

	Refresh();

	return true;
}


/*!	The windows' contents, as they are now. A window that has none to give
	keeps the picture it had.
*/
void
TPreviewView::Refresh()
{
#ifdef APP_VOS
	// V\OS's app_server has no window previews: the icons stay.
	return;
#else
	if (BPrivate::get_window_preview == NULL)
		return;

	for (size_t index = 0; index < fCards.size(); index++) {
		preview_card& card = fCards[index];
		if (card.bitmap == NULL)
			continue;

		BRect used;
		if (BPrivate::get_window_preview(card.token, card.bitmap,
				BPrivate::WINDOW_PREVIEW_FIT, &used) == B_OK) {
			card.used = used;
			card.shown = true;
		}
	}
#endif
}


void
TPreviewView::Draw(BRect updateRect)
{
	const desk_look look = current_desk_look();
	const float thumbHeight = _ThumbHeight();

	SetHighColor(look.background);
	FillRect(updateRect);

	BFont labelFont(be_plain_font);
	SetFont(&labelFont);
	font_height fontHeight;
	labelFont.GetHeight(&fontHeight);

	for (size_t index = 0; index < fCards.size(); index++) {
		const preview_card& card = fCards[index];
		BRect thumb(0, 0, fCardWidth - 1, thumbHeight - 1);
		thumb.OffsetTo(kPad + index * (fCardWidth + kGap), kPad);

		SetHighColor(tint_color(look.background,
			look.background.Brightness() > 127 ? B_DARKEN_1_TINT
				: B_LIGHTEN_1_TINT));
		FillRect(thumb);

		if (card.shown && card.bitmap != NULL && card.used.IsValid()) {
			// the compositor draws into the left top of the bitmap
			BRect target(card.used);
			target.OffsetTo(thumb.left
					+ floorf((thumb.Width() - card.used.Width()) / 2),
				thumb.top + floorf((thumb.Height() - card.used.Height()) / 2));
			SetDrawingMode(B_OP_COPY);
			DrawBitmap(card.bitmap, card.used, target);
		} else if (fIcon != NULL) {
			BRect icon(fIcon->Bounds());
			icon.OffsetTo(thumb.left
					+ floorf((thumb.Width() - icon.Width()) / 2),
				thumb.top + floorf((thumb.Height() - icon.Height()) / 2));
			SetDrawingMode(B_OP_ALPHA);
			DrawBitmap(fIcon, icon);
			SetDrawingMode(B_OP_COPY);
		}

		SetHighColor(look.separator);
		StrokeRect(thumb);

		// the window's name under its picture
		SetHighColor(look.text);
		SetLowColor(look.background);
		BString name(card.name);
		labelFont.TruncateString(&name, B_TRUNCATE_END, fCardWidth);
		DrawString(name, BPoint(thumb.left
				+ floorf((fCardWidth - StringWidth(name)) / 2),
			thumb.bottom + 4 + ceilf(fontHeight.ascent)));
	}
}


//	#pragma mark - TWindowPreview


TWindowPreview::TWindowPreview()
	:
	BWindow(BRect(-1000, -1000, -900, -900), "Window previews",
		B_NO_BORDER_WINDOW_LOOK, B_FLOATING_ALL_WINDOW_FEEL,
		B_AVOID_FOCUS | B_AVOID_FRONT | B_NOT_MOVABLE | B_NOT_CLOSABLE
			| B_NOT_ZOOMABLE | B_NOT_MINIMIZABLE | B_NOT_RESIZABLE
			| B_ASYNCHRONOUS_CONTROLS,
		B_ALL_WORKSPACES),
	fView(NULL),
	fRefresh(NULL),
	fDelay(NULL)
{
	SetFlags(Flags() | kRoundedWindow);

	fView = new TPreviewView();
	AddChild(fView);

	// so a minimized window, or one on another workspace, still has a
	// picture to give when the pointer reaches it
	if (BPrivate::keep_window_previews != NULL)
		BPrivate::keep_window_previews(true);

	Run();
}


TWindowPreview::~TWindowPreview()
{
	delete fRefresh;
	delete fDelay;
}


void
TWindowPreview::MessageReceived(BMessage* message)
{
	switch (message->what) {
		case kMsgShow:
			// HideNow() since the timer fired: it was already queued
			if (fDelay == NULL)
				break;

			delete fDelay;
			fDelay = NULL;
			if (IsHidden()) {
				Show();
				delete fRefresh;
				BMessage refresh(kMsgRefresh);
				fRefresh = new BMessageRunner(BMessenger(this), &refresh,
					kRefreshInterval);
			}
			break;

		case kMsgRefresh:
			fView->Refresh();
			fView->Invalidate();
			break;

		default:
			BWindow::MessageReceived(message);
			break;
	}
}


/*!	Puts the application's windows in the panel and brings it up beside its
	item in the bar, after a pause if it isn't up already.
*/
void
TWindowPreview::ShowFor(const BList* team, const BBitmap* icon,
	BRect itemFrame, BRect barFrame, bool vertical)
{
	if (!Lock())
		return;

	// the room on the bar's open side
	BRect screen(BScreen(this).Frame());
	float maxWidth = screen.Width() - 2 * kOffset;
	if (vertical) {
		maxWidth = std::max(barFrame.left - screen.left,
			screen.right - barFrame.right) - 2 * kOffset;
	}

	if (!fView->SetWindows(team, icon, maxWidth)) {
		Unlock();
		HideNow();
		return;
	}

	ResizeTo(fView->PanelSize().width, fView->PanelSize().height);
	fView->ResizeTo(fView->PanelSize().width, fView->PanelSize().height);
	_MoveBeside(itemFrame, barFrame, vertical);
	fView->Invalidate();

	if (IsHidden() && fDelay == NULL) {
		BMessage show(kMsgShow);
		fDelay = new BMessageRunner(BMessenger(this), &show, kShowDelay, 1);
	}

	Unlock();
}


void
TWindowPreview::HideNow()
{
	if (!Lock())
		return;

	delete fDelay;
	fDelay = NULL;
	delete fRefresh;
	fRefresh = NULL;

	if (!IsHidden())
		Hide();

	Unlock();
}


void
TWindowPreview::_MoveBeside(BRect itemFrame, BRect barFrame, bool vertical)
{
	BRect screen(BScreen(this).Frame());
	BRect frame(Frame());

	if (vertical) {
		// the bar stands in a corner: the panel goes to its open side
		float left = barFrame.left > screen.Width() / 2
			? barFrame.left - kOffset - frame.Width()
			: barFrame.right + kOffset;
		frame.OffsetTo(left, itemFrame.top
			+ floorf((itemFrame.Height() - frame.Height()) / 2));
	} else {
		float top = barFrame.top > screen.Height() / 2
			? barFrame.top - kOffset - frame.Height()
			: barFrame.bottom + kOffset;
		frame.OffsetTo(itemFrame.left
			+ floorf((itemFrame.Width() - frame.Width()) / 2), top);
	}

	// keep it on the screen
	if (frame.right > screen.right - kOffset)
		frame.OffsetBy(screen.right - kOffset - frame.right, 0);
	if (frame.left < screen.left + kOffset)
		frame.OffsetBy(screen.left + kOffset - frame.left, 0);
	if (frame.bottom > screen.bottom - kOffset)
		frame.OffsetBy(0, screen.bottom - kOffset - frame.bottom);
	if (frame.top < screen.top + kOffset)
		frame.OffsetBy(0, screen.top + kOffset - frame.top);

	MoveTo(frame.LeftTop());
}
