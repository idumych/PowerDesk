/*
 * Copyright 2026 idumych
 * Distributed under the terms of the MIT License.
 */
#ifndef WINDOW_PREVIEW_H
#define WINDOW_PREVIEW_H


//	A panel of live window pictures, shown while the pointer rests on an
//	application in the bar. The pictures come from Renku's compositor
//	(BPrivate::get_window_preview()); where it can't give one, the
//	application's icon stands in.


#include <Window.h>


class BBitmap;
class BList;
class BMessageRunner;
class TPreviewView;


class TWindowPreview : public BWindow {
public:
								TWindowPreview();
	virtual						~TWindowPreview();

	virtual	void				MessageReceived(BMessage* message);

			// Both are called from the bar's thread.
			void				ShowFor(const BList* team, const BBitmap* icon,
									BRect itemFrame, BRect barFrame,
									bool vertical);
			void				HideNow();

private:
			void				_MoveBeside(BRect itemFrame, BRect barFrame,
									bool vertical);

private:
			TPreviewView*		fView;
			BMessageRunner*		fRefresh;
			BMessageRunner*		fDelay;
};


#endif	// WINDOW_PREVIEW_H
