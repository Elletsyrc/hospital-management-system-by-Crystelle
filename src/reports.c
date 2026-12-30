#include "hms.h"
static char text[4096];
static void add(const char *label, double v, int money) {
    size_t n = strlen(text);
    snprintf(text + n, sizeof text - n, money ? "  %-32s PHP %.2f\r\n" : "  %-32s %.0f\r\n", label, v);
}
static int count(int m, int field, const char *value) {
    int n = 0;
    for (int r = 0; r < cnt[m]; r++)
        if (visible(m, r) && (field < 0 || !strcmp(db[m][r][field], value))) n++;
    return n;
}
static void head(const char *s) {
    size_t n = strlen(text);
    snprintf(text + n, sizeof text - n, "\r\n%s\r\n", s);
}
/* Each section appears only if the role may read that module. */
static void build(void) {
    text[0] = 0;
    head("HOSPITAL REPORT AND ANALYTICS");
    if (can(PAT, 'R')) {
        head("PATIENTS");
        add("Total", count(PAT, -1, ""), 0);
        add("Female", count(PAT, 3, "Female"), 0);
        add("Male", count(PAT, 3, "Male"), 0);
    }
    if (can(MED, 'R')) { head("MEDICAL RECORDS"); add("Active", count(MED, 7, "Active"), 0); add("Archived", count(MED, 7, "Archived"), 0); }
    if (can(APPT, 'R')) {
        head("APPOINTMENTS");
        add("Scheduled", count(APPT, 6, "Scheduled"), 0);
        add("Completed", count(APPT, 6, "Completed"), 0);
        add("Cancelled", count(APPT, 6, "Cancelled"), 0);
    }
    if (can(ADM, 'R')) { head("ADMISSIONS"); add("Currently admitted", count(ADM, 6, "Admitted"), 0); add("Discharged", count(ADM, 6, "Discharged"), 0); }
    if (can(BILL, 'R')) {
        double total = 0, paid = 0;
        for (int r = 0; r < cnt[BILL]; r++) { total += atof(db[BILL][r][3]); paid += atof(db[BILL][r][4]); }
        head("FINANCE");
        add("Total billed", total, 1);
        add("Collected", paid, 1);
        add("Outstanding", total - paid, 1);
    }
    if (can(DEPT, 'R')) { head("HOSPITAL"); add("Departments", cnt[DEPT], 0); }
}
void open_reports(HWND w) {
    build();
    HWND box = make(w, "EDIT", text, WS_BORDER | WS_VSCROLL | ES_MULTILINE | ES_READONLY, 205, 75, 950, 540, 0);
    SendMessageA(box, WM_SETFONT, (WPARAM)GetStockObject(ANSI_FIXED_FONT), TRUE);
    make(w, "BUTTON", "Export to report.txt", BS_OWNERDRAW, 205, 625, 220, 34, 305);
}
void export_report(HWND w) {
    FILE *fp = fopen("report.txt", "wb");
    if (!fp) { MessageBoxA(w, "Export failed.", "HMS", MB_ICONERROR); return; }
    fputs(text, fp);
    fclose(fp);
    audit("Export report", "report.txt", "");
    MessageBoxA(w, "Report exported.", "HMS", MB_ICONINFORMATION);
}
