/*
 * Copyright 2026 idumych
 * Distributed under the terms of the MIT License.
 */
#ifndef WORKSPACES_VIEW_H
#define WORKSPACES_VIEW_H


#include <View.h>

#include <vector>


class BMessageRunner;

// to the bar, from the tray's menus and the workspaces' own
const uint32 kToggleWorkspaces = 'TgWs';
const uint32 kWorkspacesShown = 'WsSh';
	// "count": how many workspaces to show
// an app's button dragged onto a tile: "be:team" int32s
const uint32 kMoveTeamToWorkspace = 'WsMv';


/*!	The bar's own section with a few workspaces around the current one,
	each a tile with outlines of its windows. Along the bottom it sits
	between the apps and the tray; in a corner it's a row of its own under
	the logo and the tray. A click switches to a workspace; an app's button
	dropped on a tile moves that app's windows there.
*/
class TWorkspacesView : public BView {
public:
								TWorkspacesView();
	virtual						~TWorkspacesView();

	virtual	void				AttachedToWindow();
	virtual	void				DetachedFromWindow();
	virtual	void				Draw(BRect updateRect);
	virtual	void				MouseDown(BPoint where);
	virtual	void				MouseMoved(BPoint where, uint32 transit,
									const BMessage* dragMessage);
	virtual	void				MessageReceived(BMessage* message);
	virtual	bool				GetToolTipAt(BPoint point, BToolTip** _tip);

			/*!	Sizes itself for \a shown tiles: along a bar \a size high,
				or as a row \a size wide in a corner. */
			void				SetLayout(bool vertical, float size,
									int32 shown);
			//!	After a switch: the range around the current one moves.
			void				Update();

private:
	struct window_outline {
		uint32	workspaces;
		BRect	frame;
	};

			int32				_First() const;
			int32				_Shown() const;
			BRect				_TileFrame(int32 tile) const;
			int32				_TileAt(BPoint where) const;
			void				_Resize();
			void				_ReadWindows();
			void				_MoveTeams(const BMessage* message,
									int32 workspace);

			BMessageRunner*		fRunner;
			std::vector<window_outline> fWindows;
			bool				fVertical;
			float				fSize;
			int32				fShown;
			int32				fHover;
			int32				fDropTarget;
};


#endif	// WORKSPACES_VIEW_H
