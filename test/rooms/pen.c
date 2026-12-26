// pen.c: a stand-in for the firmware on the building computer: memory, a clock, and a pendrive that lies in memory. For native.c and native-get.c.
typedef u64 F(u64,u64,u64,u64,u64,u64,u64,u64,u64,u64);
#define A u64 a,u64 b,u64 c,u64 d,u64 e,u64 f,u64 g,u64 h,u64 i,u64 j
static u64 yes_(A){return 0;} static u64 no_(A){return 1;} static u64 loud; static u64 clock_=1000000;
static u64 out_(A){if(loud)for(u8*t=(u8*)b;t[0]||t[1];t+=2)if(t[0]!=13)putchar(t[0]);return 0;}
static u64 asked_mb; static u64 pages(A){if(a==2)return 14;
#ifdef TIGHT
 if(c*4096>=(7<<20)&&c*4096<(20<<20)&&(c+1)%512==0)return 9;      // (only the room itself asks for sizes like this)
#endif
 u64 p=(u64)aligned_alloc(4096,c*4096);if(!p)return 9;*(u64*)d=p;return 0;}
static u64 pfree(A){free((void*)a);return 0;}
static u64 pool(A){u64 p=(u64)malloc(b);if(!p)return 9;memset((void*)p,0xa5,b);*(u64*)c=p;return 0;}
static u64 stall_(A){clock_+=a*2000;return 0;}
static u64 when_(A){u8*t=(u8*)a;memset(t,0,16);put16(a,2026);t[2]=12;t[3]=24;t[4]=11;t[5]=clock_>>37&31;return 0;}
// THE PENDRIVE: files in memory. bad_pen: from time to time it refuses.
static struct {char n[200];u8*p;u64 size,there,wrote;} F_[64]; static struct {u64 slot[16];u64 f,at,dir;char n[200];} H_[4096]; static u64 hs,bad_pen;
static u64 trips(void){return bad_pen&&rand()%bad_pen==0;}
static u64 fdel(A){typeof(H_[0])*x=(void*)a;if(!x->dir)F_[x->f].there=0;return 0;}
static u64 finfo(A){typeof(H_[0])*x=(void*)a;put64(d,480);put64(d+8,x->dir?0:F_[x->f].size);put64(d+72,x->dir?16:0);for(int q=0;q<200;q++)put16(d+80+q*2,x->n[q]);return 0;}
static u64 fset(A){typeof(H_[0])*x=(void*)a;char*m=F_[x->f].n;int l=0;for(int q=0;m[q];q++)if(m[q]=='\\')l=q+1;for(int q=0;q<100;q++)m[l+q]=(char)get16(d+80+q*2);return 0;}
static u64 fread_(A){typeof(H_[0])*x=(void*)a;if(trips())return 7;
 if(x->dir){int l=strlen(x->n);while(x->at<64){u64 q=x->at++;if(F_[q].there&&!strncmp(F_[q].n,x->n,l)&&F_[q].n[l]=='\\'&&!strchr(F_[q].n+l+1,'\\')){put64(c+72,0);for(int z=0;z<100;z++)put16(c+80+z*2,F_[q].n[l+1+z]);return 0;}}put64(b,0);return 0;}
 u64 w=get64(b),s=F_[x->f].size;if(x->at>s){put64(b,0);return 7;}if(w>s-x->at)w=s-x->at;memcpy((void*)c,F_[x->f].p+x->at,w);x->at+=w;put64(b,w);return 0;}
static u64 fwrite_(A){typeof(H_[0])*x=(void*)a;u64 w=get64(b);F_[x->f].wrote=1;if(trips()){put64(b,0);return 11;}if(x->at+w>F_[x->f].size){F_[x->f].p=realloc(F_[x->f].p,x->at+w);if(x->at>F_[x->f].size)memset(F_[x->f].p+F_[x->f].size,0,x->at-F_[x->f].size);F_[x->f].size=x->at+w;}memcpy(F_[x->f].p+x->at,(void*)c,w);x->at+=w;return 0;}
static u64 fseek_(A){typeof(H_[0])*x=(void*)a;x->at=b;return 0;}
static u64 fopen_(A){char m[200];int q=0;for(;q<199&&get16(c+q*2);q++)m[q]=(char)get16(c+q*2);m[q]=0;u64 dir=(e&16)||!strrchr(m,'.')&&strcmp(m,"mantle\\trying"),t=0;
 if(!dir){for(t=0;t<64;t++)if(F_[t].there&&!strcmp(F_[t].n,m))break;if(t==64){if(!(d>>63))return 14;for(t=0;t<64&&F_[t].there;t++);if(t==64)return 9;F_[t].there=1;F_[t].size=0;strcpy(F_[t].n,m);}}
 typeof(H_[0])*x=&H_[hs++%4096];memset(x,0,sizeof*x);x->f=t;x->dir=dir;strcpy(x->n,m);x->slot[2]=(u64)yes_;x->slot[3]=(u64)fdel;x->slot[4]=(u64)fread_;x->slot[5]=(u64)fwrite_;x->slot[7]=(u64)fseek_;x->slot[8]=(u64)finfo;x->slot[9]=(u64)fset;x->slot[10]=(u64)yes_;put64(b,(u64)x);return 0;}

static u64 free_mb=100; static u64 volume_(A){put64(d+24,free_mb<<20);return 0;}      // (how much is free)
static int ends_with_(char*t,char*e){int l=strlen(t),k=strlen(e);return l>=k&&!strcmp(t+l-k,e);}
