// Diff.h - line based diff model used by the merge panels
#ifndef TM_DIFF_H
#define TM_DIFF_H

#include <string>
#include <vector>

namespace tacentmerge
{

// Which side a diff row belongs to (for non-common rows).
enum class Side
{
	None,
	A,
	B,
};

// One row of the shared row model between panel A and panel B.
//
// For common rows, aStart/bStart are the (single) source line on each side
// and aCount/bCount are 1. For non-common rows, the side that owns the lines
// has its own coordinates/count and the opposite side has start -1/count 0.
// A non-common row therefore represents a *run* of N lines on one side with
// nothing on the other (or a replacement: two runs, one per side).
struct Row
{
	bool common = false;
	Side side = Side::None;
	int aStart = -1;
	int aCount = 0;
	int bStart = -1;
	int bCount = 0;
};

struct DiffStats
{
	int common = 0;
	int added = 0;	// A-side lines only
	int removed = 0;	// B-side lines only
	int rows = 0;
};

// Split text into lines, accepting LF, CR and CRLF line endings.
std::vector<std::string> SplitLines(std::string const& text);

// Compute the diff row model between two texts (line based).
std::vector<Row> DiffLines(std::string const& a, std::string const& b);

// Summarize a row model.
DiffStats StatsOf(std::vector<Row> const& rows);

} // namespace tacentmerge

#endif // TM_DIFF_H
