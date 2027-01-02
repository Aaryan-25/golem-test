// golem/online/told.c: the command traffic: the table of the internet's traffic as text
// (It belongs to golem/online/way.c; the table itself is explained in golem/traffic.c.)

// told_row: one line: what went out, what came in, who, what, and where.
void told_row(u64 t, u64 i)
{
    u64 r = traffic_row(t, i); u8 l[200]; u8 w[80]; l[0] = 0;
    w[0] = 0; add_number(w, get64(r + TR_OUT), 0); for (u64 k = length(w); k < 12; k++) add(l, (u8 *)" "); add(l, w);
    w[0] = 0; add_number(w, get64(r + TR_IN), 0);
    for (u64 k = length(w); k < 12; k++) add(l, (u8 *)" ");
    add(l, w); add(l, (u8 *)"  ");
    traffic_who(w, r, i); add(l, w); for (u64 k = length(w); k < 18; k++) add(l, (u8 *)" ");
    add(l, traffic_what(r)); for (u64 k = length(traffic_what(r)); k < 15; k++) add(l, (u8 *)" ");
    traffic_place(w, r, 50); add(l, w);
    if (get64(r + TR_PORT)) { add(l, (u8 *)"/"); add_number(l, get64(r + TR_PORT), 0); }
    u64 f = get64(r + TR_FLAGS); u64 k = get64(r + TR_KIND);
    if (f & TF_REFUSED) add(l, (u8 *)"  (it said: go away)");
    else if ((k == 6 || k == 17) && !get64(r + TR_IN) && !(f & TF_OTHERS)) add(l, (u8 *)"  (no answer)");
    show_line(l);
}
// traffic: everything that left and came since it's counted, the biggest first. In a task only the sums: whom you talk to isn't
// for a report.
void traffic()
{
    u64 *order = (u64 *)take(T_MOST * 8); u8 *t_ = take(T_ALL); u64 t = (u64)t_;
    if (!order || !t_ || !traffic_take(t_)) {
        show_line((u8 *)"traffic: it isn't counted. Switch it on: SETTINGS, UPDATES, RECORD, \"Count the traffic\".");
        give((u8 *)order); give(t_); return;
    }
    u64 many = traffic_order(t, order, SHELVES);
    if (!record) {
        token_shown = 1; show_line((u8 *)"         OUT          IN  WHO               WHAT           WHERE");
        for (u64 i = 0; i < many; i++) told_row(t, order[i]);
    }
    show((u8 *)"Left this PC: "); show_number(get64(t + T_OUT)); show((u8 *)" bytes in "); show_number(get64(t + T_OUT_MANY));
    show((u8 *)" packets. Came in: "); show_number(get64(t + T_IN)); show((u8 *)" bytes in "); show_number(get64(t + T_IN_MANY));
    show((u8 *)" packets. "); show_number(many); show_line((u8 *)" rows.");
    if (get64(t + T_UNSENT)) {
        show_number(get64(t + T_UNSENT));
        show_line((u8 *)" packets weren't taken by the driver. They aren't counted.");
    }
    if (traffic_fits(t)) show_line((u8 *)"The rows and the driver agree, to the byte.");
    else show_line((u8 *)"THE ROWS AND THE DRIVER DON'T AGREE: something is wrong with this table.");
    give((u8 *)order); give(t_);
}
