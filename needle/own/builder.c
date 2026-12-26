// builder: builds what you changed, without leaving the text
// needs: save
// key: build = F9  Save, and build what was changed
// info: Is it an extension you have open? Then that one is built, and works at once.
// info: Otherwise it does what build does on the command screen. If there's a mistake, it takes you to the line.

// touch: its key was pressed: build.
void touch(u64 when, u64 what) { if (when == WHEN_ACTION && what) please_build(); }
