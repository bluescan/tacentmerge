#include "Diff.h"
#include <Foundation/tStandard.h>

using namespace tStd;

namespace
{
  tArray<tString> SplitLinesImpl(tString const& text)
  {
    tArray<tString> out;
    int n = text.Length();
    int start = 0;
    for (int i = 0; i <= n; i++)
    {
      bool endLine = (i == n) || (text[i] == '\n');
      if (endLine)
      {
        if (i > start || out.GetNumElements() == 0)
          out.Append(text.Mid(start, i - start));
        start = i + 1;
      }
    }
    if (out.GetNumElements() == 0) out.Append(tString());
    return out;
  }

  int LCSWidth(tArray<tString> const& a, tArray<tString> const& b, int cap = 200000)
  {
    int na = a.GetNumElements();
    int nb = b.GetNumElements();
    int w = 0;
    while (w < cap && (na < w || nb < w)) w++;
    if (na < w) w = na;
    if (nb < w) w = nb;
    return w;
  }

  // Myers diff on line indices.
  void Myers(tArray<tString> const& a, tArray<tString> const& b, tArray<Row>& rows)
  {
    int n = a.GetNumElements();
    int m = b.GetNumElements();

    if (n == 0 && m == 0) return;
    if (n == 0)
    {
      Row r;
      r.side = Side::B;
      r.aStart = -1;
      r.aCount = 0;
      r.bStart = 0;
      r.bCount = m;
      rows.Append(r);
      return;
    }
    if (m == 0)
    {
      Row r;
      r.side = Side::A;
      r.aStart = 0;
      r.aCount = n;
      r.bStart = -1;
      r.bCount = 0;
      rows.Append(r);
      return;
    }

    int w = LCSWidth(a, b);
    if (w < 1) return;
    int vMax = n + m + 2 * w;
    int dMax = n + m;

    tArray<tArray<int>> fwd;
    fwd.ResizeTo(dMax + 1);
    tArray<tArray<int>> rev;
    rev.ResizeTo(dMax + 1);

    for (int d = 0; d <= dMax; d++)
    {
      {
        tArray<int> cur;
        for (int k = -d; k <= d; k += 2)
        {
          int x = 0;
          if (k == -d) x = (d == 0) ? 0 : fwd[d - 1][k + 1 + d - 1];
          else if (k == d) x = (d == 0) ? 0 : fwd[d - 1][k - 1 + d - 1];
          else
          {
            int down = fwd[d - 1][k + 1 + d - 1];
            int right = fwd[d - 1][k - 1 + d - 1];
            x = (down >= right) ? down : right;
          }
          int y = d - k + x;
          while (x < n && y < m && a[x] == b[y]) { x++; y++; }
          if (x >= vMax) x = vMax - 1;
          if (x < 0) x = 0;
          cur.Append(x);
        }
        fwd[d] = cur;
        if (fwd[d][d + d] >= n) break;
      }
      {
        tArray<int> cur;
        for (int k = -d; k <= d; k += 2)
        {
          int x = 0;
          if (k == -d) x = (d == 0) ? 0 : rev[d - 1][k + 1 + d - 1];
          else if (k == d) x = (d == 0) ? 0 : rev[d - 1][k - 1 + d - 1];
          else
          {
            int down = rev[d - 1][k + 1 + d - 1];
            int right = rev[d - 1][k - 1 + d - 1];
            x = (down >= right) ? down : right;
          }
          int y = d - k + x;
          while (x < n && y < m && a[n - 1 - x] == b[m - 1 - y]) { x++; y++; }
          if (x >= vMax) x = vMax - 1;
          if (x < 0) x = 0;
          cur.Append(x);
        }
        rev[d] = cur;
        if (rev[d][d + d] >= n) break;
      }
    }

    int k = 0, x = 0, y = 0, d = 0;
    while (x < n || y < m)
    {
      if (d > dMax) break;
      if (d > 0 && k < -d) k = -d;
      if (d > 0 && k > d) k = d;
      int xn = 0;
      if (k == -d) xn = (d == 0) ? 0 : fwd[d - 1][k + 1 + d - 1];
      else if (k == d) xn = (d == 0) ? 0 : fwd[d - 1][k - 1 + d - 1];
      else
      {
        int down = fwd[d - 1][k + 1 + d - 1];
        int right = fwd[d - 1][k - 1 + d - 1];
        xn = (down >= right) ? down : right;
      }
      int yn = d - k + xn;
      if (xn > x || (xn == x && yn > y))
      {
        if (xn > x) x = xn;
        else y = yn;
        while (x < n && y < m && a[x] == b[y]) { x++; y++; }
      }
      else
      {
        d++;
        if (d == 0) k = 0;
        else if (k < -d) k = -d;
        else if (k > d) k = d;
      }
    }

    tArray<Row> out;
    int i = 0, j = 0;
    while (i < n || j < m)
    {
      if (i < n && j < m && a[i] == b[j])
      {
        Row r;
        r.side = Side::None;
        r.aStart = i;
        r.aCount = 1;
        r.bStart = j;
        r.bCount = 1;
        out.Append(r);
        i++;
        j++;
      }
      else if (j < m && a[i] != b[j])
      {
        Row r;
        r.side = Side::B;
        r.aStart = -1;
        r.aCount = 0;
        r.bStart = j;
        r.bCount = 1;
        out.Append(r);
        j++;
      }
      else
      {
        Row r;
        r.side = Side::A;
        r.aStart = i;
        r.aCount = 1;
        r.bStart = -1;
        r.bCount = 0;
        out.Append(r);
        i++;
      }
    }

    // Merge consecutive same-side runs.
    tArray<Row> merged;
    for (int q = 0; q < out.GetNumElements(); q++)
    {
      Row const& r = out[q];
      if (q > 0 && merged.GetNumElements() > 0)
      {
        Row& last = merged[merged.GetNumElements() - 1];
        if (last.side == r.side)
        {
          if (r.side == Side::A) last.aCount += r.aCount;
          else last.bCount += r.bCount;
          continue;
        }
      }
      merged.Append(r);
    }
    rows = merged;
  }
}

tArray<tString> Diff::SplitLines(tString const& text)
{
  return SplitLinesImpl(text);
}

tArray<Row> Diff::DiffLines(tArray<tString> const& left, tArray<tString> const& right)
{
  tArray<Row> rows;
  Myers(left, right, rows);
  return rows;
}

tArray<Row> Diff::DiffLines(tString const& leftText, tString const& rightText)
{
  return DiffLines(SplitLinesImpl(leftText), SplitLinesImpl(rightText));
}

tArray<Row> Diff::DiffLines(tArray<tString> const& left, tArray<tString> const& right, int& added, int& removed)
{
  tArray<Row> rows = DiffLines(left, right);
  DiffStats st = StatsOf(rows);
  added = st.added;
  removed = st.removed;
  return rows;
}

tArray<Row> Diff::DiffLines(tString const& leftText, tString const& rightText, int& added, int& removed)
{
  tArray<Row> rows = DiffLines(leftText, rightText);
  DiffStats st = StatsOf(rows);
  added = st.added;
  removed = st.removed;
  return rows;
}

DiffStats Diff::StatsOf(tArray<Row> const& rows)
{
  DiffStats st;
  for (int i = 0; i < rows.GetNumElements(); i++)
  {
    Row const& r = rows[i];
    if (r.side == Side::A) st.removed += r.aCount;
    else if (r.side == Side::B) st.added += r.bCount;
  }
  return st;
}

