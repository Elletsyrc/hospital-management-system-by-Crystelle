#ifndef HMS_H
#define HMS_H
#include <windows.h>
#include <commctrl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#define MF 9
#define LEN 96
#define MR 3000
enum { USERS, PAT, MED, APPT, ADM, BILL, PAY, DEPT, STAFF, AUDIT, REPORTS, NMOD };
enum { ADMIN, HADMIN, DOCTOR, NURSE, RECEP, CASHIER, PATIENT, NROLE };
typedef struct { const char *title, *file, *prefix; int nf; const char *f[MF]; } Module;
extern Module mods[REPORTS];
extern char db[REPORTS][MR][MF][LEN];
extern int cnt[REPORTS], role;
extern char user[LEN], linkid[LEN];
extern const char *roles[NROLE];
/* data.c */
void load_all(void);
void reload(int m);
void reload_all(void);
int save_row(int m, int r, int is_new);
int delete_row(int m, const char *id);
void role_changed(HWND combo);
void save(int m);
int find(int m, int field, const char *value);
void next_id(int m, char *out);
void hash_pw(const char *user, const char *pw, char *out);
void audit(const char *action, const char *record, const char *previous);
void recompute_bills(void);
/* access.c */
int can(int m, char op);
int visible(int m, int r);
int login(const char *u, const char *p);
/* records.c */
void open_module(HWND w, int m);
void module_command(HWND w, int id);
void module_notify(LPARAM l);
/* reports.c */
void open_reports(HWND w);
void export_report(HWND w);
/* main.c */
HWND make(HWND w, const char *cls, const char *text, DWORD style, int x, int y, int cx, int cy, int id);
#endif
