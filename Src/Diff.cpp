// Diff.cpp - Myers O(ND) diff with an LCS fallback for very large inputs
#include "Diff.h"
#include <algorithm>

namespace tacentmerge
{

std::vector<std::string> SplitLines(std::string const& text)
{
	std::vector<std::string> lines;
	size_t n = text.size();
	size_t i0 = 0;
	for (size_t i = 0; i < n; i++)
	{
		char c = text[i];
		if (c == '\n')
		{
			lines.emplace_back(text, i0, i - i0);
			i0 = i + 1;
		}
		else if (c == '\r')
		{
			lines.emplace_back(text, i0, i - i0);
			i0 = i + 1;
			if (i0 < n && text[i0] == '\n')
				i0++;
		}
	}
	if (i0 < n)
		lines.emplace_back(text, i0, n - i0);
	return lines;
}

namespace
{

// Merge consecutive non-common rows on the same side into one run.
void MergeRuns(std::vector<Row>& rows)
{
	std::vector<Row> merged;
	for (Row const& r : rows)
	{
		if (!r.common && !merged.empty() && !merged.back().common &&
			merged.back().side == r.side)
		{
			merged.back().aCount += r.aCount;
			merged.back().bCount += r.bCount;
		}
		else
			merged.push_back(r);
	}
	rows.swap(merged);
}

// Myers O(ND) diff on slices LA[a0..a0+n), LB[b0..b0+m).
std::vector<Row> MyersDiff(std::vector<std::string> const& LA, int a0,
	std::vector<std::string> const& LB, int b0, int n, int m)
{
	const int maxD = n + m;
	// v[d] holds the frontier for edit-distance d; d ranges 0..maxD inclusive,
	// so we need maxD + 1 slots (an off-by-one here was an OOB heap write).
	std::vector<std::vector<int>> v(static_cast<size_t>(maxD) + 1);
	int finalD = -1;

	for (int d = 0; d <= maxD; d++)
	{
		std::vector<int> cur(static_cast<size_t>(2 * d + 1), -1);
		for (int k = -d; k <= d; k += 2)
		{
			int x;
			if (k == -d)
				x = (d == 0) ? 0 : v[d - 1][0];
			else if (k == d)
				x = v[d - 1][2 * (d - 1)];
			else
			{
				int down = v[d - 1][k - 1 + (d - 1)];
				int diag = v[d - 1][k + 1 + (d - 1)];
				x = (down >= diag) ? down : diag + 1;
			}
			int y = d - k - x;
			while (x < n && y < m && LA[a0 + x] == LB[b0 + y])
			{
				x++;
				y++;
			}
			cur[k + d] = x;
			if (x >= n && y >= m)
			{
				finalD = d;
				break;
			}
		}
		v[d] = std::move(cur);
		if (finalD >= 0)
			break;
	}
	if (finalD < 0)
		return {};

	// Backtrack (reversed move list: kCommon, kFromA, kFromB).
	enum Mv { kCommon = 0, kFromA = 1, kFromB = 2 };
	std::vector<int> rev;
	int px = n, py = m;
	for (int d = finalD; d >= 1; d--)
	{
		int k = px - py;
		int kPrev;
		if (k == -d)
			kPrev = k + 1;
		else if (k == d)
			kPrev = k - 1;
		else
			kPrev = (v[d - 1][k - 1 + (d - 1)] >= v[d - 1][k + 1 + (d - 1)])
				? (k - 1) : (k + 1);
		int xPrev = v[d - 1][kPrev + (d - 1)];
		int yPrev = xPrev - (d - 1) - kPrev;
		int diag = px - xPrev;
		for (int i = 0; i < diag; i++)
		{
			rev.push_back(kCommon);
			px--;
			py--;
		}
		if (px == xPrev)
		{
			py--;
			rev.push_back(kFromB);
		}
		else
		{
			px--;
			rev.push_back(kFromA);
		}
	}
	std::vector<int> fwd;
	fwd.reserve(rev.size());
	for (auto it = rev.rbegin(); it != rev.rend(); ++it)
		fwd.push_back(*it);

	std::vector<Row> out;
	out.reserve(fwd.size());
	int x = 0, y = 0;
	for (int mv : fwd)
	{
		if (mv == kCommon)
		{
			out.push_back(Row{ true, Side::None, a0 + x, 1, b0 + y, 1 });
			x++;
			y++;
		}
		else if (mv == kFromA)
		{
			out.push_back(Row{ false, Side::A, a0 + x, 1, -1, 0 });
			x++;
		}
		else
		{
			out.push_back(Row{ false, Side::B, -1, 0, b0 + y, 1 });
			y++;
		}
	}
	MergeRuns(out);
	return out;
}

// LCS based fallback for inputs where O(ND) would be too slow.
std::vector<Row> LcsDiff(std::vector<std::string> const& LA, int a0,
	std::vector<std::string> const& LB, int b0, int n, int m)
{
	const size_t w = static_cast<size_t>(m) + 1;
	std::vector<int> dp(static_cast<size_t>(n) * w + w, 0);
	auto I = [w](int i, int j) -> size_t { return static_cast<size_t>(i) * w + j; };
	for (int i = n - 1; i >= 0; i--)
		for (int j = m - 1; j >= 0; j--)
			dp[I(i, j)] = (LA[a0 + i] == LB[b0 + j])
				? dp[I(i + 1, j + 1)] + 1
				: std::max(dp[I(i + 1, j)], dp[I(i, j + 1)]);

	std::vector<Row> out;
	int i = 0, j = 0;
	while (i < n && j < m)
	{
		if (LA[a0 + i] == LB[b0 + j])
		{
			out.push_back(Row{ true, Side::None, a0 + i, 1, b0 + j, 1 });
			i++;
			j++;
		}
		else if (dp[I(i + 1, j)] >= dp[I(i, j + 1)])
		{
			out.push_back(Row{ false, Side::A, a0 + i, 1, -1, 0 });
			i++;
		}
		else
		{
			out.push_back(Row{ false, Side::B, -1, 0, b0 + j, 1 });
			j++;
		}
	}
	while (i < n)
	{
		out.push_back(Row{ false, Side::A, a0 + i, 1, -1, 0 });
		i++;
	}
	while (j < m)
	{
		out.push_back(Row{ false, Side::B, -1, 0, b0 + j, 1 });
		j++;
	}
	MergeRuns(out);
	return out;
}

} // namespace

std::vector<Row> DiffLines(std::string const& a, std::string const& b)
{
	std::vector<std::string> const LA = SplitLines(a);
	std::vector<std::string> const LB = SplitLines(b);
	const int n = static_cast<int>(LA.size());
	const int m = static_cast<int>(LB.size());

	// Strip identical prefix and suffix for speed.
	int pre = 0;
	while (pre < n && pre < m && LA[pre] == LB[pre])
		pre++;
	int suf = 0;
	while (suf < (n - pre) && suf < (m - pre) && LA[n - 1 - suf] == LB[m - 1 - suf])
		suf++;

	std::vector<Row> rows;
	if (pre > 0)
	{
		rows.reserve(static_cast<size_t>(pre) + 8);
		for (int i = 0; i < pre; i++)
			rows.push_back(Row{ true, Side::None, i, 1, i, 1 });
	}

	const int aLen = n - pre - suf;
	const int bLen = m - pre - suf;
	if (aLen > 0 && bLen > 0)
	{
		std::vector<Row> mid;
		if (1LL * aLen * bLen <= 4000000LL)
			mid = MyersDiff(LA, pre, LB, pre, aLen, bLen);
		else
			mid = LcsDiff(LA, pre, LB, pre, aLen, bLen);
		rows.insert(rows.end(), mid.begin(), mid.end());
	}
	else if (aLen > 0)
		rows.push_back(Row{ false, Side::A, pre, aLen, -1, 0 });
	else if (bLen > 0)
		rows.push_back(Row{ false, Side::B, -1, 0, pre, bLen });

	if (suf > 0)
	{
		for (int i = 0; i < suf; i++)
			rows.push_back(Row{ true, Side::None, n - suf + i, 1, m - suf + i, 1 });
	}
	return rows;
}

DiffStats StatsOf(std::vector<Row> const& rows)
{
	DiffStats s;
	s.rows = static_cast<int>(rows.size());
	for (Row const& r : rows)
	{
		if (r.common)
			s.common += r.aCount;
		else if (r.side == Side::A)
			s.added += r.aCount;
		else
			s.removed += r.bCount;
	}
	return s;
}

} // namespace tacentmerge
