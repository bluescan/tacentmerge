#pragma once
#include <Foundation/tString.h>
#include <Foundation/tArray.h>

// Three-way line merge: combines remote and local over a common base.
// - A change present on exactly one side is applied.
// - Identical changes on both sides are applied once.
// - Conflicting changes emit conflict markers:
//     <<<<<<< <remoteName>
//     <remote version of the hunk>
//     =======
//     <local version of the hunk>
//     >>>>>>> <localName>
// numConflicts returns the number of conflict hunks.
tArray<tString> ThreeWayMerge(tArray<tString> const& base, tArray<tString> const& remote,
                              tArray<tString> const& local, int& numConflicts,
                              tString const& remoteName, tString const& localName);
