#pragma once
#include "BaseView.h"
#include <vector>

/*
    Form2ColView
    - 산업용 UI용 2열 텍스트 View
    - 좌: 항목명(Label)
    - 우: 값 + 단위 문자열
    - 하드웨어 실시간 값 "표시 전용"
*/

class Form2ColView : public BaseView
{
public:
    struct Row
    {
        CString label;
        CString value;
    };

public:
    Form2ColView();
    ~Form2ColView() override = default;

    // 구조 설정
    void SetRows(const std::vector<Row>& rows);
    void ClearRows();

    // 값 갱신
    void SetValue(int index, const CString& value);

    // BaseView
    void Draw(CDC* dc) override;

private:
    std::vector<Row> m_rows;

    int m_rowH = 24;
    int m_labelW = 120;   // 좌측 라벨 고정 폭
};
