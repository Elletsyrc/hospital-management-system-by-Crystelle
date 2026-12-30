#include "hms.h"
const char *roles[NROLE] = {"Admin","HospitalAdmin","Doctor","Nurse","Receptionist","Cashier","Patient"};
int role;
char user[LEN], linkid[LEN];
/* Columns: Admin, HospAdmin, Doctor, Nurse, Receptionist, Cashier, Patient */
static const char *perm[NMOD][NROLE] = {
 {"CRUD","R","","","","",""},             /* Users */
 {"CRUD","CRUD","RU","RU","CRU","R","R"}, /* Patients */
 {"CRUD","R","CRUD","CRU","","","R"},     /* Medical */
 {"CRUD","CRUD","RU","R","CRUD","R","R"}, /* Appointments */
 {"CRUD","CRUD","R","RU","CRU","R",""},   /* Admissions */
 {"CRUD","CRUD","R","","R","CRU","R"},    /* Billing */
 {"CRUD","R","","","","CRU","R"},         /* Payments */
 {"CRUD","CRUD","R","R","R","R",""},      /* Departments */
 {"CRUD","CRUD","","","","",""},          /* Staff */
 {"R","","","","","",""},                 /* Audit: nobody may alter it */
 {"CRUD","R","R","R","R","R",""}          /* Reports */
};
int can(int m, char op) { return strchr(perm[m][role], op) != NULL; }

/* Row-level rules: patients see only their own; nurses only assigned patients' charts. */
int visible(int m, int r) {
    if (m < PAT || m > PAY) return 1;
    const char *pid = db[m][r][m == PAT ? 0 : 1];
    if (role == PATIENT) return !strcmp(pid, linkid);
    if (role == NURSE && (m == PAT || m == MED)) {
        int p = find(PAT, 0, pid);
        return p >= 0 && !strcmp(db[PAT][p][8], linkid);
    }
    return 1;
}
int login(const char *u, const char *p) {
    char h[LEN];
    reload(USERS);
    int r = find(USERS, 1, u);
    hash_pw(u, p, h);
    snprintf(user, LEN, "%s", u);
    if (r < 0 || strcmp(db[USERS][r][2], h) || strcmp(db[USERS][r][5], "Active")) {
        audit("Failed login", u, "");
        return 0;
    }
    for (role = 0; role < NROLE - 1 && strcmp(roles[role], db[USERS][r][3]); role++);
    if (strcmp(roles[role], db[USERS][r][3])) return 0;
    snprintf(linkid, LEN, "%s", db[USERS][r][4]);
    audit("Login", u, "");
    return 1;
}
