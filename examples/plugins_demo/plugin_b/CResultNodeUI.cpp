#include "CResultNodeUI.h"
#include <wchar.h>

CResultNodeUI::CResultNodeUI(ui::Window* window)
    : CNodeBaseUI(window)
    , m_result(nullptr)
{
    LoadLayout(L"CResultNodeUI.xml");
    m_result = dynamic_cast<ui::RichEdit*>(FindSubControl(L"result_value"));
}

void CResultNodeUI::OnNodeMessage(const plugin_demo::NodeMessage& msg)
{
    if (wcscmp(msg.type, L"add_result") != 0 || m_result == nullptr) {
        return;
    }
    m_result->SetText(msg.data);
}
