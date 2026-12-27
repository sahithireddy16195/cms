#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <time.h>
#include <errno.h>

/* Linked-list records: A admin, S student, E employee, P payment,
   M marks, W salary. Each record has a stable, documented field layout. */
#define FIELDS 14
#define WIDTH 128
typedef struct Record { char type; char f[FIELDS][WIDTH]; struct Record *next; } Record;
static Record *head, *tail;
static char db[512] = "college.db";
static void die(const char *s) { fprintf(stderr,"%s\n",s); exit(1); }
static void copy(char *d,const char *s) { size_t n=strlen(s); if(n>=WIDTH) die("Field too long."); memmove(d,s,n+1); }
static void input(const char *prompt,char *out) {
    char line[512]; size_t n; int c;
    for (;;) {
        printf("%s",prompt); fflush(stdout);
        if (!fgets(line,sizeof line,stdin)) { puts("\nInput ended."); exit(0); }
        n=strcspn(line,"\r\n");
        if (!strchr(line,'\n') && !feof(stdin)) { while((c=getchar())!='\n' && c!=EOF) {} puts("Input too long."); continue; }
        line[n]=0;
        if (!n || n>=WIDTH || strchr(line,'|')) { puts("Enter 1-127 characters, without |."); continue; }
        copy(out,line); return;
    }
}
static long number(const char *prompt,long lo,long hi) {
    char s[WIDTH],*end; long v;
    for (;;) { input(prompt,s); errno=0; v=strtol(s,&end,10);
        if(!errno && end!=s && !*end && v>=lo && v<=hi) return v;
        printf("Enter an integer from %ld to %ld.\n",lo,hi);
    }
}
static void numfield(char *out,long n) { snprintf(out,WIDTH,"%ld",n); }
static long val(Record *r,int i) { return strtol(r->f[i],NULL,10); }
static Record *find(char t,const char *id) { Record *r; for(r=head;r;r=r->next) if(r->type==t && !strcmp(r->f[0],id)) return r; return NULL; }
static Record *append(char t) { Record *r=calloc(1,sizeof *r); if(!r) die("Out of memory."); r->type=t; if(tail) tail->next=r; else head=r; tail=r; return r; }
static void save(void) {
    char tmp[540],bak[540]; FILE *f; Record *r; int i,ok=1;
    snprintf(tmp,sizeof tmp,"%s.tmp",db); snprintf(bak,sizeof bak,"%s.bak",db);
    f=fopen(tmp,"w"); if(!f) die("Cannot save database temporary file.");
    if(fputs("COLLEGE1\n",f)<0) ok=0;
    for(r=head;r;r=r->next) { if(fprintf(f,"%c",r->type)<0) ok=0; for(i=0;i<FIELDS;i++) if(fprintf(f,"|%s",r->f[i])<0) ok=0; if(fputc('\n',f)==EOF) ok=0; }
    if(fclose(f)!=0) ok=0;
    if(!ok) die("Write failed; original database preserved.");
    remove(bak);
    if(rename(db,bak)!=0 && errno!=ENOENT) die("Cannot back up database.");
    if(rename(tmp,db)!=0) { rename(bak,db); die("Cannot replace database."); }
}
static void load(void) {
    FILE *f=fopen(db,"r"); char line[2048],*p,*q; Record *r; int i;
    if(!f) { if(errno!=ENOENT) die("Cannot read database."); return; }
    if(!fgets(line,sizeof line,f) || strcmp(line,"COLLEGE1\n")) die("Invalid database header.");
    while(fgets(line,sizeof line,f)) {
        line[strcspn(line,"\r\n")]=0;
        if(!strchr("ASEPMW",line[0]) || line[1]!='|') die("Invalid database record.");
        r=append(line[0]); p=line+2;
        for(i=0;i<FIELDS;i++) { q=strchr(p,'|'); if(i<FIELDS-1 && !q) die("Truncated database record."); if(q) *q=0; if(strlen(p)>=WIDTH) die("Database field too long."); copy(r->f[i],p); if(q) p=q+1; }
    }
    if(ferror(f)) die("Database read error.");
    fclose(f);
}
static void idinput(char *s,char type) { size_t i; for(;;) { input("ID (letters, digits, _ or -): ",s); for(i=0;s[i];i++) if(!isalnum((unsigned char)s[i]) && s[i]!='_' && s[i]!='-') break; if(!s[i] && !find(type,s)) return; puts("Invalid or duplicate ID."); } }
static void contact(char *s) { size_t i,n; for(;;) { input("Contact (7-15 digits): ",s); n=strlen(s); for(i=0;i<n && isdigit((unsigned char)s[i]);i++) {} if(i==n && n>=7 && n<=15) return; puts("Invalid contact."); } }
static void stamp(char *s) { time_t now=time(NULL); struct tm *t=localtime(&now); if(!t) die("Clock unavailable."); strftime(s,WIDTH,"%Y-%m-%d %H:%M:%S",t); }
static void dateinput(char *s,int monthonly) {
    int y,m,d,n,days; static const int md[]={0,31,28,31,30,31,30,31,31,30,31,30,31};
    for(;;) { input(monthonly?"Month YYYY-MM: ":"Date YYYY-MM-DD: ",s); n=0; d=1;
        if(monthonly) { if(sscanf(s,"%4d-%2d%n",&y,&m,&n)!=2) continue; }
        else if(sscanf(s,"%4d-%2d-%2d%n",&y,&m,&d,&n)!=3) continue;
        if(n!=(monthonly?7:10) || s[n] || y<1900 || y>9999 || m<1 || m>12) { puts("Invalid date."); continue; }
        days=md[m]+(m==2 && (y%400==0 || (y%4==0 && y%100!=0)));
        if(d>=1 && d<=days) return;
        puts("Invalid date.");
    }
}
static void showstudent(Record *r) { printf("%s | %s | %s | contact %s | year %s | %s\n",r->f[0],r->f[1],r->f[2],r->f[4],r->f[5],!strcmp(r->f[10],"1")?"archived":"active"); }
static void showstaff(Record *r) { printf("%s | %s | %s | %s | basic %s cents\n",r->f[0],r->f[1],r->f[2],r->f[4],r->f[5]); }
static Record *selectrecord(char t) { char id[WIDTH]; Record *r; input("ID: ",id); r=find(t,id); if(!r) puts("Record not found."); return r; }
static void addstudent(void) {
    Record draft={0},*r; int i; const char *fees[]={"Bus fee cents: ","Library fee cents: ","Laboratory fee cents: ","Exam fee cents: "};
    idinput(draft.f[0],'S'); input("Full name: ",draft.f[1]); input("Branch: ",draft.f[2]); input("Password: ",draft.f[3]); contact(draft.f[4]); numfield(draft.f[5],number("Year (1-8): ",1,8));
    for(i=0;i<4;i++) numfield(draft.f[6+i],number(fees[i],0,100000000));
    r=append('S'); memcpy(r->f,draft.f,sizeof r->f); save(); puts("Student added.");
}
static void students(void) {
    long c,k; Record *r; char s[WIDTH],b[WIDTH];
    for(;;) { c=number("\nStudents: 1 Add 2 Modify 3 Archive 4 List 5 Search 0 Back\n> ",0,5); if(!c)return;
        if(c==1) { addstudent(); continue; }
        if(c==4) { for(r=head;r;r=r->next) if(r->type=='S') showstudent(r);
            continue; }
        if(c==5) { k=number("1 Branch 2 Year 3 Branch and year 4 ID: ",1,4); if(k==1 || k==3) input("Branch: ",b); if(k==2 || k==3) numfield(s,number("Year: ",1,8)); if(k==4) input("ID: ",s);
            for(r=head;r;r=r->next) if(r->type=='S' && ((k==1 && !strcmp(b,r->f[2])) || (k==2 && !strcmp(s,r->f[5])) || (k==3 && !strcmp(b,r->f[2]) && !strcmp(s,r->f[5])) || (k==4 && !strcmp(s,r->f[0])))) showstudent(r);
            continue; }
        r=selectrecord('S'); if(!r)continue;
        if(c==3) { if(number("Archive student? 1 Yes 0 No: ",0,1)) { copy(r->f[10],"1"); save(); puts("Archived; history retained and login disabled."); } continue; }
        k=number("1 Name 2 ID 3 Branch 4 Password 5 Contact 6 Year 7 Restore: ",1,7);
        if(k==2) { Record *p; idinput(s,'S'); for(p=head;p;p=p->next) if((p->type=='P'||p->type=='M') && !strcmp(p->f[0],r->f[0])) copy(p->f[0],s); copy(r->f[0],s); }
        else if(k==7) copy(r->f[10],"0");
        else { int idx=k==1?1:k==3?2:k==4?3:k==5?4:5; if(k==5)contact(s); else if(k==6)numfield(s,number("Year: ",1,8)); else input("New value: ",s); copy(r->f[idx],s); } save();
    }
}
static long due(Record *s,int category) { Record *p; long total=val(s,6+category); for(p=head;p;p=p->next) if(p->type=='P' && !strcmp(p->f[0],s->f[0]) && val(p,2)==category) total-=val(p,3); return total; }
static void dues(Record *s) { int i; long total=0; printf("%s %s dues (cents):",s->f[0],s->f[1]); for(i=0;i<4;i++) { long d=due(s,i); total+=d; printf(" %s=%ld",(const char*[]){"Bus","Library","Lab","Exam"}[i],d); } printf(" Total=%ld\n",total); }
static void showpayment(Record *p) { printf("Transaction %s | student %s | %s | category %ld | paid %s cents\n",p->f[1],p->f[0],p->f[4],val(p,2)+1,p->f[3]); }
static void fees(void) {
    long c,k,amount,id; Record *s,*p; char query[WIDTH];
    for(;;) { c=number("\nFees: 1 Make payment 2 History 3 Student dues 4 All dues 0 Back\n> ",0,4); if(!c)return;
        if(c==4) { for(s=head;s;s=s->next) if(s->type=='S') dues(s); continue; }
        if(c==2) { k=number("1 Student ID 2 Transaction ID 3 Date: ",1,3); if(k==3)dateinput(query,0); else input("Search value: ",query); id=0; for(p=head;p;p=p->next) if(p->type=='P' && ((k==1&&!strcmp(p->f[0],query)) || (k==2&&!strcmp(p->f[1],query)) || (k==3&&!strncmp(p->f[4],query,10)))) { showpayment(p); id++; } if(!id)puts("No payments found."); continue; }
        s=selectrecord('S'); if(!s)continue; dues(s); if(c==3)continue;
        if(!strcmp(s->f[10],"1")) { puts("Restore archived student before payment."); continue; }
        k=number("1 Bus 2 Library 3 Lab 4 Exam: ",1,4)-1; if(due(s,(int)k)==0) { puts("No dues for this category."); continue; }
        amount=number("Payment in cents: ",1,due(s,(int)k)); id=0; for(p=head;p;p=p->next) if(p->type=='P'&&val(p,1)>id)id=val(p,1);
        if(id>=2000000000L) { puts("Transaction limit reached."); continue; }
        p=append('P'); copy(p->f[0],s->f[0]); numfield(p->f[1],id+1); numfield(p->f[2],k); numfield(p->f[3],amount); stamp(p->f[4]); save(); showpayment(p);
    }
}
static void showmarks(Record *r) { int i,backlogs=0,total=0; printf("Student %s | semester %s\n",r->f[0],r->f[1]); for(i=2;i<10;i++) { int n=(int)val(r,i); total+=n; if(n<50)backlogs++; printf("%s%d=%d ",i<8?"Subject":"Lab",i<8?i-1:i-7,n); } printf("Total %d/800 | Backlogs %d\n",total,backlogs); }
static void marks(void) {
    long c,sem,k; Record *r,*s; char q[WIDTH]; int i,found;
    for(;;) { c=number("\nMarks: 1 Add/update 2 Display 0 Back\n> ",0,2); if(!c)return;
        if(c==2) { k=number("1 Student ID 2 Semester: ",1,2); if(k==1)input("Student ID: ",q); else numfield(q,number("Semester: ",1,16)); found=0; for(r=head;r;r=r->next) if(r->type=='M'&&!strcmp(r->f[k==1?0:1],q)) { showmarks(r); found=1; } if(!found)puts("No marks entered."); continue; }
        s=selectrecord('S'); if(!s)continue; sem=number("Semester: ",1,16); for(r=head;r;r=r->next) if(r->type=='M'&&!strcmp(r->f[0],s->f[0])&&val(r,1)==sem)break;
        if(r && !number("Replace existing semester marks? 1 Yes 0 No: ",0,1))continue;
        { Record draft={0}; copy(draft.f[0],s->f[0]); numfield(draft.f[1],sem); for(i=2;i<10;i++) { snprintf(q,sizeof q,"%s %d mark (0-100): ",i<8?"Subject":"Lab",i<8?i-1:i-7); numfield(draft.f[i],number(q,0,100)); } if(!r)r=append('M'); memcpy(r->f,draft.f,sizeof r->f); } save();
    }
}
static void showsalary(Record *r) { printf("Employee %s | %s | basic %s HRA %s TA %s PF %s loss %s | Net %s cents\n",r->f[0],r->f[1],r->f[2],r->f[3],r->f[4],r->f[5],r->f[6],r->f[7]); }
static void staff(void) {
    long c,k,total; Record *r,*s; char q[WIDTH]; int i;
    for(;;) { c=number("\nStaff: 1 Add 2 Pay salary 3 Staff info 4 Salary info 0 Back\n> ",0,4); if(!c)return;
        if(c==1) { Record d={0}; idinput(d.f[0],'E'); input("Name: ",d.f[1]); input("Branch: ",d.f[2]); input("Password: ",d.f[3]); input("Designation: ",d.f[4]); numfield(d.f[5],number("Basic salary cents: ",0,100000000)); r=append('E'); memcpy(r->f,d.f,sizeof r->f); save(); continue; }
        if(c==3) { k=number("1 ID 2 Designation 3 All: ",1,3); if(k!=3)input("Search: ",q); for(r=head;r;r=r->next)if(r->type=='E'&&(k==3||!strcmp(r->f[k==1?0:4],q)))showstaff(r); continue; }
        if(c==4) { long long expense=0; k=number("1 Employee ID 2 Month: ",1,2); if(k==1)input("Employee ID: ",q); else dateinput(q,1); for(r=head;r;r=r->next)if(r->type=='W'&&!strcmp(r->f[k==1?0:1],q)) { showsalary(r); expense+=val(r,7); } printf("Total matching salary payments: %lld cents\n",expense); continue; }
        s=selectrecord('E'); if(!s)continue; dateinput(q,1); for(r=head;r;r=r->next)if(r->type=='W'&&!strcmp(r->f[0],s->f[0])&&!strcmp(r->f[1],q))break;
        if(r) { puts("Salary already paid for this month."); continue; }
        { Record d={0}; const char *labels[]={"Basic cents: ","HRA cents: ","TA cents: ","PF cents: ","Loss of pay cents: "}; copy(d.f[0],s->f[0]); copy(d.f[1],q); total=0; for(i=2;i<7;i++) { long n=number(labels[i-2],0,100000000); numfield(d.f[i],n); total+=i<5?n:-n; } if(total<0) { puts("Deductions exceed gross salary; cancelled."); continue; } numfield(d.f[7],total); r=append('W'); memcpy(r->f,d.f,sizeof r->f); save(); showsalary(r); }
    }
}
static void login(char type) {
    char id[WIDTH],password[WIDTH]; Record *r,*p; long c; int found;
    input("ID: ",id); input("Password: ",password); r=find(type,id);
    if(!r||strcmp(password,r->f[3])||(type=='S'&&!strcmp(r->f[10],"1"))) { puts("Invalid credentials or inactive account."); return; }
    printf("Welcome, %s.\n",r->f[1]);
    for(;;) {
        if(type=='A') { c=number("\nAdministrator: 1 Students 2 Staff 3 Fees 4 Marks 0 Logout\n> ",0,4); if(!c)return; if(c==1)students(); if(c==2)staff(); if(c==3)fees(); if(c==4)marks(); }
        else { c=number(type=='S'?"\nStudent: 1 Marks 2 Payments 3 Dues 4 Profile 0 Logout\n> ":"\nStaff: 1 Salary 2 Profile 0 Logout\n> ",0,type=='S'?4:2); if(!c)return; found=0;
            if(type=='S'&&c==3) { dues(r); continue; } if((type=='S'&&c==4)||(type=='E'&&c==2)) { if(type=='S')showstudent(r); else showstaff(r); continue; }
            for(p=head;p;p=p->next) if(!strcmp(p->f[0],r->f[0])) { if(type=='S'&&c==1&&p->type=='M') { showmarks(p); found=1; } if(type=='S'&&c==2&&p->type=='P') { showpayment(p); found=1; } if(type=='E'&&c==1&&p->type=='W') { showsalary(p); found=1; } }
            if(!found)puts("No records found.");
        }
    }
}
int main(int argc,char **argv) {
    long c; Record *r,*next;
    if(argc>2) { puts("Usage: college [database-path]"); return 1; }
    if(argc==2) { if(strlen(argv[1])>=sizeof db)die("Database path too long."); strcpy(db,argv[1]); }
    load();
    if(!head) { char id[WIDTH],name[WIDTH],pass[WIDTH]; puts("First run: create administrator account."); idinput(id,'A'); input("Administrator name: ",name); input("Administrator password: ",pass); r=append('A'); copy(r->f[0],id); copy(r->f[1],name); copy(r->f[3],pass); save(); }
    puts("COLLEGE MANAGEMENT SYSTEM\nAll monetary amounts are integer cents.");
    for(;;) { c=number("\n1 Administrator 2 Staff 3 Student 0 Exit\n> ",0,3); if(!c)break; login(c==1?'A':c==2?'E':'S'); }
    for(r=head;r;r=next) { next=r->next; free(r); } puts("Goodbye."); return 0;
}

