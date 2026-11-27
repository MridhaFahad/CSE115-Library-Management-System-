/* Consolidated educational library system, C11. See CREDITS.md. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <limits.h>
#include <ctype.h>
#define CAP 1000
#define TEXT 100
#define DB "library.db"
typedef struct { int id, quantity; char title[TEXT], author[TEXT]; } Book;
typedef struct { int id; char name[TEXT], email[TEXT]; } Member;
typedef struct { int book, member; } Loan;
typedef struct { int book, member; char text[160]; } Review;
typedef struct { int nb,nm,nl,nr; Book b[CAP]; Member m[CAP]; Loan l[CAP]; Review r[CAP]; } Store;
static Store s, old;
static int line(const char *prompt,char *out,size_t n){
    char buf[512]; size_t k; int c;
    for(;;){ printf("%s",prompt); fflush(stdout); if(!fgets(buf,sizeof buf,stdin)) exit(0);
        k=strcspn(buf,"\n\r"); if(!strchr(buf,'\n') && !feof(stdin)){while((c=getchar())!='\n'&&c!=EOF){} puts("Input too long.");continue;}
        buf[k]=0; if(k==0 || k>=n || strspn(buf," \t")==k || strchr(buf,'\t')){puts("Invalid or too long input.");continue;} memcpy(out,buf,k+1);return 1; }
}
static int number(const char *p,int min,int max){char a[64],*e;long v;for(;;){line(p,a,sizeof a);errno=0;v=strtol(a,&e,10);if(!errno&&*e==0&&v>=min&&v<=max)return (int)v;puts("Invalid number.");}}
static int bi(int id){for(int i=0;i<s.nb;i++)if(s.b[i].id==id)return i;return -1;}
static int mi(int id){for(int i=0;i<s.nm;i++)if(s.m[i].id==id)return i;return -1;}
static int count(int book,int member){int n=0;for(int i=0;i<s.nl;i++)if((!book||s.l[i].book==book)&&(!member||s.l[i].member==member))n++;return n;}
static int valid_text(const char *p,size_t n){return memchr(p,0,n)!=NULL && *p;}
static int valid(void){
 if(s.nb<0||s.nb>CAP||s.nm<0||s.nm>CAP||s.nl<0||s.nl>CAP||s.nr<0||s.nr>CAP)return 0;
 for(int i=0;i<s.nb;i++){Book *b=&s.b[i];if(b->id<=0||bi(b->id)!=i||b->quantity<0||b->quantity>100000||!valid_text(b->title,TEXT)||!valid_text(b->author,TEXT)||count(b->id,0)>b->quantity)return 0;}
 for(int i=0;i<s.nm;i++){Member *m=&s.m[i];if(m->id<=0||mi(m->id)!=i||!valid_text(m->name,TEXT)||!valid_text(m->email,TEXT)||count(0,m->id)>10)return 0;}
 for(int i=0;i<s.nl;i++)if(bi(s.l[i].book)<0||mi(s.l[i].member)<0||count(s.l[i].book,s.l[i].member)!=1)return 0;
 for(int i=0;i<s.nr;i++)if(bi(s.r[i].book)<0||mi(s.r[i].member)<0||!valid_text(s.r[i].text,sizeof s.r[i].text))return 0;
 return 1;
}
static int load(void){FILE *f=fopen(DB,"rb");char magic[8];int ok;if(!f)return errno==ENOENT;ok=fread(magic,1,8,f)==8&&!memcmp(magic,"LMS0001",8)&&fread(&s,sizeof s,1,f)==1&&fgetc(f)==EOF&&!ferror(f);if(fclose(f)!=0)ok=0;return ok&&valid();}
static int save(void){FILE *f=fopen("library.tmp","wb");int ok;if(!f)return 0;ok=fwrite("LMS0001",1,8,f)==8&&fwrite(&s,sizeof s,1,f)==1;if(fclose(f)!=0)ok=0;
 if(!ok){remove("library.tmp");return 0;}
 /* POSIX rename replaces atomically; Windows fallback preserves old data as backup. */
#ifdef _WIN32
 if(rename("library.tmp",DB)!=0){if(rename(DB,"library.bak")!=0)return 0;if(rename("library.tmp",DB)!=0){if(rename("library.bak",DB)!=0)fputs("Restore library.bak manually.\n",stderr);return 0;}remove("library.bak");}
#else
 if(rename("library.tmp",DB)!=0)return 0;
#endif
 return 1;}
static void commit(const char *msg){if(!valid()||!save()){s=old;puts("Save failed; change reverted in memory.");}else puts(msg);}
static void show(Book *b){printf("%d | %s | %s | available %d/%d\n",b->id,b->title,b->author,b->quantity-count(b->id,0),b->quantity);}
static int match(const char *a,const char *b){for(;*a;a++){size_t j=0;while(b[j]&&a[j]&&tolower((unsigned char)a[j])==tolower((unsigned char)b[j]))j++;if(!b[j])return 1;}return 0;}
static void books(int search){char q[TEXT]="";int found=0;if(search)line("Title/author or exact ID: ",q,sizeof q);for(int i=0;i<s.nb;i++){char id[32];snprintf(id,sizeof id,"%d",s.b[i].id);if(!search||match(s.b[i].title,q)||match(s.b[i].author,q)||!strcmp(id,q)){show(&s.b[i]);found++;}}if(!found)puts("No books found.");}
static void members(int search){char q[TEXT]="";int found=0;if(search)line("Name or exact ID: ",q,sizeof q);for(int i=0;i<s.nm;i++){char id[32];snprintf(id,sizeof id,"%d",s.m[i].id);if(!search||match(s.m[i].name,q)||!strcmp(id,q)){printf("%d | %s | %s | loans %d\n",s.m[i].id,s.m[i].name,s.m[i].email,count(0,s.m[i].id));found++;}}if(!found)puts("No members found.");}
static void book_change(int op){int id=number("Book ID: ",1,INT_MAX),i=bi(id);old=s;if(op==1){if(i>=0||s.nb==CAP){puts("Duplicate ID or capacity reached.");return;}i=s.nb++;s.b[i].id=id;}else if(i<0){puts("Book not found.");return;}if(op==3){if(count(id,0)){puts("Active loans prevent deletion.");return;}for(int j=0;j<s.nr;)if(s.r[j].book==id)s.r[j]=s.r[--s.nr];else j++;s.b[i]=s.b[--s.nb];commit("Book deleted.");return;}line("Title: ",s.b[i].title,TEXT);line("Author: ",s.b[i].author,TEXT);s.b[i].quantity=number("Total copies: ",count(id,0),100000);commit(op==1?"Book added.":"Book updated.");}
static void member_change(int op){int id=number("Member ID: ",1,INT_MAX),i=mi(id);old=s;if(op==1){if(i>=0||s.nm==CAP){puts("Duplicate ID or capacity reached.");return;}i=s.nm++;s.m[i].id=id;}else if(i<0){puts("Member not found.");return;}if(op==3){if(count(0,id)){puts("Active loans prevent deletion.");return;}for(int j=0;j<s.nr;)if(s.r[j].member==id)s.r[j]=s.r[--s.nr];else j++;s.m[i]=s.m[--s.nm];commit("Member deleted.");return;}line("Name: ",s.m[i].name,TEXT);line("Email: ",s.m[i].email,TEXT);commit(op==1?"Member added.":"Member updated.");}
static void loan(int member,int returning){if(!member)member=number("Member ID: ",1,INT_MAX);int book=number("Book ID: ",1,INT_MAX),i=bi(book);if(mi(member)<0||i<0){puts("Book or member not found.");return;}old=s;if(returning){for(int j=0;j<s.nl;j++)if(s.l[j].book==book&&s.l[j].member==member){s.l[j]=s.l[--s.nl];commit("Book returned.");return;}puts("No matching loan.");return;}if(count(book,member)||count(0,member)>=10||s.nl==CAP||count(book,0)>=s.b[i].quantity){puts("Loan unavailable or limit reached.");return;}s.l[s.nl++]=(Loan){book,member};commit("Book borrowed.");}
static void loans(int member){int n=0;for(int i=0;i<s.nl;i++)if(!member||s.l[i].member==member){printf("Member %d | ",s.l[i].member);show(&s.b[bi(s.l[i].book)]);n++;}if(!n)puts("No active loans.");}
static void review(int member){int id=number("Book ID: ",1,INT_MAX);if(bi(id)<0||s.nr==CAP){puts("Book not found or review capacity reached.");return;}old=s;s.r[s.nr].book=id;s.r[s.nr].member=member;line("Review: ",s.r[s.nr].text,sizeof s.r[s.nr].text);s.nr++;commit("Review saved.");}
static void reviews(void){if(!s.nr)puts("No reviews.");for(int i=0;i<s.nr;i++)printf("%s | %s: %s\n",s.b[bi(s.r[i].book)].title,s.m[mi(s.r[i].member)].name,s.r[i].text);}
static int cmp(const void *a,const void *b){int x=((const Book*)a)->id,y=((const Book*)b)->id;return (x>y)-(x<y);}
static void admin(void){for(;;){puts("\nADMIN: 1 Add book | 2 Edit book | 3 Delete book | 4 List books | 5 Search books\n6 Add member | 7 Edit member | 8 Delete member | 9 List members | 10 Search members\n11 Issue | 12 Return | 13 Active loans | 14 Sort books | 15 Reviews | 0 Logout");int c=number("Choice: ",0,15);switch(c){case 0:return;case 1:case 2:case 3:book_change(c);break;case 4:case 5:books(c==5);break;case 6:case 7:case 8:member_change(c-5);break;case 9:case 10:members(c==10);break;case 11:case 12:loan(0,c==12);break;case 13:loans(0);break;case 14:old=s;qsort(s.b,(size_t)s.nb,sizeof(Book),cmp);commit("Books sorted.");break;case 15:reviews();break;}}}
static void user(int id){for(;;){puts("\nMEMBER: 1 List books | 2 Search | 3 Borrow | 4 Return | 5 My loans | 6 Add review | 7 Read reviews | 0 Logout");switch(number("Choice: ",0,7)){case 0:return;case 1:books(0);break;case 2:books(1);break;case 3:loan(id,0);break;case 4:loan(id,1);break;case 5:loans(id);break;case 6:review(id);break;case 7:reviews();break;}}}
int main(void){if(!load()){fputs("Cannot load database; original data left untouched.\n",stderr);return 1;}puts("LIBRARY MANAGEMENT SYSTEM");for(;;){puts("\n1 Admin login | 2 Member login | 0 Exit");int c=number("Choice: ",0,2);char p[256];if(!c)return 0;if(c==1){const char *secret=getenv("LMS_ADMIN_PASSWORD");if(!secret||!*secret){puts("Set LMS_ADMIN_PASSWORD before admin login.");continue;}line("Admin password (visible): ",p,sizeof p);if(!strcmp(p,secret))admin();else puts("Login failed.");}else{int id=number("Member ID: ",1,INT_MAX),i=mi(id);line("Member name: ",p,sizeof p);if(i>=0&&!strcmp(p,s.m[i].name))user(id);else puts("Login failed.");}}}
