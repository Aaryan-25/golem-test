// autosave: saves by itself when you stop typing for a moment
// needs: save
// touches: tick
// setting: after = 10 [2..300]  After how many seconds without a key
// info: It does the same as the save key, so everything that goes with saving happens too (versions keeps the older ones).
// info: So "leave without saving" doesn't bring the old text back any more. Undo does, or versions (Ctrl+O).

// touch: every so many seconds without a key: if the text was changed, save it.
void touch(u64 when, u64 what)
{
    if (when == WHEN_TICK && is_changed() && what % setting_number((u8 *)"after") == 0) please_save();
}
