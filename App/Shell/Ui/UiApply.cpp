#include "pch.h"
#include "App/Shell/Ui/UiApply.h"

#include <afxwin.h>

#include "App/Shell/TopBarWnd.h"
#include "App/Shell/StatusBarWnd.h"

void UiApply::ApplyTopBarText(CTopBarWnd& topBar, const std::map<CString, CString>& textMap)
{
    if (topBar.GetSafeHwnd() == nullptr)
        return;

    topBar.UpdateText(textMap);
    topBar.Invalidate(FALSE);
}

void UiApply::ApplyStatusBarText(CStatusBarWnd& statusBar, const std::map<CString, CString>& textMap)
{
    if (statusBar.GetSafeHwnd() == nullptr)
        return;

    statusBar.UpdateText(textMap);
    statusBar.Invalidate(FALSE);
}

void UiApply::InvalidateIfValid(CWnd* w)
{
    if (w && w->GetSafeHwnd() != nullptr)
        w->Invalidate(FALSE);
}
