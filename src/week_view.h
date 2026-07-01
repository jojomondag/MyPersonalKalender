#pragma once
#include "activity.h"
#include "activity_dialog.h"
#include "date_utils.h"
#include <set>
#include <vector>
#include <string>

class WeekView {
public:
    WeekView();

    void setActivityManager(ActivityManager* mgr) { m_mgr = mgr; }
    void render(ImVec2 pos, ImVec2 size);

    Date weekStart() const { return m_weekStart; }
    void goToNextWeek();
    void goToPreviousWeek();
    void goToCurrentWeek();
    void goToWeek(Date date);

    bool dirty() const { return m_dirty; }
    void clearDirty() { m_dirty = false; }

private:
    Date m_weekStart;
    ActivityManager* m_mgr = nullptr;
    bool m_dirty = false;

    // Drag state machine
    enum DragMode {
        DM_None, DM_Creating, DM_Moving,
        DM_ResizeTop, DM_ResizeBottom,
        DM_ResizeLeft, DM_ResizeRight
    };
    DragMode m_dragMode = DM_None;

    // Selection
    std::set<std::string> m_selectedIds;

    // Drag-to-create
    int m_dragStartDay = 0, m_dragEndDay = 0;
    int m_dragStartMins = 0, m_dragEndMins = 0;

    // Multi-move
    struct MoveSnapshot {
        Activity act;
        int targetDay;
        int targetStartMins;
        int targetEndMins;
    };
    std::vector<MoveSnapshot> m_moveSnaps;
    int m_moveAnchorOrigDay = 0;
    int m_moveAnchorOrigMins = 0;
    int m_moveClickOffsetMins = 0;

    // Resize
    Activity m_resizingAct;
    int m_resizeTargetDay = 0;
    int m_resizeTargetStartMins = 0;
    int m_resizeTargetEndMins = 0;

    // Context menu
    bool m_contextMenuOpen = false;
    Activity m_contextAct;
    bool m_contextHasAct = false;
    int m_contextDay = 0;
    int m_contextMins = 0;

    // Activity dialog
    ActivityDialog m_dialog;
    bool m_dialogPending = false;

    // Edit dialog (from context menu)
    bool m_editPending = false;
    Activity m_editAct;
};
