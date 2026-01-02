#pragma once
/*
    GridView.h
    - N×M 격자 컨테이너
    - Child View를 셀에 배치하고 입력을 전달한다.
*/

#include "BaseView.h"
#include <vector>

class GridView : public BaseView
{
public:
    GridView();

    void SetGrid(int rows, int cols);
    int GetRows() const { return m_rows; }
    int GetCols() const { return m_cols; }

    void Clear();
    void SetChild(int r, int c, BaseView* child);

    // 배치를 GridView가 수행(단순 균등 분할)
    void Layout();

public:
    void Draw(CDC* dc) override;

    bool OnMouseMove(CPoint pt) override;
    bool OnLButtonDown(CPoint pt) override;
    bool OnLButtonUp(CPoint pt) override;

private:
    BaseView* HitChild(CPoint pt) const;
    int Index(int r, int c) const { return r * m_cols + c; }

private:
    int m_rows = 1;
    int m_cols = 1;
    std::vector<BaseView*> m_cells; // 소유권 없음
};
