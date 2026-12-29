#include "Merge.h"
#include "Diff.h"
#include <Foundation/tStandard.h>

using namespace tStd;

namespace
{
`t// Per base-line operation for one side:
`t//   del : the base line is removed by that side.
`t//   ins : extra lines (indices into that side) inserted before this base line.
`tstruct Op
`t{
`t`tbool del = false;
`t`ttArray<int> ins;
`t};

`tvoid ParseOps(tArray<Row> const& rows, tArray<Op>& ops, tArray<int>& tail)
`t{
`t`tint baseN = ops.GetNumElements();
`t`tint numRows = rows.GetNumElements();
`t`tfor (int i = 0; i < numRows; i++)
`t`t{
`t`t`tRow const& r = rows[i];
`t`t`tif (r.common()) continue;
`t`t`tif (r.side == Side::A)
`t`t`t{
`t`t`t`tfor (int q = 0; q < r.aCount; q++)
`t`t`t`t{
`t`t`t`t`tint k = r.aStart + q;
`t`t`t`t`tif (k >= 0 && k < baseN) ops[k].del = true;
`t`t`t`t}
`t`t`t}
`t`t`telse
`t`t`t{
`t`t`t`t// Insertion belongs "before" the next common row's base line, or at the tail.
`t`t`t`tint k = baseN;
`t`t`t`tfor (int q = i + 1; q < numRows; q++)
`t`t`t`t{
`t`t`t`t`tif (rows[q].common()) { k = rows[q].aStart; break; }
`t`t`t`t`tif (!rows[q].common()) continue;
`t`t`t`t}
`t`t`t`tif (k >= baseN)
`t`t`t`t{
`t`t`t`t`tfor (int q = 0; q < r.bCount; q++) tail.Append(r.bStart + q);
`t`t`t`t}
`t`t`t`telse
`t`t`t`t{
`t`t`t`t`tfor (int q = 0; q < r.bCount; q++) ops[k].ins.Append(r.bStart + q);
`t`t`t`t}
`t`t`t}
`t`t}
`t}

`tbool SameIns(tArray<int> const& a, tArray<tString> const& A, tArray<int> const& b, tArray<tString> const& B)
`t{
`t`tif (a.GetNumElements() != b.GetNumElements()) return false;
`t`tfor (int i = 0; i < a.GetNumElements(); i++)
`t`t`tif (A[a[i]] != B[b[i]]) return false;
`t`treturn true;
`t}

`tvoid AppendIns(tArray<tString>& out, tArray<int> const& ins, tArray<tString> const& src)
`t{
`t`tfor (int i = 0; i < ins.GetNumElements(); i++) out.Append(src[ins[i]]);
`t}

`tvoid EmitConflict(tArray<tString>& out, int& numConflicts,
`t`t`t`t`t`t`t`t`t`ttArray<tString> const& remoteSection, tArray<tString> const& localSection,
`t`t`t`t`t`t`t`t`t`ttString const& remoteName, tString const& localName)
`t{
`t`tnumConflicts++;
`t`ttString m1 = "<<<<<<< ";
`t`tm1.Append(remoteName);
`t`ttString m2 = ">>>>>>> ";
`t`tm2.Append(localName);
`t`tout.Append(m1);
`t`tfor (int i = 0; i < remoteSection.GetNumElements(); i++) out.Append(remoteSection[i]);
`t`tout.Append("=======");
`t`tfor (int i = 0; i < localSection.GetNumElements(); i++) out.Append(localSection[i]);
`t`tout.Append(m2);
`t}

`t// The section a side presents for this spot: its inserted lines, plus the base
`t// line when that side kept it; empty if that side deleted it and inserted nothing.
`tvoid SectionFor(Op const& op, tString const& baseLine, tArray<int> const& ins,
`t`t`t`t`t`t`t`t`ttArray<tString> const& src, tArray<tString>& section)
`t{
`t`tfor (int i = 0; i < ins.GetNumElements(); i++) section.Append(src[ins[i]]);
`t`tif (!op.del) section.Append(baseLine);
`t}
}

tArray<tString> ThreeWayMerge(tArray<tString> const& base, tArray<tString> const& remote,
`t`t`t`t`t`t`t`t`t`t`t`t`t`t`ttArray<tString> const& local, int& numConflicts,
`t`t`t`t`t`t`t`t`t`t`t`t`t`t`ttString const& remoteName, tString const& localName)
{
`tnumConflicts = 0;
`ttArray<Row> rowsR = Diff::DiffLines(base, remote);
`ttArray<Row> rowsL = Diff::DiffLines(base, local);

`tint baseN = base.GetNumElements();
`ttArray<Op> opsR;
`topsR.ResizeTo(baseN);
`ttArray<Op> opsL;
`topsL.ResizeTo(baseN);
`ttArray<int> tailR, tailL;
`tParseOps(rowsR, opsR, tailR);
`tParseOps(rowsL, opsL, tailL);

`ttArray<tString> out;
`tfor (int k = 0; k < baseN; k++)
`t{
`t`tOp const& R = opsR[k];
`t`tOp const& L = opsL[k];
`t`tbool iR = R.ins.GetNumElements() > 0;
`t`tbool iL = L.ins.GetNumElements() > 0;
`t`ttString const& baseLine = base[k];

`t`tif (!iR && !iL)
`t`t{
`t`t`t// Neither side touched this line (or both deleted it).
`t`t`tif (!R.del || !L.del) out.Append(baseLine);
`t`t}
`t`telse if (iR && !iL)
`t`t{
`t`t`tif (L.del)
`t`t`t{
`t`t`t`t// Local deleted a line that remote modified/inserted around -> conflict.
`t`t`t`ttArray<tString> rSec, lSec;
`t`t`t`tSectionFor(R, baseLine, R.ins, remote, rSec);
`t`t`t`tEmitConflict(out, numConflicts, rSec, lSec, remoteName, localName);
`t`t`t}
`t`t`telse
`t`t`t{
`t`t`t`tAppendIns(out, R.ins, remote);
`t`t`t`tif (!R.del) out.Append(baseLine);
`t`t`t}
`t`t}
`t`telse if (!iR && iL)
`t`t{
`t`t`tif (R.del)
`t`t`t{
`t`t`t`ttArray<tString> rSec, lSec;
`t`t`t`tSectionFor(L, baseLine, L.ins, local, lSec);
`t`t`t`tEmitConflict(out, numConflicts, rSec, lSec, remoteName, localName);
`t`t`t}
`t`t`telse
`t`t`t{
`t`t`t`tAppendIns(out, L.ins, local);
`t`t`t`tif (!L.del) out.Append(baseLine);
`t`t`t}
`t`t}
`t`telse
`t`t{
`t`t`t// Both sides inserted at the same spot.
`t`t`tif (R.del == L.del && SameIns(R.ins, remote, L.ins, local))
`t`t`t{
`t`t`t`t// Identical change: apply once.
`t`t`t`tAppendIns(out, R.ins, remote);
`t`t`t`tif (!R.del) out.Append(baseLine);
`t`t`t}
`t`t`telse
`t`t`t{
`t`t`t`ttArray<tString> rSec, lSec;
`t`t`t`tSectionFor(R, baseLine, R.ins, remote, rSec);
`t`t`t`tSectionFor(L, baseLine, L.ins, local, lSec);
`t`t`t`tEmitConflict(out, numConflicts, rSec, lSec, remoteName, localName);
`t`t`t}
`t`t}
`t}

`t// Trailing insertions (after the last base line).
`tif (tailR.GetNumElements() > 0 || tailL.GetNumElements() > 0)
`t{
`t`tif (tailR.GetNumElements() == 0)
`t`t{
`t`t`tAppendIns(out, tailL, local);
`t`t}
`t`telse if (tailL.GetNumElements() == 0)
`t`t{
`t`t`tAppendIns(out, tailR, remote);
`t`t}
`t`telse if (SameIns(tailR, remote, tailL, local))
`t`t{
`t`t`tAppendIns(out, tailR, remote);
`t`t}
`t`telse
`t`t{
`t`t`ttArray<tString> rSec, lSec;
`t`t`tAppendIns(rSec, tailR, remote);
`t`t`tAppendIns(lSec, tailL, local);
`t`t`tEmitConflict(out, numConflicts, rSec, lSec, remoteName, localName);
`t`t}
`t}

`treturn out;
}
