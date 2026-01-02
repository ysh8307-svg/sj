#pragma once

#include <map>
#include <afxstr.h>

class CWnd;
class CTopBarWnd;
class CStatusBarWnd;

// =========================================================
// UiApply
// - Shell에서 UI 리소스(해석된 텍스트)를 Push하기 위한 유틸
// =========================================================
class UiApply
{
public:
    static void ApplyTopBarText(CTopBarWnd& topBar, const std::map<CString, CString>& textMap);
    static void ApplyStatusBarText(CStatusBarWnd& statusBar, const std::map<CString, CString>& textMap);
    static void InvalidateIfValid(CWnd* w);
};
