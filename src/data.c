#include "hms.h"
#include <mysql.h>
static void load(int m);
static MYSQL *con;
static const char *tables[REPORTS] = {"users","patients","medical_records","appointments","admissions",
    "billing","payments","departments","staff","audit_log"};
static const char *cols[REPORTS] = {
    "id,username,password,role,link,status",
    "id,name,birthdate,sex,contact,address,department,doctor,nurse",
    "id,patient_id,record_date,diagnosis,prescription,treatment,staff_notes,status",
    "id,patient_id,doctor,appt_date,appt_time,reason,status",
    "id,patient_id,room,bed,admitted,discharged,status",
    "id,patient_id,description,amount,paid,status",
    "id,patient_id,bill_id,amount,method,pay_date",
    "id,name,head,location",
    "id,name,position,department,contact,status",
    "id,log_time,username,action,record,previous_values"};
static int run(const char *sql) {
    if (!mysql_query(con, sql)) return 1;
    MessageBoxA(NULL, mysql_error(con), "Database error", MB_ICONERROR);
    return 0;
}
/* Settings come from db.cfg so the password is not compiled into the program. */
static void connect_db(void) {
    char host[LEN] = "127.0.0.1", usr[LEN] = "root", pw[LEN] = "", name[LEN] = "hospital_db", line[200];
    unsigned port = 3306;
    FILE *fp = fopen("db.cfg", "r");
    while (fp && fgets(line, sizeof line, fp)) {
        line[strcspn(line, "\r\n")] = 0;
        if (!strncmp(line, "host=", 5)) snprintf(host, LEN, "%s", line + 5);
        if (!strncmp(line, "user=", 5)) snprintf(usr, LEN, "%s", line + 5);
        if (!strncmp(line, "password=", 9)) snprintf(pw, LEN, "%s", line + 9);
        if (!strncmp(line, "database=", 9)) snprintf(name, LEN, "%s", line + 9);
        if (!strncmp(line, "port=", 5)) port = (unsigned)atoi(line + 5);
    }
    if (fp) fclose(fp);
    con = mysql_init(NULL);
    /* Local XAMPP has no SSL, so don't require it. */
    my_bool off = 0;
    if (con) {
        mysql_options(con, MYSQL_OPT_SSL_ENFORCE, &off);
        mysql_options(con, MYSQL_OPT_SSL_VERIFY_SERVER_CERT, &off);
    }
    if (!con || !mysql_real_connect(con, host, usr, pw, name, port, NULL, 0)) {
        MessageBoxA(NULL, con ? mysql_error(con) : "MySQL init failed", "Cannot connect (check db.cfg)", MB_ICONERROR);
        exit(1);
    }
    mysql_set_character_set(con, "utf8mb4");
}
int save_row(int m, int r, int is_new) {
    char sql[4096], esc[LEN * 2 + 1];
    int n = snprintf(sql, sizeof sql, "%s INTO %s (%s) VALUES (", is_new ? "INSERT" : "REPLACE", tables[m], cols[m]);
    for (int i = 0; i < mods[m].nf; i++) {
        mysql_real_escape_string(con, esc, db[m][r][i], (unsigned long)strlen(db[m][r][i]));
        n += snprintf(sql + n, sizeof sql - n, "%s'%s'", i ? "," : "", esc);
    }
    snprintf(sql + n, sizeof sql - n, ")");
    return run(sql);
}
int delete_row(int m, const char *id) {
    char sql[512], esc[LEN * 2 + 1];
    mysql_real_escape_string(con, esc, id, (unsigned long)strlen(id));
    snprintf(sql, sizeof sql, "DELETE FROM %s WHERE id='%s'", tables[m], esc);
    return run(sql);
}
void reload(int m) { cnt[m] = 0; load(m); }
void reload_all(void) { for (int m = 0; m < REPORTS; m++) reload(m); }
Module mods[REPORTS] = {
 {"User Accounts","users.txt","U",6,{"ID","Username","Password","Role:Admin|HospitalAdmin|Doctor|Nurse|Receptionist|Cashier|Patient","Link (Staff name/Patient ID)","Status:Active|Inactive"}},
 {"Patients","patients.txt","P",9,{"ID","Name","Birthdate","Sex:Female|Male","Contact","Address","Department","Doctor","Nurse"}},
 {"Medical Records","medical.txt","M",8,{"ID","Patient ID","Date","Diagnosis","Prescription","Treatment","Staff Notes","Status:Active|Corrected|Archived"}},
 {"Appointments","appointments.txt","A",7,{"ID","Patient ID","Doctor","Date","Time","Reason","Status:Scheduled|Completed|Cancelled"}},
 {"Admissions","admissions.txt","AD",7,{"ID","Patient ID","Room","Bed","Admitted","Discharged","Status:Admitted|Discharged"}},
 {"Billing","billing.txt","B",6,{"ID","Patient ID","Description","Amount","Paid","Status"}},
 {"Payments","payments.txt","PY",6,{"ID","Patient ID","Bill ID","Amount","Method:Cash|Card|GCash|Insurance","Date"}},
 {"Departments","departments.txt","D",4,{"ID","Name","Head","Location"}},
 {"Staff","staff.txt","S",6,{"ID","Name","Position","Department","Contact","Status:Active|Inactive"}},
 {"Audit Log","audit.txt","L",6,{"ID","Time","User","Action","Record","Previous values"}}
};
char db[REPORTS][MR][MF][LEN];
int cnt[REPORTS];

static void write_row(FILE *fp, int m, int r) {
    for (int i = 0; i < mods[m].nf; i++) fprintf(fp, "%s%c", db[m][r][i], i == mods[m].nf - 1 ? '\n' : '\t');
}
void save(int m) {
    for (int r = 0; r < cnt[m]; r++)
        if (!save_row(m, r, 0)) break;
}


static void load(int m) {
    char sql[512];
    const char *dir = m == AUDIT ? " DESC" : "";
    snprintf(sql, sizeof sql, "SELECT %s FROM %s ORDER BY CHAR_LENGTH(id)%s, id%s LIMIT %d",
             cols[m], tables[m], dir, dir, MR);
    if (!run(sql)) return;
    MYSQL_RES *res = mysql_store_result(con);
    if (!res) return;
    MYSQL_ROW row;
    while (cnt[m] < MR && (row = mysql_fetch_row(res))) {
        for (int i = 0; i < mods[m].nf; i++)
            snprintf(db[m][cnt[m]][i], LEN, "%s", row[i] ? row[i] : "");
        cnt[m]++;
    }
    mysql_free_result(res);
}






int find(int m, int field, const char *value) {
    for (int r = 0; r < cnt[m]; r++) if (!strcmp(db[m][r][field], value)) return r;
    return -1;
}
void next_id(int m, char *out) {
    int max = 0, skip = (int)strlen(mods[m].prefix);
    for (int r = 0; r < cnt[m]; r++) { int n = atoi(db[m][r][0] + skip); if (n > max) max = n; }
    snprintf(out, LEN, "%s%d", mods[m].prefix, max + 1);
}
/* Simple salted hash for coursework. Not secure enough for real patient data. */
void hash_pw(const char *u, const char *pw, char *out) {
    unsigned long long h = 14695981039346656037ULL;
    const char *parts[] = { u, ":hms:", pw };
    for (int i = 0; i < 3; i++)
        for (const char *p = parts[i]; *p; p++) h = (h ^ (unsigned char)*p) * 1099511628211ULL;
    snprintf(out, LEN, "%016llx", h);
}
void audit(const char *action, const char *record, const char *previous) {
    if (cnt[AUDIT] == MR) {
        /* reuse the last slot; the database keeps the full log */
        cnt[AUDIT]--;
    }
    int r = cnt[AUDIT];
    time_t t = time(NULL);
    next_id(AUDIT, db[AUDIT][r][0]);
    strftime(db[AUDIT][r][1], LEN, "%Y-%m-%d %H:%M", localtime(&t));
    snprintf(db[AUDIT][r][2], LEN, "%s", user);
    snprintf(db[AUDIT][r][3], LEN, "%s", action);
    snprintf(db[AUDIT][r][4], LEN, "%s", record);
    snprintf(db[AUDIT][r][5], LEN, "%s", previous);
    cnt[AUDIT]++;
    save_row(AUDIT, r, 1);
    /* stored in the audit_log table */
}
void recompute_bills(void) {
    for (int b = 0; b < cnt[BILL]; b++) {
        char before_paid[LEN], before_status[LEN];
        strcpy(before_paid, db[BILL][b][4]);
        strcpy(before_status, db[BILL][b][5]);
        double paid = 0, amount = atof(db[BILL][b][3]);
        for (int p = 0; p < cnt[PAY]; p++)
            if (!strcmp(db[PAY][p][2], db[BILL][b][0])) paid += atof(db[PAY][p][3]);
        snprintf(db[BILL][b][4], LEN, "%.2f", paid);
        strcpy(db[BILL][b][5], paid >= amount - 0.005 ? "Paid" : paid > 0 ? "Partial" : "Unpaid");
        if (strcmp(before_paid, db[BILL][b][4]) || strcmp(before_status, db[BILL][b][5])) save_row(BILL, b, 0);
    }
    /* only changed bills are written */
}
static void seed(int m, const char *row) {
    char *id = db[m][cnt[m]][0];
    next_id(m, id);
    for (int i = 1; i < mods[m].nf; i++) {
        size_t n = strcspn(row, ";");
        snprintf(db[m][cnt[m]][i], LEN, "%.*s", (int)n, row);
        row += n;
        if (*row) row++;
    }
    cnt[m]++;
}
void load_all(void) {
    connect_db();
    reload_all();
    if (cnt[USERS]) return;
    const char *u[][4] = {
        {"admin","admin123","Admin",""}, {"hadmin","hadmin123","HospitalAdmin",""},
        {"doctor","doctor123","Doctor","Dr. Santos"}, {"nurse","nurse123","Nurse","Nurse Reyes"},
        {"desk","desk123","Receptionist",""}, {"cashier","cashier123","Cashier",""},
        {"patient","patient123","Patient","P1"} };
    for (int i = 0; i < 7; i++) {
        char h[LEN], row[300];
        hash_pw(u[i][0], u[i][1], h);
        snprintf(row, sizeof row, "%s;%s;%s;%s;Active", u[i][0], h, u[i][2], u[i][3]);
        seed(USERS, row);
    }
    seed(PAT, "Juan Dela Cruz;1990-05-14;Male;09170000000;Daet;General Medicine;Dr. Santos;Nurse Reyes");
    seed(DEPT, "General Medicine;Dr. Santos;Building A");
    seed(STAFF, "Dr. Santos;Doctor;General Medicine;09180000000;Active");
    seed(STAFF, "Nurse Reyes;Nurse;General Medicine;09190000000;Active");
    for (int m = 0; m < AUDIT; m++) save(m);
}
