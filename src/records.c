#include "hms.h"
static int mod, sel = -1;
static HWND list, input[MF];

static int hidden(int i) {
    return (mod == USERS && i == 2) || (mod == MED && i == 6 && role == PATIENT);
}
static void label_of(int i, char *out) {
    snprintf(out, LEN, "%.*s", (int)strcspn(mods[mod].f[i], ":"), mods[mod].f[i]);
}
static void fill_links(void) {
    char r[LEN] = "";
    if (!input[4]) return;
    GetWindowTextA(input[3], r, LEN);
    SendMessageA(input[4], CB_RESETCONTENT, 0, 0);
    if (!strcmp(r, "Doctor") || !strcmp(r, "Nurse")) {
        for (int s = 0; s < cnt[STAFF]; s++)
            if (!strcmp(db[STAFF][s][2], r)) SendMessageA(input[4], CB_ADDSTRING, 0, (LPARAM)db[STAFF][s][1]);
    } else if (!strcmp(r, "Patient")) {
        for (int p = 0; p < cnt[PAT]; p++) SendMessageA(input[4], CB_ADDSTRING, 0, (LPARAM)db[PAT][p][0]);
    }
    EnableWindow(input[4], !strcmp(r, "Doctor") || !strcmp(r, "Nurse") || !strcmp(r, "Patient"));
}
void role_changed(HWND combo) {
    if (mod == USERS && combo == input[3]) fill_links();
}
static void refresh(void) {
    ListView_DeleteAllItems(list);
    int n = 0;
    for (int r = 0; r < cnt[mod]; r++) {
        if (!visible(mod, r)) continue;
        LVITEMA it = {0};
        it.mask = LVIF_TEXT | LVIF_PARAM; it.iItem = n; it.lParam = r; it.pszText = db[mod][r][0];
        SendMessageA(list, LVM_INSERTITEMA, 0, (LPARAM)&it);
        for (int i = 1, c = 1; i < mods[mod].nf; i++) {
            if (hidden(i)) continue;
            LVITEMA s = {0};
            s.iSubItem = c++; s.pszText = db[mod][r][i];
            SendMessageA(list, LVM_SETITEMTEXTA, n, (LPARAM)&s);
        }
        n++;
    }
}
static void fill(int r) {
    sel = r;
    for (int i = 0; i < mods[mod].nf; i++) {
        if (!input[i]) continue;
        const char *v = (r < 0 || (mod == USERS && i == 2)) ? "" : db[mod][r][i];
        if (strchr(mods[mod].f[i], ':'))
            SendMessageA(input[i], CB_SETCURSEL, r < 0 ? 0 : SendMessageA(input[i], CB_FINDSTRINGEXACT, -1, (LPARAM)v), 0);
        else SetWindowTextA(input[i], v);
        if (mod == USERS && i == 3) fill_links();
    }
}
void open_module(HWND w, int m) {
    mod = m; sel = -1;
    memset(input, 0, sizeof input);
    make(w, "STATIC", mods[m].title, 0, 205, 75, 400, 24, 0);
    int editable = can(m, 'C') || can(m, 'U');
    list = make(w, WC_LISTVIEWA, "", WS_BORDER | WS_TABSTOP | LVS_REPORT | LVS_SINGLESEL | LVS_SHOWSELALWAYS,
                205, 105, editable ? 660 : 950, 555, 200);
    ListView_SetExtendedListViewStyle(list, LVS_EX_FULLROWSELECT | LVS_EX_GRIDLINES);
    ListView_SetTextColor(list, RGB(60, 20, 90));
    for (int i = 0, c = 0; i < mods[m].nf; i++) {
        if (hidden(i)) continue;
        char name[LEN];
        label_of(i, name);
        LVCOLUMNA col = {0};
        col.mask = LVCF_TEXT | LVCF_WIDTH; col.cx = i ? 120 : 55; col.pszText = name;
        SendMessageA(list, LVM_INSERTCOLUMNA, c++, (LPARAM)&col);
    }
    int y = 75;
    for (int i = 1; editable && i < mods[m].nf; i++) {
        if (m == BILL && i >= 4) continue; /* computed from payments */
        char name[LEN];
        label_of(i, name);
        make(w, "STATIC", m == USERS && i == 2 ? "Password (blank = keep)" : name, 0, 885, y, 270, 18, 0);
        const char *opt = strchr(mods[m].f[i], ':');
        if (m == USERS && i == 4) {
            input[i] = make(w, "COMBOBOX", "", CBS_DROPDOWN | CBS_AUTOHSCROLL | WS_VSCROLL | WS_TABSTOP, 885, y + 19, 270, 240, 0);
        } else if (opt) {
            input[i] = make(w, "COMBOBOX", "", CBS_DROPDOWNLIST | WS_TABSTOP, 885, y + 19, 270, 200, 0);
            while (opt && *opt) {
                char item[LEN];
                opt++;
                snprintf(item, LEN, "%.*s", (int)strcspn(opt, "|"), opt);
                SendMessageA(input[i], CB_ADDSTRING, 0, (LPARAM)item);
                opt = strchr(opt, '|');
            }
        } else {
            input[i] = make(w, "EDIT", "", WS_BORDER | WS_TABSTOP | ES_AUTOHSCROLL |
                            (m == USERS && i == 2 ? ES_PASSWORD : 0), 885, y + 19, 270, 23, 0);
            SendMessageA(input[i], EM_LIMITTEXT, LEN - 1, 0);
        }
        y += 50;
    }
    y += 8;
    if (can(m, 'C')) make(w, "BUTTON", "Add New", BS_OWNERDRAW, 885, y, 130, 32, 301);
    if (can(m, 'U')) make(w, "BUTTON", "Update", BS_OWNERDRAW, 1025, y, 130, 32, 302);
    if (can(m, 'D')) make(w, "BUTTON", m == MED ? "Archive" : "Delete", BS_OWNERDRAW, 885, y + 40, 130, 32, 303);
    if (editable) make(w, "BUTTON", "Clear", BS_OWNERDRAW, 1025, y + 40, 130, 32, 304);
    fill(-1);
    refresh();
}
static const char *validate(char row[MF][LEN]) {
    if (mod != USERS && !row[1][0]) return "The first field is required.";
    if (mod >= MED && mod <= PAY && find(PAT, 0, row[1]) < 0) return "Patient ID not found.";
    if (mod == USERS) {
        int r = find(USERS, 1, row[1]);
        if (!row[1][0]) return "Username is required.";
        if (r >= 0 && r != sel) return "Username already exists.";
        if (sel >= 0 && strcmp(row[1], db[USERS][sel][1])) return "Usernames cannot be changed.";
        if (!strcmp(row[3], "Doctor") || !strcmp(row[3], "Nurse")) {
            int s = find(STAFF, 1, row[4]);
            if (s < 0 || strcmp(db[STAFF][s][2], row[3])) return "Choose a staff member whose position matches the role.";
        } else if (!strcmp(row[3], "Patient")) {
            if (find(PAT, 0, row[4]) < 0) return "Choose an existing Patient ID.";
        } else row[4][0] = 0;
    }
    for (int r = 0; r < cnt[mod]; r++) {
        if (r == sel) continue;
        if (mod == APPT && !strcmp(row[6], "Scheduled") && !strcmp(db[APPT][r][6], "Scheduled") &&
            !strcmp(row[2], db[APPT][r][2]) && !strcmp(row[3], db[APPT][r][3]) && !strcmp(row[4], db[APPT][r][4]))
            return "That doctor already has an appointment at this time.";
        if (mod == ADM && !strcmp(row[6], "Admitted") && !strcmp(db[ADM][r][6], "Admitted") &&
            !strcmp(row[2], db[ADM][r][2]) && !strcmp(row[3], db[ADM][r][3]))
            return "That bed is occupied.";
    }
    if (mod == BILL && atof(row[3]) <= 0) return "Amount must be greater than zero.";
    if (mod == PAY) {
        int b = find(BILL, 0, row[2]);
        if (b < 0 || strcmp(db[BILL][b][1], row[1])) return "Bill ID does not belong to this patient.";
        double left = atof(db[BILL][b][3]) - atof(db[BILL][b][4]);
        if (sel >= 0 && !strcmp(db[PAY][sel][2], row[2])) left += atof(db[PAY][sel][3]);
        if (atof(row[3]) <= 0 || atof(row[3]) > left + 0.005) return "Payment must be above zero and within the balance.";
    }
    return NULL;
}
static void previous_of(int r, char *out) {
    out[0] = 0;
    for (int i = 1; i < mods[mod].nf; i++) {
        size_t n = strlen(out);
        if (!(mod == USERS && i == 2)) snprintf(out + n, LEN - n, "%s|", db[mod][r][i]);
    }
}
static void commit(HWND w, const char *action, const char *id, const char *prev) {
    int ok = !strcmp(action, "Delete") ? delete_row(mod, id) : save_row(mod, sel, !strcmp(action, "Create"));
    if (!ok) { reload(mod); fill(-1); refresh(); return; }
    if (mod == PAY || mod == BILL) recompute_bills();
    audit(action, id, prev);
    fill(-1);
    refresh();
    MessageBoxA(w, "Saved.", "HMS", MB_ICONINFORMATION);
}
void module_command(HWND w, int id) {
    char row[MF][LEN] = {{0}}, prev[LEN] = "", rec[LEN];
    if (id == 304) { fill(-1); return; }
    char op = id == 301 ? 'C' : id == 302 ? 'U' : 'D';
    if (!can(mod, op)) return;
    if (op == 'C') sel = -1;
    else if (sel < 0) { MessageBoxA(w, "Select a record first.", "HMS", MB_ICONWARNING); return; }
    if (sel >= 0) { snprintf(rec, LEN, "%s", db[mod][sel][0]); previous_of(sel, prev); }

    if (op == 'D') {
        if (mod == USERS && !strcmp(db[USERS][sel][1], user)) { MessageBoxA(w, "You cannot delete yourself.", "HMS", MB_ICONWARNING); return; }
        if (mod == PAT) for (int m = MED; m <= PAY; m++)
            if (find(m, 1, rec) >= 0) { MessageBoxA(w, "Patient has linked records and cannot be deleted.", "HMS", MB_ICONWARNING); return; }
        if (mod == BILL && find(PAY, 2, rec) >= 0) { MessageBoxA(w, "Bill has payments and cannot be deleted.", "HMS", MB_ICONWARNING); return; }
        if (MessageBoxA(w, mod == MED ? "Archive this record?" : "Delete this record?", "Confirm", MB_YESNO | MB_ICONQUESTION) != IDYES) return;
        if (mod == MED) strcpy(db[MED][sel][7], "Archived");
        else {
            memmove(db[mod][sel], db[mod][sel + 1], (cnt[mod] - sel - 1) * sizeof db[mod][0]);
            cnt[mod]--;
        }
        commit(w, mod == MED ? "Archive" : "Delete", rec, prev);
        return;
    }
    if (op == 'C' && cnt[mod] == MR) { MessageBoxA(w, "Storage is full.", "HMS", MB_ICONWARNING); return; }
    if (sel >= 0) memcpy(row, db[mod][sel], sizeof row);
    for (int i = 1; i < mods[mod].nf; i++) {
        if (!input[i]) continue;
        GetWindowTextA(input[i], row[i], LEN);
        for (char *p = row[i]; *p; p++) if (*p == '\t' || *p == '\r' || *p == '\n') *p = ' ';
    }
    const char *err = validate(row);
    if (mod == USERS && !err) {
        char pw[LEN];
        snprintf(pw, LEN, "%s", row[2]);
        if (pw[0]) hash_pw(row[1], pw, row[2]);
        else if (sel >= 0) strcpy(row[2], db[USERS][sel][2]);
        else err = "Password is required.";
    }
    if (!err && role == NURSE && mod == MED) {
        int p = find(PAT, 0, row[1]);
        if (strcmp(db[PAT][p][8], linkid)) err = "That patient is not assigned to you.";
    }
    if (!err && role == NURSE && mod == PAT && strcmp(row[8], linkid)) err = "You cannot reassign the nurse.";
    if (err) { MessageBoxA(w, err, "Check input", MB_ICONWARNING); return; }
    if (op == 'C') { next_id(mod, row[0]); sel = cnt[mod]++; }
    memcpy(db[mod][sel], row, sizeof row);
    snprintf(rec, LEN, "%s", row[0]);
    commit(w, op == 'C' ? "Create" : "Update", rec, prev);
}
void module_notify(LPARAM l) {
    NMLISTVIEW *n = (NMLISTVIEW *)l;
    if (n->hdr.idFrom == 200 && n->hdr.code == LVN_ITEMCHANGED && (n->uNewState & LVIS_SELECTED))
        fill((int)n->lParam);
}
