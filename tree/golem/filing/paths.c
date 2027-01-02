// golem/filing/paths.c: the names of files and folders, and where they lead
// (It goes on in golem/filing/copy.c, golem/filing/bin.c, golem/filing/find.c.)
//
// Commands for files and folders, and the date
//
//   A second pendrive is 3: (list 3:\, copy 3:\photo.bmp photo.bmp). Only FAT ones.
//   copy FROM TO       a file, or a folder with all that is in it       move FROM TO     the same, and the old one goes into the bin
//   folder NAME        make a folder                                    delete NAME      into the bin: the folder bin\, from where "move" brings it back
//   bin                what lies in the bin      bin empty   for good, after your yes
//   where WORD         in the names of your files, and inside your texts         date     day and time
//
// WHAT IS SAFE HERE: nothing is ever written over (there must be no file with the new name yet). Every copy is read back and
// compared before the old one may go. What Golem itself needs (own_text in golem/commands/look.c says what is yours) can be
// copied, but not moved or deleted. The token can't be copied by a task: read_file and rename refuse that.

u64 own_text(u8 *name);                                    // further down: golem/commands/look.c
void list(u8 *name);
// so many folders inside each other when copying, and when taking away. (The longest name, and path_plain: golem/files.c)
enum { FILING_DEEP = 32, REMOVE_DEEP = 64 };
u64 filing_many, filing_no;                                // files copied; how many it didn't manage
// is_folder: is this name a folder?
u64 is_folder(u8 *name)
{
    u64 f = open(name, 1, 0, 0);
    if (!f) return 0;
    u64 yes_ = get_info(f) && get64((u64)info + 72) & 16; close(f);
    return yes_ != 0;
}
// path_join: a folder and a name to one path, with exactly one \ between them.
void path_join(u8 *to, u8 *folder, u8 *name)
{
    to[0] = 0; add(to, folder); u64 n = length(to);
    if (n && to[n - 1] != '\\') add(to, (u8 *)"\\");
    add(to, name);
}
// lower_all: a text in small letters. For the firmware "Bin" and "bin" are the same folder, so everything that decides something
// about a name has to see it that way too.
void lower_all(u8 *to, u8 *from) { u64 i = 0; while (from[i] && i < PATH_LONG) { to[i] = lower(from[i]); i++; } to[i] = 0; }
// path_true: the same path, but its first piece as it is really called. A long name has a short one too (EXTENS~1 is extensions),
// so we open the first piece, and the firmware's note says its true name.
void path_true(u8 *to, u8 *p)
{
    u8 one[400]; u64 k = 0; while (p[k] && p[k] != '\\') { one[k] = p[k]; k++; } one[k] = 0; to[0] = 0;
    u64 f = 0; if (k && !starts(p, (u8 *)"2:") && !starts(p, (u8 *)"3:")) f = open(one, 1, 0, 0); u64 n = 0;
    if (f) {
        if (get_info(f)) for (u64 i = 0; i < 200 && get16((u64)info + 80 + i * 2); i++) n = n + letter_put(to + n,
            get16((u64)info + 80 + i * 2));
        close(f);
    }
    if (n) to[n] = 0; else copy(to, one, k + 1);
    if (length(to) + length(p + k) < PATH_LONG) add(to, p + k);
}
// in_bin: does this lie in the bin?
u64 in_bin(u8 *p) { u8 l[401]; lower_all(l, p); return starts(l, (u8 *)"bin\\"); }
