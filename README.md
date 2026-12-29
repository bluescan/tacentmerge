# tacentmerge
An experiment to see if I can direct a local LLM to create the perfect code merge utility.

## UI Design Decisions

- **No menu bar.** All commands are accessible via the toolbar only. The Win32
  menu bar (`BuildMenu()` in `App.cpp`) is vestigial and will be removed in a
  future cleanup pass. The toolbar is the sole primary UI for user actions
  (Open, Commit/Resolve, Auto-merge, Theme, Collapse/Expand, About, Help).
