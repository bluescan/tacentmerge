#include "Merge.h"
#include "Diff.h"
#include <Foundation/tStandard.h>

using namespace tStd;

namespace
{
  // Per base-line operation for one side:
  //   del : the base line is removed by that side.
  //   ins : extra lines (indices into that side) inserted before this base line.
  struct Op
  {
    bool del = false;
    tArray<int> ins;
  };

  void ParseOps(tArray<Row> const& rows, tArray<Op>& ops, tArray<int>& tail)
  {
    int baseN = ops.GetNumElements();
    int numRows = rows.GetNumElements();
    for (int i = 0; i < numRows; i++)
    {
      Row const& r = rows[i];
      if (r.common()) continue;
      if (r.side == Side::A)
      {
        for (int q = 0; q < r.aCount; q++)
        {
          int k = r.aStart + q;
          if (k >= 0 && k < baseN) ops[k].del = true;
        }
      }
      else
      {
        // Insertion belongs "before" the next common row's base line, or at the tail.
        int k = baseN;
        for (int q = i + 1; q < numRows; q++)
        {
          if (rows[q].common()) { k = rows[q].aStart; break; }
          if (!rows[q].common()) continue;
        }
        if (k >= baseN)
        {
          for (int q = 0; q < r.bCount; q++) tail.Append(r.bStart + q);
        }
        else
        {
          for (int q = 0; q < r.bCount; q++) ops[k].ins.Append(r.bStart + q);
        }
      }
    }
  }

  bool SameIns(tArray<int> const& a, tArray<tString> const& A, tArray<int> const& b, tArray<tString> const& B)
  {
    if (a.GetNumElements() != b.GetNumElements()) return false;
    for (int i = 0; i < a.GetNumElements(); i++)
      if (A[a[i]] != B[b[i]]) return false;
    return true;
  }

  void AppendIns(tArray<tString>& out, tArray<int> const& ins, tArray<tString> const& src)
  {
    for (int i = 0; i < ins.GetNumElements(); i++) out.Append(src[ins[i]]);
  }

  void EmitConflict(tArray<tString>& out, int& numConflicts,
                    tArray<tString> const& remoteSection, tArray<tString> const& localSection,
                    tString const& remoteName, tString const& localName)
  {
    numConflicts++;
    tString m1 = "<<<<<<< ";
    m1.Append(remoteName);
    tString m2 = ">>>>>>> ";
    m2.Append(localName);
    out.Append(m1);
    for (int i = 0; i < remoteSection.GetNumElements(); i++) out.Append(remoteSection[i]);
    out.Append("=======");
    for (int i = 0; i < localSection.GetNumElements(); i++) out.Append(localSection[i]);
    out.Append(m2);
  }

  // The section a side presents for this spot: its inserted lines, plus the base
  // line when that side kept it; empty if that side deleted it and inserted nothing.
  void SectionFor(Op const& op, tString const& baseLine, tArray<int> const& ins,
                  tArray<tString> const& src, tArray<tString>& section)
  {
    for (int i = 0; i < ins.GetNumElements(); i++) section.Append(src[ins[i]]);
    if (!op.del) section.Append(baseLine);
  }
}

tArray<tString> ThreeWayMerge(tArray<tString> const& base, tArray<tString> const& remote,
                              tArray<tString> const& local, int& numConflicts,
                              tString const& remoteName, tString const& localName)
{
  numConflicts = 0;
  tArray<Row> rowsR = Diff::DiffLines(base, remote);
  tArray<Row> rowsL = Diff::DiffLines(base, local);

  int baseN = base.GetNumElements();
  tArray<Op> opsR;
  opsR.ResizeTo(baseN);
  tArray<Op> opsL;
  opsL.ResizeTo(baseN);
  tArray<int> tailR, tailL;
  ParseOps(rowsR, opsR, tailR);
  ParseOps(rowsL, opsL, tailL);

  tArray<tString> out;
  for (int k = 0; k < baseN; k++)
  {
    Op const& R = opsR[k];
    Op const& L = opsL[k];
    bool iR = R.ins.GetNumElements() > 0;
    bool iL = L.ins.GetNumElements() > 0;
    tString const& baseLine = base[k];

    if (!iR && !iL)
    {
      // Neither side touched this line (or both deleted it).
      if (!R.del || !L.del) out.Append(baseLine);
    }
    else if (iR && !iL)
    {
      if (L.del)
      {
        // Local deleted a line that remote modified/inserted around -> conflict.
        tArray<tString> rSec, lSec;
        SectionFor(R, baseLine, R.ins, remote, rSec);
        EmitConflict(out, numConflicts, rSec, lSec, remoteName, localName);
      }
      else
      {
        AppendIns(out, R.ins, remote);
        if (!R.del) out.Append(baseLine);
      }
    }
    else if (!iR && iL)
    {
      if (R.del)
      {
        tArray<tString> rSec, lSec;
        SectionFor(L, baseLine, L.ins, local, lSec);
        EmitConflict(out, numConflicts, rSec, lSec, remoteName, localName);
      }
      else
      {
        AppendIns(out, L.ins, local);
        if (!L.del) out.Append(baseLine);
      }
    }
    else
    {
      // Both sides inserted at the same spot.
      if (R.del == L.del && SameIns(R.ins, remote, L.ins, local))
      {
        // Identical change: apply once.
        AppendIns(out, R.ins, remote);
        if (!R.del) out.Append(baseLine);
      }
      else
      {
        tArray<tString> rSec, lSec;
        SectionFor(R, baseLine, R.ins, remote, rSec);
        SectionFor(L, baseLine, L.ins, local, lSec);
        EmitConflict(out, numConflicts, rSec, lSec, remoteName, localName);
      }
    }
  }

  // Trailing insertions (after the last base line).
  if (tailR.GetNumElements() > 0 || tailL.GetNumElements() > 0)
  {
    if (tailR.GetNumElements() == 0)
    {
      AppendIns(out, tailL, local);
    }
    else if (tailL.GetNumElements() == 0)
    {
      AppendIns(out, tailR, remote);
    }
    else if (SameIns(tailR, remote, tailL, local))
    {
      AppendIns(out, tailR, remote);
    }
    else
    {
      tArray<tString> rSec, lSec;
      AppendIns(rSec, tailR, remote);
      AppendIns(lSec, tailL, local);
      EmitConflict(out, numConflicts, rSec, lSec, remoteName, localName);
    }
  }

  return out;
}
