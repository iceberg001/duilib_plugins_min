#include "SplitBox.h"

SplitBox::SplitBox(ui::Window* pWindow)
    : ui::Box(pWindow)
    , m_pane1(nullptr)
    , m_pane2(nullptr)
    , m_splitter(nullptr)
    , m_mode(None)
    , m_ratio(0.5f)
    , m_dragging(false)
    , m_dragStartPos(0, 0)
    , m_dragStartRatio(0.5f)
{
    m_pane1 = new ui::Box(pWindow);
    m_pane2 = new ui::Box(pWindow);
    m_splitter = new ui::Control(pWindow);

    m_pane1->SetName(L"pane_first");
    m_pane2->SetName(L"pane_second");
    m_pane1->SetAttribute(L"bkcolor", L"#FFF7F9FC");
    m_pane2->SetAttribute(L"bkcolor", L"#FFF7F9FC");
    m_pane1->SetAttribute(L"border_size", L"1");
    m_pane2->SetAttribute(L"border_size", L"1");
    m_pane1->SetAttribute(L"bordercolor", L"#FFCCCCCC");
    m_pane2->SetAttribute(L"bordercolor", L"#FFCCCCCC");
    m_splitter->SetAttribute(L"bkcolor", L"#FF2196F3");

    AddItem(m_pane1);
    AddItem(m_splitter);
    AddItem(m_pane2);

    // 鼠标事件会直接投递到命中的控件（分隔条本身），不是投递到 SplitBox。
    // 因此必须把拖拽逻辑挂在 splitter 上，根面板和嵌套面板才能分别响应。
    m_splitter->AttachEvent(ui::kEventMouseButtonDown, [this](const ui::EventArgs& e) {
        return HandleSplitterEvent(e);
    }, 0);
    m_splitter->AttachEvent(ui::kEventMouseMove, [this](const ui::EventArgs& e) {
        return HandleSplitterEvent(e);
    }, 1);
    m_splitter->AttachEvent(ui::kEventMouseButtonUp, [this](const ui::EventArgs& e) {
        return HandleSplitterEvent(e);
    }, 2);
}

SplitBox::~SplitBox()
{
}

void SplitBox::SetSplitMode(SplitMode mode)
{
    if (m_mode == mode) {
        return;
    }
    m_mode = mode;
    if (mode == None) {
        m_dragging = false;
        m_pane2->RemoveAllItems();
    }
    SetPos(GetPos());
}

void SplitBox::SetSplitRatio(float ratio)
{
    if (ratio < 0.05f) ratio = 0.05f;
    if (ratio > 0.95f) ratio = 0.95f;
    m_ratio = ratio;
    SetPos(GetPos());
}

void SplitBox::ClearPane(ui::Box* pane)
{
    if (pane != nullptr) {
        pane->RemoveAllItems();
    }
}

void SplitBox::SetPos(ui::UiRect rc)
{
    BaseClass::SetPos(rc);
    LayoutPanes(rc);
}

void SplitBox::LayoutPanes(const ui::UiRect& rc)
{
    const int width = rc.right - rc.left;
    const int height = rc.bottom - rc.top;
    if (width <= 0 || height <= 0) {
        return;
    }

    if (m_mode == None) {
        m_pane1->SetPos(rc);
        m_splitter->SetPos(ui::UiRect(0, 0, 0, 0));
        m_pane2->SetPos(ui::UiRect(0, 0, 0, 0));
        m_pane2->SetVisible(false);
        m_splitter->SetVisible(false);
        m_pane1->SetVisible(true);
        return;
    }

    m_pane1->SetVisible(true);
    m_pane2->SetVisible(true);
    m_splitter->SetVisible(true);

    const int splitterSize = 6;
    const int minPaneSize = 20;
    if (m_mode == Horizontal) {
        const int available = width - splitterSize;
        if (available < minPaneSize * 2) {
            return;
        }
        int first = static_cast<int>(available * m_ratio);
        if (first < minPaneSize) first = minPaneSize;
        if (available - first < minPaneSize) first = available - minPaneSize;
        m_pane1->SetPos(ui::UiRect(rc.left, rc.top, rc.left + first, rc.bottom));
        m_splitter->SetPos(ui::UiRect(rc.left + first, rc.top, rc.left + first + splitterSize, rc.bottom));
        m_pane2->SetPos(ui::UiRect(rc.left + first + splitterSize, rc.top, rc.right, rc.bottom));
    }
    else {
        const int available = height - splitterSize;
        if (available < minPaneSize * 2) {
            return;
        }
        int first = static_cast<int>(available * m_ratio);
        if (first < minPaneSize) first = minPaneSize;
        if (available - first < minPaneSize) first = available - minPaneSize;
        m_pane1->SetPos(ui::UiRect(rc.left, rc.top, rc.right, rc.top + first));
        m_splitter->SetPos(ui::UiRect(rc.left, rc.top + first, rc.right, rc.top + first + splitterSize));
        m_pane2->SetPos(ui::UiRect(rc.left, rc.top + first + splitterSize, rc.right, rc.bottom));
    }
}

bool SplitBox::HandleSplitterEvent(const ui::EventArgs& msg)
{
    if (m_mode == None) {
        return true;
    }
    if (msg.eventType == ui::kEventMouseButtonDown) {
        m_dragging = true;
        m_dragStartPos = msg.ptMouse;
        m_dragStartRatio = m_ratio;
        // nim_duilib 的事件回调返回 false 表示已处理，阻止继续派发/冒泡
        return false;
    }
    if (m_dragging && msg.eventType == ui::kEventMouseMove) {
        const ui::UiRect self = GetPos();
        float ratio = m_dragStartRatio;
        if (m_mode == Horizontal) {
            const int total = self.right - self.left - 6;
            if (total > 0) {
                ratio += static_cast<float>(msg.ptMouse.x - m_dragStartPos.x) / static_cast<float>(total);
            }
        }
        else {
            const int total = self.bottom - self.top - 6;
            if (total > 0) {
                ratio += static_cast<float>(msg.ptMouse.y - m_dragStartPos.y) / static_cast<float>(total);
            }
        }
        if (ratio < 0.05f) ratio = 0.05f;
        if (ratio > 0.95f) ratio = 0.95f;
        m_ratio = ratio;
        SetPos(GetPos());
        return false;
    }
    if (msg.eventType == ui::kEventMouseButtonUp && m_dragging) {
        m_dragging = false;
        return false;
    }
    return true;
}
