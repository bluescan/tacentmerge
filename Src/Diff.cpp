#include "Diff.h"
#include <Foundation/tStandard.h>

using namespace tStd;

namespace
{
`ttArray<tString> SplitLinesImpl(tString const& text)
`t{
`t`ttArray<tString> out;
`t`tint n = text.Length();
`t`tif (n == 0) { out.Append(tString()); return out; }
`t`t// Split on '\n'. Every segment between newlines is a line (including empty
`t`t// ones). If the text ends with '\n', do not append the trailing empty
`t`t// segment (so "a\nb\n" -> ["a","b"], "a\n\nb" -> ["a","","b"]).
`t`t// Also strip a trailing '\r' from each line (handles CRLF text on Windows).
`t`tint start = 0;
`t`tfor (int i = 0; i < n; i++)
`t`t{
`t`t`tif (text[i] == '\n')
`t`t`t{
`t`t`t`tint len = i - start;
`t`t`t`tif (len > 0 && text[i - 1] == '\r') len--;
`t`t`t`tout.Append(text.Mid(start, len));
`t`t`t`tstart = i + 1;
`t`t`t}
`t`t}
`t`t// Append the final segment (text after the last '\n'); only if the text
`t`t// does not end with '\n' (otherwise it would be empty and redundant).
`t`tif (start < n)
`t`t{
`t`t`tint len = n - start;
`t`t`tif (len > 0 && text[n - 1] == '\r') len--;
`t`t`tout.Append(text.Mid(start, len));
`t`t}
`t`tif (out.GetNumElements() == 0) out.Append(tString());
`t`treturn out;
`t}

`t// LCS-based line diff.
`tvoid Myers(tArray<tString> const& a, tArray<tString> const& b, tArray<Row>& rows)
`t{
`t`tint n = a.GetNumElements();
`t`tint m = b.GetNumElements();

`t`tif (n == 0 && m == 0) return;
`t`tif (n == 0)
`t`t{
`t`t`tRow r;
`t`t`tr.side = Side::B;
`t`t`tr.aStart = -1;
`t`t`tr.aCount = 0;
`t`t`tr.bStart = 0;
`t`t`tr.bCount = m;
`t`t`trows.Append(r);
`t`t`treturn;
`t`t}
`t`tif (m == 0)
`t`t{
`t`t`tRow r;
`t`t`tr.side = Side::A;
`t`t`tr.aStart = 0;
`t`t`tr.aCount = n;
`t`t`tr.bStart = -1;
`t`t`tr.bCount = 0;
`t`t`trows.Append(r);
`t`t`treturn;
`t`t}

`t`t// DP table (flat): dp[i * cols + j] = LCS of a[0..i-1] and b[0..j-1]
`t`tint cols = m + 1;
`t`tint dpSize = (n + 1) * cols;
`t`ttArray<int> dp;
`t`tdp.ResizeTo(dpSize);
`t`tfor (int idx = 0; idx < dpSize; idx++) dp[idx] = 0;
`t`tfor (int i = 1; i <= n; i++)
`t`t`tfor (int j = 1; j <= m; j++)
`t`t`t{
`t`t`t`tif (a[i-1] == b[j-1]) dp[i * cols + j] = dp[(i-1) * cols + (j-1)] + 1;
`t`t`t`telse dp[i * cols + j] = (dp[(i-1) * cols + j] >= dp[i * cols + (j-1)]) ? dp[(i-1) * cols + j] : dp[i * cols + (j-1)];
`t`t`t}

`t`t// Walk the table BACKWARD from (n,m) to (0,0) producing the diff.
`t`t// (Backward walk avoids the forward-walk tie-breaking trap where the
`t`t// walk gets stuck going all the way down one axis.)
`t`ttArray<Row> out;
`t`tint i = n, j = m;
`t`twhile (i > 0 && j > 0)
`t`t{
`t`t`tif (a[i-1] == b[j-1] && dp[i * cols + j] == dp[(i-1) * cols + (j-1)] + 1)
`t`t`t{
`t`t`t`tRow r;
`t`t`t`tr.side = Side::None;
`t`t`t`tr.aStart = i - 1;
`t`t`t`tr.aCount = 1;
`t`t`t`tr.bStart = j - 1;
`t`t`t`tr.bCount = 1;
`t`t`t`tout.Append(r);
`t`t`t`ti--; j--;
`t`t`t}
`t`t`telse if (dp[(i-1) * cols + j] >= dp[i * cols + (j-1)])
`t`t`t{
`t`t`t`tRow r;
`t`t`t`tr.side = Side::A;
`t`t`t`tr.aStart = i - 1;
`t`t`t`tr.aCount = 1;
`t`t`t`tr.bStart = -1;
`t`t`t`tr.bCount = 0;
`t`t`t`tout.Append(r);
`t`t`t`ti--;
`t`t`t}
`t`t`telse
`t`t`t{
`t`t`t`tRow r;
`t`t`t`tr.side = Side::B;
`t`t`t`tr.aStart = -1;
`t`t`t`tr.aCount = 0;
`t`t`t`tr.bStart = j - 1;
`t`t`t`tr.bCount = 1;
`t`t`t`tout.Append(r);
`t`t`t`tj--;
`t`t`t}
`t`t}
`t`twhile (i > 0)
`t`t{
`t`t`tRow r;
`t`t`tr.side = Side::A;
`t`t`tr.aStart = i - 1;
`t`t`tr.aCount = 1;
`t`t`tr.bStart = -1;
`t`t`tr.bCount = 0;
`t`t`tout.Append(r);
`t`t`ti--;
`t`t}
`t`twhile (j > 0)
`t`t{
`t`t`tRow r;
`t`t`tr.side = Side::B;
`t`t`tr.aStart = -1;
`t`t`tr.aCount = 0;
`t`t`tr.bStart = j - 1;
`t`t`tr.bCount = 1;
`t`t`tout.Append(r);
`t`t`tj--;
`t`t}
`t`t// Reverse (we built it backwards).
`t`t{
`t`t`tint lo = 0, hi = out.GetNumElements() - 1;
`t`t`twhile (lo < hi)
`t`t`t{
`t`t`t`tRow tmp = out[lo]; out[lo] = out[hi]; out[hi] = tmp;
`t`t`t`tlo++; hi--;
`t`t`t}
`t`t}

`t`t// Merge consecutive same-side runs.
`t`ttArray<Row> merged;
`t`tfor (int q = 0; q < out.GetNumElements(); q++)
`t`t{
`t`t`tRow const& r = out[q];
`t`t`tif (q > 0 && merged.GetNumElements() > 0)
`t`t`t{
`t`t`t`tRow& last = merged[merged.GetNumElements() - 1];
`t`t`t`tif (last.side == r.side)
`t`t`t`t{
`t`t`t`t`tif (r.side == Side::A) last.aCount += r.aCount;
`t`t`t`t`telse if (r.side == Side::B) last.bCount += r.bCount;
`t`t`t`t`telse { last.aCount += r.aCount; last.bCount += r.bCount; }
`t`t`t`t`tcontinue;
`t`t`t`t}
`t`t`t}
`t`t`tmerged.Append(r);
`t`t}
`t`trows = merged;
`t}
}

tArray<tString> Diff::SplitLines(tString const& text)
{
`treturn SplitLinesImpl(text);
}

tArray<Row> Diff::DiffLines(tArray<tString> const& left, tArray<tString> const& right)
{
`ttArray<Row> rows;
`tMyers(left, right, rows);
`treturn rows;
}

tArray<Row> Diff::DiffLines(tString const& leftText, tString const& rightText)
{
`treturn DiffLines(SplitLinesImpl(leftText), SplitLinesImpl(rightText));
}

tArray<Row> Diff::DiffLines(tArray<tString> const& left, tArray<tString> const& right, int& added, int& removed)
{
`ttArray<Row> rows = DiffLines(left, right);
`tDiffStats st = StatsOf(rows);
`tadded = st.added;
`tremoved = st.removed;
`treturn rows;
}

tArray<Row> Diff::DiffLines(tString const& leftText, tString const& rightText, int& added, int& removed)
{
`ttArray<Row> rows = DiffLines(leftText, rightText);
`tDiffStats st = StatsOf(rows);
`tadded = st.added;
`tremoved = st.removed;
`treturn rows;
}

DiffStats Diff::StatsOf(tArray<Row> const& rows)
{
`tDiffStats st;
`tfor (int i = 0; i < rows.GetNumElements(); i++)
`t{
`t`tRow const& r = rows[i];
`t`tif (r.side == Side::A) st.removed += r.aCount;
`t`telse if (r.side == Side::B) st.added += r.bCount;
`t}
`treturn st;
}

