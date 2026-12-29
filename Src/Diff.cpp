#include "Diff.h"
#include <Foundation/tStandard.h>

using namespace tStd;

namespace
{
  tArray<tString> SplitLinesImpl(tString const& text)
  {
    tArray<tString> out;
    int n = text.Length();
    if (n == 0) { out.Append(tString()); return out; }
    // Split on '\n'. Every segment between newlines is a line (including empty
    // ones). If the text ends with '\n', do not append the trailing empty
    // segment (so "a\nb\n" -> ["a","b"], "a\n\nb" -> ["a","","b"]).
    // Also strip a trailing '\r' from each line (handles CRLF text on Windows).
    int start = 0;
    for (int i = 0; i < n; i++)
    {
      if (text[i] == '\n')
      {
        int len = i - start;
        if (len > 0 && text[i - 1] == '\r') len--;
        out.Append(text.Mid(start, len));
        start = i + 1;
      }
    }
    // Append the final segment (text after the last '\n'); only if the text
    // does not end with '\n' (otherwise it would be empty and redundant).
    if (start < n)
    {
      int len = n - start;
      if (len > 0 && text[n - 1] == '\r') len--;
      out.Append(text.Mid(start, len));
    }
    if (out.GetNumElements() == 0) out.Append(tString());
    return out;
  }

  // LCS-based line diff.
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

    // DP table (flat): dp[i * cols + j] = LCS of a[0..i-1] and b[0..j-1]
    int cols = m + 1;
    int dpSize = (n + 1) * cols;
    tArray<int> dp;
    dp.ResizeTo(dpSize);
    for (int idx = 0; idx < dpSize; idx++) dp[idx] = 0;
    for (int i = 1; i <= n; i++)
      for (int j = 1; j <= m; j++)
      {
        if (a[i-1] == b[j-1]) dp[i * cols + j] = dp[(i-1) * cols + (j-1)] + 1;
        else dp[i * cols + j] = (dp[(i-1) * cols + j] >= dp[i * cols + (j-1)]) ? dp[(i-1) * cols + j] : dp[i * cols + (j-1)];
      }

    // Walk the table BACKWARD from (n,m) to (0,0) producing the diff.
    // (Backward walk avoids the forward-walk tie-breaking trap where the
    // walk gets stuck going all the way down one axis.)
    tArray<Row> out;
    int i = n, j = m;
    while (i > 0 && j > 0)
    {
      if (a[i-1] == b[j-1] && dp[i * cols + j] == dp[(i-1) * cols + (j-1)] + 1)
      {
        Row r;
        r.side = Side::None;
        r.aStart = i - 1;
        r.aCount = 1;
        r.bStart = j - 1;
        r.bCount = 1;
        out.Append(r);
        i--; j--;
      }
      else if (dp[(i-1) * cols + j] >= dp[i * cols + (j-1)])
      {
        Row r;
        r.side = Side::A;
        r.aStart = i - 1;
        r.aCount = 1;
        r.bStart = -1;
        r.bCount = 0;
        out.Append(r);
        i--;
      }
      else
      {
        Row r;
        r.side = Side::B;
        r.aStart = -1;
        r.aCount = 0;
        r.bStart = j - 1;
        r.bCount = 1;
        out.Append(r);
        j--;
      }
    }
    while (i > 0)
    {
      Row r;
      r.side = Side::A;
      r.aStart = i - 1;
      r.aCount = 1;
      r.bStart = -1;
      r.bCount = 0;
      out.Append(r);
      i--;
    }
    while (j > 0)
    {
      Row r;
      r.side = Side::B;
      r.aStart = -1;
      r.aCount = 0;
      r.bStart = j - 1;
      r.bCount = 1;
      out.Append(r);
      j--;
    }
    // Reverse (we built it backwards).
    {
      int lo = 0, hi = out.GetNumElements() - 1;
      while (lo < hi)
      {
        Row tmp = out[lo]; out[lo] = out[hi]; out[hi] = tmp;
        lo++; hi--;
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
          else if (r.side == Side::B) last.bCount += r.bCount;
          else { last.aCount += r.aCount; last.bCount += r.bCount; }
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

