#pragma once
/*
    ServoLayout.h (신규)

    [목적]
    - ServoScreen 레이아웃 비율을 "단일 코드"로 고정한다.
    - Screen은 여기서 산출된 Rect를 View에 SetRect만 수행한다.
    - 기존 ServoScreen 하드코딩 레이아웃은 참고하지 않는다.

    [확정 비율]
    - 전체 가로: LEFT : CENTER : RIGHT = 6 : 2 : 2
    - LEFT 세로: EFT : MODULE : AXIS : LOAD = 4 : 1 : 4 : 1
    - CENTER 세로: 2.5 : 2.5 : 2.5 : 2.5  (동일 4분할)
    - RIGHT 세로: 3 : 3 : 4

    [정책]
    - gap/margin은 Params로 관리(현장 튜닝 포인트).
    - 분할 오차(나머지)는 마지막 블록이 흡수(오차 누적 방지).
*/

#include <afxwin.h>
#include <array>

struct ServoLayout
{
    // 3 Column
    CRect rcLeft;
    CRect rcCenter;
    CRect rcRight;

    // LEFT 4 blocks
    CRect rcEft;
    CRect rcModule;
    CRect rcAxis;
    CRect rcLoadSave;

    // CENTER 4 slots
    std::array<CRect, 4> rcCenterSlots;

    // RIGHT 3 slots
    std::array<CRect, 3> rcRightSlots;
};

namespace ServoLayoutCalc
{
    struct Params
    {
        int outerMargin; // 화면 외곽 여백
        int colGap;      // 컬럼 간격
        int rowGap;      // 블록 간격

        Params(int outerMargin_, int colGap_, int rowGap_)
            : outerMargin(outerMargin_), colGap(colGap_), rowGap(rowGap_)
        {
        }
    };

    // 셀 내부를 퍼센트 기반으로 인셋한다. (예: 10이면 80% 크기로 중앙 배치)
    static inline CRect InsetRectByPct(const CRect& rc, int insetPct)
    {
        const int dx = (rc.Width() * insetPct) / 100;
        const int dy = (rc.Height() * insetPct) / 100;
        CRect r = rc;
        r.DeflateRect(dx, dy);
        return r;
    }

    inline void SplitH(const CRect& rc, const int* weights, int n, int gap, CRect* out)
    {
        const int totalW = rc.Width();
        const int usableW = totalW - gap * (n - 1);

        int sum = 0;
        for (int i = 0; i < n; ++i) sum += weights[i];

        int x = rc.left;
        int used = 0;

        for (int i = 0; i < n; ++i)
        {
            int w = 0;
            if (i == n - 1)
                w = usableW - used; // 마지막이 나머지 흡수
            else
            {
                w = (usableW * weights[i]) / sum;
                used += w;
            }

            out[i] = CRect(x, rc.top, x + w, rc.bottom);
            x += w;
            if (i != n - 1) x += gap;
        }
    }

    inline void SplitV(const CRect& rc, const int* weights, int n, int gap, CRect* out)
    {
        const int totalH = rc.Height();
        const int usableH = totalH - gap * (n - 1);

        int sum = 0;
        for (int i = 0; i < n; ++i) sum += weights[i];

        int y = rc.top;
        int used = 0;

        for (int i = 0; i < n; ++i)
        {
            int h = 0;
            if (i == n - 1)
                h = usableH - used; // 마지막이 나머지 흡수
            else
            {
                h = (usableH * weights[i]) / sum;
                used += h;
            }

            out[i] = CRect(rc.left, y, rc.right, y + h);
            y += h;
            if (i != n - 1) y += gap;
        }
    }

    inline void Compute(const CRect& clientRc, ServoLayout& out, const Params& p)
    {
        // 1) 외곽 여백
        CRect rc = clientRc;
        rc.DeflateRect(p.outerMargin, p.outerMargin);

        // 2) 가로 3분할 6:2:2
        const int colW[3] = { 6, 2, 2 };
        CRect cols[3];
        SplitH(rc, colW, 3, p.colGap, cols);

        out.rcLeft = cols[0];
        out.rcCenter = cols[1];
        out.rcRight = cols[2];

        // 3) LEFT 세로 4:1:4:1
        const int leftH[4] = { 4, 1, 4, 1 };
        CRect leftBlocks[4];
        SplitV(out.rcLeft, leftH, 4, p.rowGap, leftBlocks);

        out.rcEft = leftBlocks[0];
        out.rcModule = leftBlocks[1];
        out.rcAxis = leftBlocks[2];
        out.rcLoadSave = leftBlocks[3];

        // 4) CENTER 동일 4분할 (2.5×4 == 1:1:1:1)
        const int centerH[4] = { 1, 1, 1, 1 };
        CRect centerBlocks[4];
        SplitV(out.rcCenter, centerH, 4, p.rowGap, centerBlocks);
        for (int i = 0; i < 4; ++i) out.rcCenterSlots[i] = centerBlocks[i];

        // 5) RIGHT 3:3:4
        const int rightH[3] = { 3, 3, 4 };
        CRect rightBlocks[3];
        SplitV(out.rcRight, rightH, 3, p.rowGap, rightBlocks);
        for (int i = 0; i < 3; ++i) out.rcRightSlots[i] = rightBlocks[i];
    }
}