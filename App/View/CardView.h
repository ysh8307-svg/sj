#pragma once
/*
    CardView.h
    - 제목 + 내용 영역을 가진 카드 컨테이너
    - 내부에 여러 Child View를 보유하고 Draw/입력 전달만 담당(로직 없음)
*/

#include "BaseView.h"
#include <vector>

class CardView : public BaseView
{
public:
    CardView();

    void SetTitle(const CString& title) { m_title = title; Invalidate(); }
    const CString& GetTitle() const { return m_title; }

    // Child 관리(소유권: CardView가 소유하지 않는다. Screen이 소유)
    void ClearChildren();
    void AddChild(BaseView* child);

    // Layout: Card 내부 contentRect를 반환(배치는 Screen이 해도 되고 Card가 도와줘도 됨)
    CRect GetContentRect() const;

public:
    void Draw(CDC* dc) override;

    bool OnMouseMove(CPoint pt) override;
    bool OnLButtonDown(CPoint pt) override;
    bool OnLButtonUp(CPoint pt) override;

private:
    CString m_title;
    std::vector<BaseView*> m_children;
};
