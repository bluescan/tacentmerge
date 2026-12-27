#pragma once
#include <Foundation/tString.h>
#include <Foundation/tArray.h>

// One row of the row-oriented line diff.
// Side A == left/remote input, side B == right/local input.
enum class Side { None, A, B };

struct Row
{
  Side side = Side::None;
  int aStart = 0;   // First input-A line (base coords). -1 if this is a B run.
  int aCount = 0;   // Number of input-A lines in this run.
  int bStart = 0;   // First input-B line. -1 if this is an A run.
  int bCount = 0;   // Number of input-B lines in this run.
  bool common() const { return side == Side::None; }
};

struct DiffStats
{
  int added = 0;
  int removed = 0;
};

class Diff
{
public:
  // Split UTF-8 text on '\n' (a trailing newline does not add an empty line).
  static tArray<tString> SplitLines(tString const& text);
  // Row-diff of two line lists (Myers, LCS-based).
  static tArray<Row> DiffLines(tArray<tString> const& left, tArray<tString> const& right);
  // Convenience overloads for raw text.
  static tArray<Row> DiffLines(tString const& leftText, tString const& rightText);
  static tArray<Row> DiffLines(tArray<tString> const& left, tArray<tString> const& right, int& added, int& removed);
  static tArray<Row> DiffLines(tString const& leftText, tString const& rightText, int& added, int& removed);
  static DiffStats StatsOf(tArray<Row> const& rows);
};
