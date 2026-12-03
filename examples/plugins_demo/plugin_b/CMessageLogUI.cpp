#include "CMessageLogUI.h"
#include <string>

CMessageLogUI::CMessageLogUI(ui::Window* window)
    : CNodeBaseUI(window)
    , m_log(nullptr)
{
    LoadLayout(L"CMessageLogUI.xml");
    m_log = dynamic_cast<ui::RichEdit*>(FindSubControl(L"msg_log"));
}

void CMessageLogUI::OnNodeMessage(const plugin_demo::NodeMessage& msg)
{
    if (m_log == nullptr) {
        return;
    }
    std::wstring line = L"[";
    line += msg.type;
    line += L"] ";
    line += msg.data;
    line += L"  (wParam=";
    line += std::to_wstring(msg.wParam);
    line += L", lParam=";
    line += std::to_wstring(msg.lParam);
    line += L")\r\n";

    std::wstring text = m_log->GetText().c_str();
    if (text.size() > 4000) {
        text.erase(0, text.size() - 4000);
    }
    m_log->SetText((text + line).c_str());
}
