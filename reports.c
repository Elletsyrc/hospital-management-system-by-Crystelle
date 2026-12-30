#include "lms.h"
Mod reps[]={
 {"Rpt: Totals",3,4,"SELECT COUNT(*) Titles,SUM(total) Copies,SUM(available) Available FROM books WHERE active=1"},
 {"Rpt: Top Books",3,4,"SELECT b.title Book,COUNT(*) Loans FROM loans l JOIN books b ON b.id=l.book_id GROUP BY b.id ORDER BY Loans DESC LIMIT 10"},
 {"Rpt: Top Members",3,4,"SELECT m.name Member,COUNT(*) Loans FROM loans l JOIN members m ON m.id=l.member_id GROUP BY m.id ORDER BY Loans DESC LIMIT 10"},
 {"Rpt: Overdue",3,4,"SELECT l.id ID,b.title Book,m.name Member,l.due Due,DATEDIFF(CURDATE(),l.due) DaysLate FROM loans l JOIN books b ON b.id=l.book_id JOIN members m ON m.id=l.member_id WHERE l.returned IS NULL AND l.due<CURDATE()"},
 {"Rpt: Monthly",3,4,"SELECT DATE_FORMAT(issued,'%Y-%m') Month,COUNT(*) Loans FROM loans GROUP BY Month ORDER BY Month DESC"},
 {"Rpt: Collections",3,4,"SELECT DATE_FORMAT(paid_at,'%Y-%m') Month,COUNT(*) Payments,SUM(amount) Collected FROM payments GROUP BY Month ORDER BY Month DESC"},
 {0}
};
void export_csv(HWND w, HWND list){
    FILE *f=fopen("report.csv","w"); char s[256]; int r,c,cols=Header_GetItemCount(ListView_GetHeader(list));
    if(!f){ MessageBox(w,"Cannot write report.csv (is it open?)","Export",0); return; }
    for(r=-1;r<ListView_GetItemCount(list);r++){
        for(c=0;c<cols;c++){
            char *p;
            if(r<0){ LVCOLUMN h={0}; h.mask=LVCF_TEXT; h.pszText=s; h.cchTextMax=256; ListView_GetColumn(list,c,&h); }
            else ListView_GetItemText(list,r,c,s,256);
            for(p=s;*p;p++) if(*p=='"') *p='\'';
            fprintf(f,"%s\"%s\"",c?",":"",s);
        }
        fputc('\n',f);
    }
    fclose(f); MessageBox(w,"Saved to report.csv","Export",0);
}
void backup(HWND w){
    const char *t[]={"users","members","categories","authors","publishers","books","loans","reservations","fines","payments","settings","audit"};
    FILE *f=fopen("lms_backup.sql","w"); Vals v={{0}}; int i; unsigned c;
    if(!f) return;
    fputs("USE lms_db;\nSET FOREIGN_KEY_CHECKS=0;\n",f);
    for(i=0;i<12;i++){
        char q[64], e[1024]; MYSQL_RES *r; MYSQL_ROW row;
        sprintf(q,"SELECT * FROM %s",t[i]); fprintf(f,"DELETE FROM %s;\n",t[i]);
        if(!(r=query(q,v,0))) continue;
        while((row=mysql_fetch_row(r))){
            fprintf(f,"INSERT INTO %s VALUES(",t[i]);
            for(c=0;c<mysql_num_fields(r);c++){
                if(c) fputc(',',f);
                if(!row[c]) fputs("NULL",f);
                else { mysql_real_escape_string(db,e,row[c],strlen(row[c])); fprintf(f,"'%s'",e); }
            }
            fputs(");\n",f);
        }
        mysql_free_result(r);
    }
    fputs("SET FOREIGN_KEY_CHECKS=1;\n",f); fclose(f);
    MessageBox(w,"Saved lms_backup.sql (restore with phpMyAdmin Import)","Backup",0);
}
