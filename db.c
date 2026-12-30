#include "lms.h"
MYSQL *db; int uid, level, mid;
static void fail(void){ MessageBox(0, mysql_error(db), "Database error", MB_ICONERROR); }
/* {1}-{9}: escaped+quoted input, {i}: row id, {u}: user id, {m}: member id */
static void expand(const char *t, char *o, Vals v, int id){
    while(*t){
        if(t[0]=='{' && t[1] && t[2]=='}'){
            char c=t[1]; t+=3;
            if(c>='1'&&c<='9'){ *o++='\''; o+=mysql_real_escape_string(db,o,v[c-'1'],strlen(v[c-'1'])); *o++='\''; }
            else o+=sprintf(o,"%d", c=='i'?id: c=='u'?uid: mid);
        } else *o++=*t++;
    }
    *o=0;
}
MYSQL_RES *query(const char *tpl, Vals v, int id){
    static char s[8192]; expand(tpl,s,v,id);
    if(mysql_query(db,s)){ fail(); return NULL; }
    return mysql_store_result(db);
}
long scalar(const char *tpl, Vals v, int id){
    MYSQL_RES *r=query(tpl,v,id); long n=0; MYSQL_ROW w;
    if(r){ if((w=mysql_fetch_row(r)) && w[0]) n=atol(w[0]); mysql_free_result(r); }
    return n;
}
/* ';' separated statements in one transaction; the first must match a row */
int run(const char *sql, Vals v, int id){
    char copy[4096], s[8192], *p; int first=1;
    snprintf(copy,sizeof copy,"%s",sql);
    mysql_query(db,"START TRANSACTION");
    for(p=strtok(copy,";"); p; p=strtok(NULL,";"), first=0){
        expand(p,s,v,id);
        if(mysql_query(db,s)){ fail(); goto undo; }
        if(first && mysql_affected_rows(db)==0){
            MessageBox(0,"Nothing changed. Check the IDs, availability, loan limit or record status.","Not allowed",MB_ICONWARNING);
            goto undo;
        }
    }
    mysql_query(db,"COMMIT"); return 1;
undo:
    mysql_query(db,"ROLLBACK"); return 0;
}
#define ID "id INT AUTO_INCREMENT PRIMARY KEY,"
#define ACT "active INT NOT NULL DEFAULT 1"
static const char *schema[]={
 "CREATE DATABASE IF NOT EXISTS lms_db", "USE lms_db",
 "CREATE TABLE IF NOT EXISTS users(" ID "username VARCHAR(50) UNIQUE,salt CHAR(36),pass VARCHAR(255),name VARCHAR(100),email VARCHAR(100),level INT CHECK(level BETWEEN 1 AND 4)," ACT ")",
 "CREATE TABLE IF NOT EXISTS members(" ID "user_id INT,name VARCHAR(100),email VARCHAR(100),phone VARCHAR(30)," ACT ")",
 "CREATE TABLE IF NOT EXISTS categories(" ID "name VARCHAR(100) UNIQUE)",
 "CREATE TABLE IF NOT EXISTS authors(" ID "name VARCHAR(100))",
 "CREATE TABLE IF NOT EXISTS publishers(" ID "name VARCHAR(100))",
 "CREATE TABLE IF NOT EXISTS books(" ID "isbn VARCHAR(20) UNIQUE,title VARCHAR(200),author_id INT,category_id INT,publisher_id INT,total INT,available INT,cond VARCHAR(30)," ACT ","
   "FOREIGN KEY(author_id) REFERENCES authors(id),FOREIGN KEY(category_id) REFERENCES categories(id),FOREIGN KEY(publisher_id) REFERENCES publishers(id))",
 "CREATE TABLE IF NOT EXISTS loans(" ID "book_id INT,member_id INT,issued DATE,due DATE,returned DATE)",
 "CREATE TABLE IF NOT EXISTS reservations(" ID "book_id INT,member_id INT,created DATETIME,status VARCHAR(12) DEFAULT 'PENDING')",
 "CREATE TABLE IF NOT EXISTS fines(" ID "loan_id INT,member_id INT,reason VARCHAR(100),amount DECIMAL(10,2),paid DECIMAL(10,2) DEFAULT 0,waived INT DEFAULT 0)",
 "CREATE TABLE IF NOT EXISTS payments(" ID "fine_id INT,amount DECIMAL(10,2),paid_at DATETIME,user_id INT)",
 "CREATE TABLE IF NOT EXISTS settings(" ID "name VARCHAR(30) UNIQUE,value INT)",
 "CREATE TABLE IF NOT EXISTS audit(" ID "user_id INT,action VARCHAR(100),at DATETIME)",
 "INSERT IGNORE INTO settings(name,value) VALUES('loan_days',14),('fine_per_day',5),('max_loans',3)",
 "INSERT INTO users(username,salt,pass,name,level) SELECT 'admin','s',SHA2('sadmin123',256),'Administrator',4 FROM DUAL WHERE NOT EXISTS(SELECT 1 FROM users)"
};
int db_open(void){
    const char *pw=getenv("LMS_DB_PASS"); size_t i;
    db=mysql_init(NULL);
    { my_bool off=0; mysql_options(db,MYSQL_OPT_SSL_ENFORCE,&off); mysql_options(db,MYSQL_OPT_SSL_VERIFY_SERVER_CERT,&off); }
    if(!mysql_real_connect(db,"127.0.0.1","root",pw?pw:"",NULL,3306,NULL,CLIENT_FOUND_ROWS)){ fail(); return 0; }
    for(i=0;i<sizeof schema/sizeof *schema;i++) if(mysql_query(db,schema[i])){ fail(); return 0; }
    return 1;
}
int login(Vals v){
    MYSQL_RES *r=query("SELECT id,level,IFNULL((SELECT id FROM members WHERE user_id=users.id AND active=1 LIMIT 1),0) FROM users WHERE username={1} AND active=1 AND pass=SHA2(CONCAT(salt,{2}),256)",v,0);
    MYSQL_ROW w; int ok=0;
    if(r && (w=mysql_fetch_row(r))){ uid=atoi(w[0]); level=atoi(w[1]); mid=atoi(w[2]); ok=1; }
    if(r) mysql_free_result(r);
    if(ok) run("INSERT INTO audit(user_id,action,at) VALUES({u},'Login',NOW())",v,0);
    return ok;
}
