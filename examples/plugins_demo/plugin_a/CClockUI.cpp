#include "CClockUI.h"
#include <ctime>

CClockUI::CClockUI(ui::Window* window)
    : NodeBase(window)
    , m_timeLabel(nullptr)
    , m_timerId(0)
{
    // 控件布局全部来自 XML，代码只负责取控件引用与业务逻辑
    LoadLayout(L"CClockUI.xml");
    m_timeLabel = dynamic_cast<ui::Label*>(FindSubControl(L"clock_time"));

    UpdateTime();
    // 使用 duilib 的全局定时器，回调在 UI 线程执行
    m_timerId = ui::GlobalManager::Instance().Timer().AddTimer(
        GetWeakFlag(), [this]() { UpdateTime(); }, 1000);
}

CClockUI::~CClockUI()
{
    if (m_timerId != 0) {
        ui::GlobalManager::Instance().Timer().RemoveTimer(m_timerId);
    }
}

void CClockUI::UpdateTime()
{
    if (m_timeLabel == nullptr) {
        return;
    }
    time_t now = time(nullptr);
    struct tm tmv;
    localtime_s(&tmv, &now);
    wchar_t buf[64] = { 0 };
    wcsftime(buf, 64, L"%Y-%m-%d  %H:%M:%S", &tmv);
    m_timeLabel->SetText(buf);
}
