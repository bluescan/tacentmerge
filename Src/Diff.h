#pragma once
#include <Foundation/tString.h>
#include <Foundation/tArray.h>

// One row of the row-oriented line diff.
// Side A == left/remote input, side B == right/local input.
enum class Side { None, A, B };

struct Row
{
`tSide side = Side::None;
`tint aStart = 0;   // First input-A line (base coords). -1 if this is a B run.
`tint aCount = 0;   // Number of input-A lines in this run.
`tint bStart = 0;   // First input-B line. -1 if this is an A run.
`tint bCount = 0;   // Number of input-B lines in this run.
`tbool common() const { return side == Side::None; }
};

struct DiffStats
{
`tint added = 0;
`tint removed = 0;
};

class Diff
{
public:
`t// Split UTF-8 text on '\n' (a trailing newline does not add an empty line).
`tstatic tArray<tString> SplitLines(tString const& text);
`t// Row-diff of two line lists (Myers, LCS-based).
`tstatic tArray<Row> DiffLines(tArray<tString> const& left, tArray<tString> const& right);
`t// Convenience overloads for raw text.
`tstatic tArray<Row> DiffLines(tString const& leftText, tString const& rightText);
`tstatic tArray<Row> DiffLines(tArray<tString> const& left, tArray<tString> const& right, int& added, int& removed);
`tstatic tArray<Row> DiffLines(tString const& leftText, tString const& rightText, int& added, int& removed);
`tstatic DiffStats StatsOf(tArray<Row> const& rows);
};
