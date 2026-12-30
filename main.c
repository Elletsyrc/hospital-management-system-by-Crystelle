#include "lms.h"
#define RED RGB(198,40,40)
#define CYAN RGB(0,188,212)
#define PALE RGB(224,247,250)
static HWND win, list, search, btns[7];
static Mod *cur, *menu[32];
static int state, done, accepted;
static HFONT font;

static HWND make(HWND p,const char *cls,const char *text,DWORD st,int x,int y,int w,int h,int id){
    HWND c=CreateWindowEx(0,cls,text,WS_CHILD|WS_VISIBLE|st,x,y,w,h,p,(HMENU)(INT_PTR)id,0,0);
    SendMessage(c,WM_SETFONT,(WPARAM)font,1); return c;
}
void theme_button(DRAWITEMSTRUCT *d){
    char s[64]; int side=(d->CtlID>=100 && d->CtlID<200);
    HBRUSH b=CreateSolidBrush((d->itemState&ODS_SELECTED)?RGB(120,20,20):side?CYAN:RED);
    FillRect(d->hDC,&d->rcItem,b); DeleteObject(b);
    GetWindowText(d->hwndItem,s,64); SetBkMode(d->hDC,TRANSPARENT);
    SetTextColor(d->hDC,side?RGB(0,40,50):RGB(255,255,255));
    DrawText(d->hDC,s,-1,&d->rcItem,DT_CENTER|DT_VCENTER|DT_SINGLELINE);
}
static LRESULT CALLBACK FormProc(HWND h,UINT m,WPARAM w,LPARAM l){
    if(m==WM_COMMAND && (LOWORD(w)==IDOK||LOWORD(w)==IDCANCEL)){ accepted=LOWORD(w)==IDOK; done=1; return 0; }
    if(m==WM_CLOSE){ accepted=0; done=1; return 0; }
    if(m==WM_DRAWITEM){ theme_button((DRAWITEMSTRUCT*)l); return 1; }
    if(m==WM_CTLCOLORSTATIC){ SetBkColor((HDC)w,RGB(255,255,255)); SetTextColor((HDC)w,RED); return (LRESULT)GetStockObject(WHITE_BRUSH); }
    return DefWindowProc(h,m,w,l);
}
int form(HWND owner,const char *title,const char *fields,Vals v){
    char copy[256],*p; HWND f,e[9]; int combo[9]={0},n=0,i,y=15; MSG msg;
    f=CreateWindowEx(WS_EX_DLGMODALFRAME,"LmsForm",title,WS_CAPTION|WS_SYSMENU,(GetSystemMetrics(SM_CXSCREEN)-380)/2,80,380,620,owner,0,0,0);
    snprintf(copy,sizeof copy,"%s",fields);
    for(p=strtok(copy,"|");p&&n<9;p=strtok(NULL,"|"),n++,y+=54){
        make(f,"STATIC",p,0,20,y,320,18,0);
        if(!strcmp(p,"Role")){
            const char *roles[]={"Library Member / Student","Library Assistant","Librarian","Administrator / IT"}; int k;
            e[n]=make(f,"COMBOBOX","",CBS_DROPDOWNLIST|WS_TABSTOP,20,y+20,325,140,0); combo[n]=1;
            for(k=0;k<4;k++) SendMessage(e[n],CB_ADDSTRING,0,(LPARAM)roles[k]);
            SendMessage(e[n],CB_SETCURSEL,v[n][0]?atoi(v[n])-1:0,0); continue;
        }
        combo[n]=0;
        e[n]=make(f,"EDIT",v[n],WS_BORDER|WS_TABSTOP|ES_AUTOHSCROLL|(strncmp(p,"Password",8)?0:ES_PASSWORD),20,y+20,325,24,0);
        SendMessage(e[n],EM_LIMITTEXT,200,0);
    }
    make(f,"BUTTON","OK",BS_OWNERDRAW|WS_TABSTOP,135,y+8,100,30,IDOK);
    make(f,"BUTTON","Cancel",BS_OWNERDRAW|WS_TABSTOP,245,y+8,100,30,IDCANCEL);
    SetWindowPos(f,0,0,0,380,y+90,SWP_NOMOVE|SWP_NOZORDER);
    if(owner) EnableWindow(owner,0);
    ShowWindow(f,SW_SHOW); SetFocus(e[0]); done=accepted=0;
    while(!done && GetMessage(&msg,0,0,0)>0)
        if(!IsDialogMessage(f,&msg)){ TranslateMessage(&msg); DispatchMessage(&msg); }
    for(i=0;i<n;i++){
        if(combo[i]) sprintf(v[i],"%d",(int)SendMessage(e[i],CB_GETCURSEL,0,0)+1);
        else GetWindowText(e[i],v[i],256);
    }
    if(owner) EnableWindow(owner,1);
    DestroyWindow(f);
    if(accepted) for(i=0;i<n;i++) if(!v[i][0]){ MessageBox(owner,"All fields are required.",title,MB_ICONWARNING); return 0; }
    return accepted;
}
static int choice;
static void card(HDC dc,int x,int y,int w,const char *head,const char *text){
    RECT r={x,y,x+w,y+130},t={x+15,y+20,x+w-15,y+120}; HBRUSH b=CreateSolidBrush(PALE);
    FillRect(dc,&r,b); DeleteObject(b); r.bottom=y+6; b=CreateSolidBrush(CYAN); FillRect(dc,&r,b); DeleteObject(b);
    SetTextColor(dc,RED); DrawText(dc,head,-1,&t,DT_CENTER); t.top+=35; SetTextColor(dc,RGB(40,40,40)); DrawText(dc,text,-1,&t,DT_CENTER|DT_WORDBREAK);
}
static LRESULT CALLBACK LandProc(HWND h,UINT m,WPARAM w,LPARAM l){
    RECT c; int i; GetClientRect(h,&c);
    if(m==WM_COMMAND){ choice=LOWORD(w); return 0; }
    if(m==WM_CLOSE){ choice=403; return 0; }
    if(m==WM_DRAWITEM){ theme_button((DRAWITEMSTRUCT*)l); return 1; }
    if(m==WM_SIZE){ for(i=0;i<3;i++) MoveWindow(GetDlgItem(h,401+i),c.right/2-310+i*215,c.bottom*2/5+180,190,48,1); InvalidateRect(h,0,1); return 0; }
    if(m==WM_PAINT){
        PAINTSTRUCT p; HDC dc=BeginPaint(h,&p); RECT r={0,0,c.right,c.bottom*2/5},t; HBRUSH b=CreateSolidBrush(RED); int cw=(c.right-160)/3;
        HFONT big=CreateFont(46,0,0,0,FW_BOLD,0,0,0,0,0,0,CLEARTYPE_QUALITY,0,"Segoe UI"),mid_f=CreateFont(20,0,0,0,FW_SEMIBOLD,0,0,0,0,0,0,CLEARTYPE_QUALITY,0,"Segoe UI"),old;
        FillRect(dc,&r,b); DeleteObject(b); SetBkMode(dc,TRANSPARENT); SetTextColor(dc,RGB(255,255,255));
        old=SelectObject(dc,big); t=r; t.top=r.bottom/2-60; DrawText(dc,"LIBRARY MANAGEMENT SYSTEM",-1,&t,DT_CENTER);
        SelectObject(dc,mid_f); t.top+=80; DrawText(dc,"Knowledge, organized. Service, simplified.",-1,&t,DT_CENTER);
        card(dc,40,r.bottom+25,cw,"Catalog","Search books and check availability in real time.");
        card(dc,80+cw,r.bottom+25,cw,"Circulation","Borrowing, returns, reservations and fines in one place.");
        card(dc,120+cw*2,r.bottom+25,cw,"Insights","Reports, audit logs and role-based security.");
        SelectObject(dc,old); DeleteObject(big); DeleteObject(mid_f); EndPaint(h,&p); return 0;
    }
    return DefWindowProc(h,m,w,l);
}
static int landing(void){
    MSG msg; const char *t[]={"Sign In","Create Account","Exit"}; int i;
    HWND h=CreateWindow("LmsLand","Library Management System",WS_OVERLAPPEDWINDOW|WS_CLIPCHILDREN,0,0,1100,720,0,0,0,0);
    for(i=0;i<3;i++) make(h,"BUTTON",t[i],BS_OWNERDRAW,0,0,10,10,401+i);
    choice=0; ShowWindow(h,SW_SHOWMAXIMIZED); SendMessage(h,WM_SIZE,0,0);
    while(!choice && GetMessage(&msg,0,0,0)>0){ TranslateMessage(&msg); DispatchMessage(&msg); }
    DestroyWindow(h); return choice;
}
static void signup(void){
    Vals v={{0}};
    if(!form(0,"Create Account","Username|Password|Full name|Email|Role",v)) return;
    if(strlen(v[1])<6){ MessageBox(0,"Password needs at least 6 characters.","Create Account",MB_ICONWARNING); return; }
    if(run("INSERT INTO users(username,salt,pass,name,email,level,active) VALUES({1},UUID(),{2},{3},{4},{5},2);UPDATE users SET pass=SHA2(CONCAT(salt,pass),256) WHERE id=LAST_INSERT_ID()",v,0))
        MessageBox(0,"Account submitted. Please wait for Admin/IT approval.","Create Account",MB_ICONINFORMATION);
}
static int allowed(int lo,int hi){ return level>=lo && level<=hi; }
static void refresh(void){
    Vals v={{0}}; MYSQL_RES *r; MYSQL_ROW row; MYSQL_FIELD *f; unsigned i,n; int y=0; char key[100],t[512];
    SendMessage(list,WM_SETREDRAW,0,0); ListView_DeleteAllItems(list); while(ListView_DeleteColumn(list,0));
    GetWindowText(search,key,100); CharLower(key);
    if(!(r=query(cur->view,v,0))){ SendMessage(list,WM_SETREDRAW,1,0); return; }
    n=mysql_num_fields(r); f=mysql_fetch_fields(r);
    for(i=0;i<n;i++){ LVCOLUMN c={0}; c.mask=LVCF_TEXT|LVCF_WIDTH; c.pszText=f[i].name; c.cx=i||n<4?130:50; ListView_InsertColumn(list,i,&c); }
    while((row=mysql_fetch_row(r))){
        int hit=!key[0];
        for(i=0;i<n&&!hit;i++){ snprintf(t,512,"%s",row[i]?row[i]:""); CharLower(t); hit=strstr(t,key)!=NULL; }
        if(!hit) continue;
        { LVITEM it={0}; it.mask=LVIF_TEXT; it.iItem=y; it.pszText=row[0]?row[0]:""; ListView_InsertItem(list,&it); }
        for(i=1;i<n;i++) ListView_SetItemText(list,y,i,row[i]?row[i]:"");
        y++;
    }
    mysql_free_result(r); SendMessage(list,WM_SETREDRAW,1,0); InvalidateRect(list,0,1);
}
static void open_mod(Mod *m){
    int i,x=190; cur=m;
    for(i=0;i<7;i++){ if(btns[i]) DestroyWindow(btns[i]); btns[i]=0; }
    for(i=0;i<7 && m->a[i].label;i++) if(allowed(m->a[i].lo,m->a[i].hi)){
        btns[i]=make(win,"BUTTON",m->a[i].label,BS_OWNERDRAW,x,100,120,30,200+i); x+=128;
    }
    SetWindowText(search,""); refresh(); InvalidateRect(win,0,1);
}
static void action(Act *a){
    Vals v={{0}}; char s[32]; int id=0,row=ListView_GetNextItem(list,-1,LVNI_SELECTED);
    if(!scalar("SELECT active FROM users WHERE id={u}",v,0)){ state=1; return; }
    if(!strcmp(a->sql,"BACKUP")){ backup(win); return; }
    if(strstr(a->sql,"{i}")){
        if(row<0){ MessageBox(win,"Select a row first.",a->label,0); return; }
        ListView_GetItemText(list,row,0,s,32); id=atoi(s);
    }
    if(a->pre){
        MYSQL_RES *r=query(a->pre,v,id); MYSQL_ROW w; unsigned i;
        if(r){ if((w=mysql_fetch_row(r))) for(i=0;i<mysql_num_fields(r);i++) snprintf(v[i],256,"%s",w[i]?w[i]:""); mysql_free_result(r); }
    }
    if(a->fields){ if(!form(win,a->label,a->fields,v)) return; }
    else if(MessageBox(win,"Continue?",a->label,MB_YESNO)!=IDYES) return;
    if(run(a->sql,v,id)){
        snprintf(v[0],256,"%s: %s #%d",cur->name,a->label,id);
        run("INSERT INTO audit(user_id,action,at) VALUES({u},{1},NOW())",v,0);
        refresh();
    }
}
static LRESULT CALLBACK MainProc(HWND h,UINT m,WPARAM w,LPARAM l){
    int id=LOWORD(w);
    switch(m){
    case WM_COMMAND:
        if(id==99) state=1;
        else if(id>=100 && id<132) open_mod(menu[id-100]);
        else if(id>=200 && id<207) action(&cur->a[id-200]);
        else if(id==300 && HIWORD(w)==EN_CHANGE && cur) refresh();
        else if(id==301) export_csv(h,list);
        return 0;
    case WM_DRAWITEM: theme_button((DRAWITEMSTRUCT*)l); return 1;
    case WM_SIZE:
        if(list) MoveWindow(list,190,140,LOWORD(l)-206,HIWORD(l)-155,1);
        InvalidateRect(h,0,1); return 0;
    case WM_GETMINMAXINFO: ((MINMAXINFO*)l)->ptMinTrackSize.x=1120; ((MINMAXINFO*)l)->ptMinTrackSize.y=720; return 0;
    case WM_NOTIFY: {
        NMLVCUSTOMDRAW *d=(NMLVCUSTOMDRAW*)l;
        if(d->nmcd.hdr.code!=(UINT)NM_CUSTOMDRAW) break;
        if(d->nmcd.dwDrawStage==CDDS_PREPAINT) return CDRF_NOTIFYITEMDRAW;
        if(d->nmcd.dwItemSpec&1) d->clrTextBk=PALE;
        return CDRF_DODEFAULT; }
    case WM_PAINT: {
        PAINTSTRUCT p; HDC dc=BeginPaint(h,&p); RECT r; HBRUSH b=CreateSolidBrush(RED); GetClientRect(h,&r); r.bottom=56;
        FillRect(dc,&r,b); DeleteObject(b);
        SetBkMode(dc,TRANSPARENT); SetTextColor(dc,RGB(255,255,255)); TextOut(dc,20,20,"LIBRARY MANAGEMENT SYSTEM",25);
        SetTextColor(dc,RED); if(cur) TextOut(dc,190,70,cur->name,strlen(cur->name));
        TextOut(dc,730,70,"Search:",7); EndPaint(h,&p); return 0; }
    case WM_TIMER: {
        LASTINPUTINFO li={sizeof li,0}; GetLastInputInfo(&li);
        if(GetTickCount()-li.dwTime>600000) state=1;
        return 0; }
    case WM_CLOSE: state=2; return 0;
    }
    return DefWindowProc(h,m,w,l);
}
int WINAPI WinMain(HINSTANCE hi,HINSTANCE prev,LPSTR cmd,int show){
    WNDCLASS wc={0}; MSG msg; Mod *sets[2]={mods,reps};
    InitCommonControls(); font=(HFONT)GetStockObject(DEFAULT_GUI_FONT);
    wc.hInstance=hi; wc.hbrBackground=(HBRUSH)GetStockObject(WHITE_BRUSH); wc.hCursor=LoadCursor(0,IDC_ARROW);
    wc.lpfnWndProc=MainProc; wc.lpszClassName="LmsMain"; RegisterClass(&wc);
    wc.lpfnWndProc=FormProc; wc.lpszClassName="LmsForm"; RegisterClass(&wc);
    wc.lpfnWndProc=LandProc; wc.lpszClassName="LmsLand"; RegisterClass(&wc);
    if(!db_open()) return 1;
    for(;;){
        Vals v={{0}}; int s,n=0; Mod *m;
        s=landing();
        if(s==403) break;
        if(s==402){ signup(); continue; }
        if(!form(0,"Library Login","Username|Password",v)) continue;
        if(!login(v)){ MessageBox(0,scalar("SELECT COUNT(*) FROM users WHERE username={1} AND active=2 AND pass=SHA2(CONCAT(salt,{2}),256)",v,0)?"Your account is still awaiting Admin/IT approval.":"Invalid login or inactive account.","Login",MB_ICONWARNING); continue; }
        state=0; cur=0; list=0; memset(btns,0,sizeof btns);
        win=CreateWindow("LmsMain","Library Management System",WS_OVERLAPPEDWINDOW|WS_CLIPCHILDREN,0,0,1100,720,0,0,hi,0);
        search=make(win,"EDIT","",WS_BORDER,780,66,180,24,300);
        make(win,"BUTTON","Export CSV",BS_OWNERDRAW,970,64,100,28,301);
        list=make(win,WC_LISTVIEW,"",WS_BORDER|LVS_REPORT|LVS_SINGLESEL|LVS_SHOWSELALWAYS,190,140,884,525,302);
        ListView_SetExtendedListViewStyle(list,LVS_EX_FULLROWSELECT|LVS_EX_GRIDLINES);
        for(s=0;s<2;s++) for(m=sets[s];m->name;m++) if(allowed(m->lo,m->hi)){
            menu[n]=m; make(win,"BUTTON",m->name,BS_OWNERDRAW,10,66+n*32,165,29,100+n); n++;
        }
        make(win,"BUTTON","Logout",BS_OWNERDRAW,10,66+n*32,165,29,99);
        open_mod(menu[0]); ShowWindow(win,SW_SHOWMAXIMIZED); SetTimer(win,1,30000,0);
        if(level==1 && scalar("SELECT COUNT(*) FROM reservations r JOIN books b ON b.id=r.book_id WHERE r.member_id={m} AND r.status='APPROVED' AND b.available>0",v,0))
            MessageBox(win,"A reserved book is ready for pickup. See My Requests.","Notice",0);
        while(!state && GetMessage(&msg,0,0,0)>0){ TranslateMessage(&msg); DispatchMessage(&msg); }
        DestroyWindow(win);
        if(state==2) break;
    }
    mysql_close(db); return 0;
}
