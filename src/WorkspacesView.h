/*
 * Copyright 2026 idumych
 * Distributed under the terms of the MIT License.
 */
#ifndef WORKSPACES_VIEW_H
#define WORKSPACES_VIEW_H


#include <View.h>

#include <vector>


class BMessageRunner;

// to the tray, from its menus and the workspaces' menu
const uint32 kToggleWorkspaces = 'TgWs';
const uint32 kWorkspacesShown = 'WsSh';
	// "count": how many workspaces to show


/*!	A few workspaces around the current one, each with outlines of its
	windows. A click switches to one.
*/
class TWorkspacesView : public BView {
public:
								TWorkspacesView(float height);
	virtual						~TWorkspacesView();

	virtual	void				AttachedToWindow();
	virtual	void				DetachedFromWindow();
	virtual	void				Draw(BRect updateRect);
	virtual	void				MouseDown(BPoint where);
	virtual	void				MouseMoved(BPoint where, uint32 transit,
									const BMessage* dragMessage);
	virtual	void				MessageReceived(BMessage* message);
	virtual	bool				GetToolTipAt(BPoint point, BToolTip** _tip);

			//! Sizes itself for \a shown tiles, at most \a maxWidth wide.
			void				SetShown(int32 shown, float maxWidth);
			void				Update();

private:
	struct window_outline {
		uint32	workspaces;
		BRect	frame;
	};

			int32				_First() const;
			int32				_Shown() const;
			float				_TileWidth() const;
			int32				_WorkspaceAt(BPoint where) const;
			BRect				_TileFrame(int32 tile) const;
			void				_ReadWindows();

			BMessageRunner*		fRunner;
			std::vector<window_outline> fWindows;
			int32				fShown;
			float				fMaxWidth;
			int32				fHover;
};


#endif	// WORKSPACES_VIEW_H
