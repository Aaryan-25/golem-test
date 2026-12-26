// eye/code/names.c: reading them the first time: everything that gets a name
// (It belongs to eye/code/words.c, which says what all of it is about.)

// ---- The first time: everything that gets a name
//
// skip_over: we're at an opening
// sign; go on to behind the closing one.
// "deep" counts how many are open: another { inside makes it one more, a } one less. At 0 it's the one we began with.
void skip_over(u64 open_, u64 close_)
{
    u64 deep = 0;
    while (r_word) {
        if (r_word == open_) deep++; if (r_word == close_) { deep--; if (!deep) { read_word(); return; } } read_word();
    }
}
// read_names: go through one script from word to word. We only stop at the four things that give a name out here: enum, typedef,
// and a type (u64, u8, void), behind which stands a function (then a "(" follows) or a shared variable (then an "=", a "[", a ","
// or a ";" does). The inside of a function is jumped over: what gets a name in there belongs only to that function.
void read_names(u64 script)
{
    r_at = get64(script_at(script) + S_AT); r_end = r_at + get64(script_at(script) + S_SIZE); r_line = 1; read_word();
    while (r_word) {
        if (r_is((u8 *)"enum")) {
            read_word(); read_word();
            while (r_word == R_NAME) {
                u64 d = new_def(K_NUMBER, r_from, r_long, script, r_on);
                while (r_word && r_word != ',' && r_word != '}') read_word();
                if (d != NONE) { u64 *x = def_at(d); x[D_TO] = r_from; } if (r_word == ',') read_word();
            }
            while (r_word && r_word != ';') read_word();
        }
        else if (r_is((u8 *)"typedef")) {                  // the name stands behind the star, or at the end
            u64 star = 0;
            while (r_word && r_word != ';') {
                if (star && r_word == R_NAME) {
                    new_def(K_KIND, r_from, r_long, script, r_on); while (r_word && r_word != ';') read_word(); break;
                }
                star = r_word == '*'; read_word();
            }
        }
        else if (r_type()) {
            read_word(); u64 more = 1;
            while (more) {
                while (r_word == '*') read_word();
                more = 0; if (r_word != R_NAME) break;
                u64 name = r_from; u64 n = r_long; u64 on = r_on; read_word();
                if (r_word == '(') {                       // a function; with ; behind it, it is only announced
                    skip_over('(', ')'); if (r_word != '{') break;
                    skip_over('{', '}'); u64 d = new_def(K_FUNCTION, name, n, script, on);
                    if (d != NONE) { u64 *x = def_at(d); x[D_TO] = r_from; if (!r_word) x[D_TO] = r_end; }
                    break;
                }
                u64 d = new_def(K_SHARED, name, n, script, on);
                while (r_word && r_word != ',' && r_word != ';') { if (r_word == '{') skip_over('{', '}'); else read_word(); }
                if (d != NONE) { u64 *x = def_at(d); x[D_TO] = r_from; }
                if (r_word == ',') { more = 1; read_word(); }
            }
            if (r_word == ';') read_word();
        }
        else read_word();
    }
}
