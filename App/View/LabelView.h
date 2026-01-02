#pragma once
/*
    LabelView.h
    - 단순 텍스트 표시용 View
*/

#include "BaseView.h"


class LabelView : public BaseView
{
public:
    LabelView();
    explicit LabelView(const CString& text);

    void SetText(const CString& text) { m_text = text; Invalidate(); }
    const CString& GetText() const { return m_text; }

    void SetAlign(UINT fmt) { m_format = fmt; Invalidate(); } // DT_LEFT/DT_CENTER/DT_RIGHT 조합

    void Draw(CDC* dc) override;

private:
    CString m_text;
    UINT    m_format = DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS;
};
