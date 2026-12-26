// save: writes the text to the pendrive
// touches: text, save instead, leave
// key: save = Ctrl+S  Save the text
// key: too = F2  Save the text (a second key for it)
// setting: leaving = ask [ask|save]  When the text isn't saved: ask, or just save
// setting: ends = unix [unix|windows]  How lines end in the file
// setting: spaces = keep [keep|remove]  Spaces at the end of a line
// info: Without this extension nothing can be saved.
// info: Line ends: windows is for files that go to an old Notepad. Anything else is fine with unix.
// info: Saving never leaves half a file: the new one is written next to the old one, read back, and only then takes its place.

// no_spaces: take the spaces at the end of every line away. From the end to the start, so what is still to do doesn't move.
void no_spaces()
{
    u64 p = text_length;
    while (1) {
        u64 e = p; while (p > 0 && text[p - 1] == ' ') p--;
        if (e > p && !(at > p && at <= e)) change_text(p, e - p, (u8 *)"", 0);
        while (p > 0 && text[p - 1] != '\n') p--;
        if (p == 0) return;
        p--;                                               // now at the end of the line before
    }
}

// write_it: write the text into its file, with the kind of line ends you set, and without spaces at the ends of lines if you want
// that.
void write_it()
{
    if (setting_is((u8 *)"spaces", (u8 *)"remove")) no_spaces();
    u8 *out = text; u64 n = text_length;
    if (setting_is((u8 *)"ends", (u8 *)"windows")) {       // every \n becomes \r\n, in a copy
        out = take(text_length * 2 + 1); n = 0; if (!out) { tell((u8 *)"NOT SAVED: not enough memory"); return; }
        for (u64 i = 0; i < text_length; i++) { if (text[i] == '\n') { out[n] = 13; n++; } out[n] = text[i]; n++; }
    }
    if (write_file(file_name(), out, n)) { saved(); tell((u8 *)"saved"); } else tell((u8 *)"COULDN'T SAVE");
    if (out != text) give(out);
}

// touch: its key, the moment of saving, and leaving with something that isn't saved.
void touch(u64 when, u64 what)
{
    // one of its keys. Needle then tells everyone that there's going to be a save, and:
    if (when == WHEN_ACTION) please_save();
    if (when == WHEN_SAVE) write_it();
    if (when == WHEN_LEAVE) {
        if (setting_is((u8 *)"leaving", (u8 *)"save")) { please_save(); skip(); }      // it didn't work? Then stay
        else { ask_key((u8 *)" Not saved.  s: save and leave   n: leave without saving   any other key: stay "); skip(); }
    }
    if (when == WHEN_ANSWER) {
        if (lower(what) == 's') please_save();
        if (lower(what) == 'n') please_leave();
    }
}
