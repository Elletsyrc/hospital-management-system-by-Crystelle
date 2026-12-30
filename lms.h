#include <winsock2.h>
#include <windows.h>
#include <commctrl.h>
#include <mysql.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
typedef struct { const char *label; int lo, hi; const char *fields, *pre, *sql; } Act;
typedef struct { const char *name; int lo, hi; const char *view; Act a[7]; } Mod;
typedef char Vals[9][256];
extern Mod mods[], reps[];
extern MYSQL *db;
extern int uid, level, mid;
int db_open(void);
MYSQL_RES *query(const char *tpl, Vals v, int id);
long scalar(const char *tpl, Vals v, int id);
int run(const char *sql, Vals v, int id);
int login(Vals v);
int form(HWND owner, const char *title, const char *fields, Vals v);
void theme_button(DRAWITEMSTRUCT *d);
void backup(HWND w);
void export_csv(HWND w, HWND list);
