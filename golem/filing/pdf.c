// golem/filing/pdf.c: a text as a PDF, to print or send from any other PC or phone
//
//   pdf TEXT.txt       makes TEXT.pdf beside it. Nothing is written over
//
// A PDF is a row of numbered things: the book, its list of pages, the letters it uses, and for each page the page itself and what
// stands on it. At the end is a table that says at which byte each thing begins.
// The page is A4: 595 by 842 points (72 points are an inch). The letters are Courier, which every reader brings along, 10 points
// high; so 87 letters fit in a line, and 60 lines on a page.
// Courier knows English and the accents of Western Europe. Anything else (Hindi, the rupee sign) becomes a ?, and it's said how
// many. For those a PDF would have to bring its own letters.
enum { PDF_WIDE = 87, PDF_HIGH = 60, PDF_PAGES = 2000 };
u8 *pdf_to; u64 pdf_n; u64 *pdf_places; u64 pdf_odd;
// pdf_put: add a text to the PDF.
void pdf_put(u8 *t) { u64 n = length(t); copy(pdf_to + pdf_n, t, n); pdf_n = pdf_n + n; }
// pdf_number: write a number into the PDF, with zeros in front if it needs so many digits.
void pdf_number(u64 n, u64 digits) { u8 t[24]; t[0] = 0; add_number(t, n, digits); pdf_put(t); }
// pdf_thing: begin the next numbered thing of the PDF, and remember where: at its end a PDF has a list of these places.
void pdf_thing(u64 which) { pdf_places[which] = pdf_n; pdf_number(which, 0); pdf_put((u8 *)" 0 obj\n"); }
// pdf_page: one page from here on; the answer is where the next one begins. "write" 0 = only count.
u64 pdf_page(u8 *t, u64 n, u64 at, u64 write)
{
    for (u64 y = 0; y < PDF_HIGH && at < n; y++) {
        // a line: to its end; or, if it's too long, to the last space that fits
        // How many letters fit into this line? Remember the last space.
        u64 x = 0; u64 i = at; u64 space_ = 0;
        while (i < n && t[i] != '\n' && x < PDF_WIDE) {
            u64 used = 1; letter_at(t + i, &used);
            if (t[i] == ' ') space_ = i;
            if (t[i] == 9) x = x + 3;
            if (t[i] != 13) x++;
            i = i + used;
        }
        // The line is too long: break it at that space.
        if (i < n && t[i] != '\n' && t[i] != 13 && space_ > at) i = space_ + 1;
        // Write it, if this isn't only for counting. Signs that a PDF would misunderstand get a \ in front.
        if (write) {
            pdf_put((u8 *)"(");
            for (u64 k = at; k < i;) {
                u64 used = 1; u64 c = letter_at(t + k, &used); k = k + used;
                if (c == 13) continue;
                if (c == 9) {
                    pdf_put((u8 *)"    "); continue;
                }
                if (c < 32 || (c > 126 && c < 160) || c > 255) {
                    c = '?'; pdf_odd++;
                }
                if (c == '(' || c == ')' || c == 92) {
                    pdf_to[pdf_n] = 92; pdf_n++;
                }
                pdf_to[pdf_n] = (u8)c; pdf_n++;
            }
            pdf_put((u8 *)") Tj T*\n");
        }
        // Step over the line's end. It can be one letter or two.
        at = i; if (at < n && t[at] == 13) at++; if (at < n && t[at] == '\n') at++;
    }
    return at;
}
// pdf: the command: a text to a PDF of A4 pages. Long lines are broken between words. It never writes over a file.
void pdf(u8 *name)
{
    // Read the text. A file with a 0 in it is no text.
    u8 a[400]; path_plain(a, name); if (!a[0]) { show_line((u8 *)"pdf: which text? As in: pdf letter.txt"); return; }
    u8 *t = read_file(a); u64 n = file_size;
    if (!t) {
        show_line((u8 *)"pdf: no such file");
        return;
    }
    for (u64 i = 0; i < n; i++) if (!t[i]) {
        give(t); show_line((u8 *)"pdf: that isn't a text");
        return;
    }
    // The same name with .pdf at its end.
    u8 b[410]; copy(b, a, length(a) + 1); u64 l = length(b); u64 dot_ = l;
    for (u64 i = 0; i < l; i++) {
        if (b[i] == '.') dot_ = i;
        if (b[i] == 92) dot_ = l;
    }
    b[dot_] = 0;
    if (dot_ > 390) {
        give(t);
        return;
    }
    add(b, (u8 *)".pdf");
    if (exists(b)) { show(b); show_line((u8 *)" is there already. Nothing is written over"); give(t); return; }
    // Go through it once without writing, only to count the pages: the PDF needs that number at its beginning.
    u64 pages = 0; u64 at = 0;
    while ((at < n || !pages) && pages <= PDF_PAGES) {
        at = pdf_page(t, n, at, 0); pages++;
    }
    if (pages > PDF_PAGES) {
        give(t); show_line((u8 *)"pdf: that's more than 2000 pages");
        return;
    }
    // Take enough memory for the worst case.
    u64 lines = 0;
    for (u64 i = 0; i < n; i++) if (t[i] == '\n') lines++;
    u64 things = 4 + pages * 2; pdf_places = (u64 *)take(things * 8);
    pdf_to = take(n * 4 + (lines + n / 20 + 100) * 12 + pages * 1000 + 4000);
    if (!pdf_to || !pdf_places) {
        show_line((u8 *)"pdf: there isn't enough memory"); give(pdf_to); give((u8 *)pdf_places);
        give(t);
        return;
    }
    // Things 1 to 3: the beginning, the list of pages, and the letters. Then two things for each page: what it is, and what
    // stands on it.
    pdf_n = 0; pdf_odd = 0; pdf_put((u8 *)"%PDF-1.4\n"); pdf_thing(1);
    pdf_put((u8 *)"<< /Type /Catalog /Pages 2 0 R >>\nendobj\n"); pdf_thing(2);
    pdf_put((u8 *)"<< /Type /Pages /Count "); pdf_number(pages, 0); pdf_put((u8 *)" /Kids [");
    for (u64 i = 0; i < pages; i++) {
        pdf_put((u8 *)" "); pdf_number(4 + i * 2, 0); pdf_put((u8 *)" 0 R");
    }
    pdf_put((u8 *)" ] >>\nendobj\n"); pdf_thing(3);
    pdf_put((u8 *)"<< /Type /Font /Subtype /Type1 /BaseFont /Courier /Encoding /WinAnsiEncoding >>\nendobj\n");
    at = 0;
    for (u64 i = 0; i < pages; i++) {
        pdf_thing(4 + i * 2);
        pdf_put((u8 *)"<< /Type /Page /Parent 2 0 R /MediaBox [0 0 595 842] /Resources << /Font << /F 3 0 R >> >> /Contents ");
        pdf_number(5 + i * 2, 0); pdf_put((u8 *)" 0 R >>\nendobj\n");
        // (how long the content is stands in front of it: the room for that is left first, and filled in afterwards)
        pdf_thing(5 + i * 2); pdf_put((u8 *)"<< /Length "); u64 hole = pdf_n;
        pdf_put((u8 *)"0000000 >>\nstream\n"); u64 from = pdf_n;
        pdf_put((u8 *)"BT /F 10 Tf 12.4 TL 36 795 Td\n"); at = pdf_page(t, n, at, 1);
        pdf_put((u8 *)"ET\n");
        u64 end = pdf_n; pdf_n = hole; pdf_number(end - from, 7); pdf_n = end; pdf_put((u8 *)"endstream\nendobj\n");
    }
    u64 table = pdf_n; pdf_put((u8 *)"xref\n0 "); pdf_number(things, 0);
    pdf_put((u8 *)"\n0000000000 65535 f \n");
    for (u64 i = 1; i < things; i++) {
        pdf_number(pdf_places[i], 10); pdf_put((u8 *)" 00000 n \n");
    }
    pdf_put((u8 *)"trailer\n<< /Size "); pdf_number(things, 0);
    pdf_put((u8 *)" /Root 1 0 R >>\nstartxref\n"); pdf_number(table, 0); pdf_put((u8 *)"\n%%EOF\n");
    if (write_file(b, pdf_to, pdf_n)) {
        show(b); show((u8 *)": "); show_number(pages);
        if (pages == 1) show_line((u8 *)" page"); else show_line((u8 *)" pages");
        if (pdf_odd) {
            show_number(pdf_odd);
            show_line((u8 *)" letters became a ?, because this kind of PDF doesn't know them");
        }
    } else show_line((u8 *)"pdf: it couldn't be written");
    give(pdf_to); give((u8 *)pdf_places); give(t);
}
