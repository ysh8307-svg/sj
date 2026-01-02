#pragma once
/*
    ListView.h

    [역할]
    - 컬럼 헤더 + Row 렌더링용 View
    - Screen(또는 상위)은 컬럼/행 데이터만 주입한다.
    - (스크롤/선택/정렬) 기능은 이후 단계에서 확장한다.

    [산업/유지보수 원칙]
    - View는 "표시(UI)"만 담당한다. 제어/정책 판단 금지.
    - 외부에서 데이터를 주입(SetColumns/SetRows)하면 Invalidate로 갱신한다.
*/

#include "BaseView.h"
#include <vector>

class ListView : public BaseView
{
public:
    struct Column
    {
        CString title;   // 헤더 텍스트
        int     width = 80; // 픽셀 폭(고정). -1이면 남는 폭 자동 분배(옵션)
        UINT    align = DT_LEFT; // DT_LEFT/DT_CENTER/DT_RIGHT
    };

    struct Row
    {
        std::vector<CString> cells; // 컬럼 순서와 동일
    };

public:
    ListView();
    ~ListView() override;

    // 데이터 주입 API (표시만)
    void SetColumns(const std::vector<Column>& cols);
    void SetRows(const std::vector<Row>& rows);
    void ClearRows();
    void AddRow(const Row& row);

    // 옵션(필요 시)
    void SetHeaderHeight(int h);
    void SetRowHeight(int h);

    // BaseView
    void Draw(CDC* dc) override;

private:
    void DrawHeader(CDC* dc, const CRect& rcHeader);
    void DrawRows(CDC* dc, const CRect& rcRows);

    // 컬럼 폭 계산(유지보수/안정성)
    void BuildColumnRects(const CRect& rc, std::vector<CRect>& out) const;

private:
    std::vector<Column> m_cols;
    std::vector<Row>    m_rows;

    int m_headerH = 24;
    int m_rowH = 22;
};
