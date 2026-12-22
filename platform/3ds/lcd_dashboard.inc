/* Included by touch_ui.c. Cache only the native-size stamps, never a disc
 * handle or a guest pointer. Coordinates are PS2 SPR0 source rectangles. */
enum { LEVEL, FACE, RADAR, KNOW, COURAGE, DILIGENCE, UNDERSTAND, EXPRESS,
       PERSONA, FOOL, ADVANCE, CENTRE, CAP };
typedef struct {
    int u,v,right,bottom,x,y,w,h;
    uint8_t *alpha;
} Stamp;
static Stamp stamps[] = {
    {1,199,202,233,85,31,66,11},{0,0,64,64,28,29,56,56},
    {1,1,200,191,160,126,128,122},
    {68,1,144,29,160,52,82,18},{1,1,67,28,264,104,68,18},
    {1,29,68,57,251,175,73,18},{153,1,254,29,60,175,101,18},
    {71,29,153,57,51,104,81,18},{1,88,201,117,56,203,93,15},
    {62,59,105,77,121,226,39,16},{21,1,48,28,297,218,21,21},
    {1,35,28,62,297,218,21,21},{1,1,19,34,0,0,18,33}
};
static uint32_t portrait[56*56];

static int lcd_read(int fd,unsigned offset,void *dst,int n)
{
    return vfs_seek(fd,offset,SEEK_SET)==offset && vfs_read(fd,dst,n)==n;
}

static void load_stamps(int fd,unsigned offset,int width,int height,int first,int last)
{
    uint8_t head[64];
    int full=first==FACE, colors=full?256:16;
    if(fd<0 || !lcd_read(fd,offset,head,64) || memcmp(head+8,"TMX0",4) ||
       head[16]!=1 || head[17]!=0 || head[22]!=(full?19:20) ||
       head[18]+256*head[19]!=width || head[20]+256*head[21]!=height) return;
    int bytes=4*colors+width*height/(full?1:2);
    uint8_t *data=malloc(bytes);
    if(!data) return;
    if(lcd_read(fd,offset+64,data,bytes)) {
        const uint8_t *tex=data+colors*4;
        for(int id=first;id<=last;id++) {
            Stamp *s=&stamps[id];
            if(!(s->alpha=malloc(s->w*s->h))) continue;
            for(int y=0;y<s->h;y++) for(int x=0;x<s->w;x++) {
                int a=0,r=0,g=0,b=0;
                for(int j=0;j<4;j++) for(int i=0;i<4;i++) {
                    int u=s->u+(8*x+2*i+1)*(s->right-s->u)/(8*s->w);
                    int v=s->v+(8*y+2*j+1)*(s->bottom-s->v)/(8*s->h);
                    int pos=v*width+u;
                    int c=full?tex[pos]:(tex[pos/2]>>(4*(pos&1)))&15;
                    if(full) c=(c&0xe7)|((c&8)<<1)|((c&16)>>1);
                    const uint8_t *p=data+4*c;
                    int alpha=p[3]>=128?255:2*p[3];
                    a+=alpha;
                    if(full){ r+=p[0]*alpha; g+=p[1]*alpha; b+=p[2]*alpha; }
                }
                int k=y*s->w+x;
                s->alpha[k]=(a+8)/16;
                if(full && a) portrait[k]=(r/a<<16)|(g/a<<8)|b/a;
            }
        }
    }
    free(data);
}

static void lcd_assets(int field)
{
    static int loaded[2];
    if(loaded[field]) return;
    loaded[field]=1;
    if(!field) {
        int fd=vfs_open("font/window.bin",0);
        load_stamps(fd,8016,64,64,ADVANCE,CAP);
        if(fd>=0) vfs_close(fd);
        return;
    }
    int fd=vfs_open("init/camp.bin",0);
    load_stamps(fd,156208,256,128,KNOW,EXPRESS);
    load_stamps(fd,233856,256,256,RADAR,RADAR);
    load_stamps(fd,311760,256,256,LEVEL,LEVEL);
    load_stamps(fd,311760,256,256,PERSONA,PERSONA);
    load_stamps(fd,448080,256,128,FOOL,FOOL);
    if(fd>=0) vfs_close(fd);
    fd=vfs_open("camp/party/fld_kao01.spr",0);
    load_stamps(fd,192,64,64,FACE,FACE);
    if(fd>=0) vfs_close(fd);
}

static void stamp(Canvas dst,int id,unsigned color,const char *fallback)
{
    const Stamp *s=&stamps[id];
    int x=s->x-s->w/2,y=s->y-s->h/2;
    if(!s->alpha) {
        if(fallback) label(dst,x,s->y,s->w,18,1,color,fallback);
        return;
    }
    for(int j=0,k=0;j<s->h;j++) for(int i=0;i<s->w;i++,k++)
        dot(dst,x+i,y+j,id==FACE?portrait[k]:color,s->alpha[k]);
}

extern int16_t datCategoryRank(int16_t category);
extern int FldMap_IsCurrentInEitherBand(void);
extern int calGetMonthLength(int month);
extern int calGetWeekdayOfDay(int day);
extern int calGetPackedDayEntry(int day,int reference);
extern int calHasDayEntry(int day);
typedef struct {
    uint16_t date_index;
    uint8_t dungeon,pyrite,month,day,weekday,month_days,first_weekday,period,holiday,forecast[6];
    uint32_t holidays;
    uint32_t seconds,yen;
    char name[38],persona[18],arcana_name[22];
    uint8_t level,persona_level,arcana,rank[5];
} Dashboard;
static Dashboard dashboard;

static int guest_span(uint32_t address,unsigned bytes)
{
    return address && address<=P4_GUEST_SIZE-bytes;
}

static void lcd_name(char *dst,uint32_t address,int max)
{
    int n=0;
    for(int i=0;i<max && n<max;) {
        unsigned c=P4_G8(address+i);
        if(!c) break;
        if(c==0x80 && i+1<max){
            unsigned lo=P4_G8(address+i+1);
            if(lo>=0x80 && lo<=0xde){ dst[n++]=(char)(lo-0x60); i+=2; continue; }
            break;
        }
        if(c==0x83 && i+1<max && P4_G8(address+i+1)==0xf6){
            dst[n++]=' '; i+=2; continue;
        }
        if(c<32 || c>126) break;
        dst[n++]=(char)c;
        i++;
    }
    while(n && dst[n-1]==' ') n--;
    dst[n]=0;
}

/* The calendar uses day zero = April 1. Use the same packed forecast
 * as the TV, including alternate predictions for days four to six. */
static void read_calendar(Dashboard *d)
{
    int today=P4_G16(0x797b7a);
    d->period=P4_G8(0x797b7c);
    if(today>=365) return;
    d->date_index=today;
    if(dashboard.month && dashboard.date_index==today){
        d->month=dashboard.month;
        d->day=dashboard.day;
        d->weekday=dashboard.weekday;
        d->month_days=dashboard.month_days;
        d->first_weekday=dashboard.first_weekday;
        d->holiday=dashboard.holiday;
        d->holidays=dashboard.holidays;
        memcpy(d->forecast,dashboard.forecast,sizeof d->forecast);
        return;
    }
    cal_preview=0;
    int offset=today,month=4,days=30;
    for(int i=0;i<12;i++){
        days=calGetMonthLength(month);
        if(days<28 || days>31) return;
        if(offset<days) break;
        offset-=days;
        month=month%12+1;
    }
    d->month=month;
    d->day=offset+1;
    d->month_days=days;
    d->weekday=calGetWeekdayOfDay(today);
    d->first_weekday=(d->weekday-(offset%7)+7)%7;
    d->holiday=calHasDayEntry(today)!=0;
    int month_start=today-offset;
    uint32_t mask=0;
    for(int day=1;day<=days;day++){
        int idx=month_start+day-1;
        if(idx>=0 && idx<365 && calHasDayEntry(idx)) mask|=1u<<(day-1);
    }
    d->holidays=mask;
    for(int i=0;i<6;i++)
        d->forecast[i]=today+i+1<365?calGetPackedDayEntry(today+i+1,today):0xff;
}

static int calendar_day_hit(unsigned x,unsigned y)
{
    const Dashboard *d=&dashboard;
    if(d->dungeon || !d->month || x<8 || x>=312 || y<55 || y>=176) return -1;
    int rows=(d->first_weekday+d->month_days+6)/7;
    int row_h=rows<=5?24:20;
    int r=(int)(y-55)/row_h;
    int c=(int)(x-8)*7/304;
    if(r<0 || r>=rows || c<0 || c>=7) return -1;
    int day=r*7+c-d->first_weekday+1;
    if(day<=d->day || day>d->month_days || day>d->day+6) return -1;
    int off=day-d->day-1;
    if(d->forecast[off]==0xff) return -1;
    return off;
}

/* Keep the existing dungeon layout available while its redesign is pending. */
enum { SHOW_TV_DASHBOARD = 0 };

static int update_dashboard(void)
{
    Dashboard next={0};
    if(!p4_guest_base) return 0;
    /* TV studio and fixed locations are outside the dungeon floor bands. */
    const int field=citro3d_p4_current_field();
    next.dungeon=(field>=20 && field<=30) || (field>=40 && field<=48) || FldMap_IsCurrentInEitherBand();
    if(next.dungeon && !SHOW_TV_DASHBOARD){
        pending.page=1;
        pending.count=0;
        if(dashboard.dungeon) return 0;
        dashboard=(Dashboard){.dungeon=1};
        return 1;
    }
    /* datPersonaDisplayName, datSetHeroLevel and the save menu's 30 Hz clock. */
    lcd_name(next.name,0x796e20,36);
    if(!next.name[0]){
        char first[19],last[19];
        lcd_name(first,0x7973b2,18);
        lcd_name(last,0x7973a0,18);
        snprintf(next.name,sizeof next.name,"%s%s%s",first,*first && *last?" ":"",last);
    }

    if(next.dungeon) next.level=P4_G8(0x7973ca);
    else{
        next.pyrite=p4_3ds_pyrite_ui();
        read_calendar(&next);
    }
    next.seconds=P4_G32(0x76428c)/30;
    next.yen=P4_G32(0x79b68c);
    /* CMM.BIN orders the ranks Courage, Knowledge, Diligence,
     * Understanding, Expression. The graph starts at the top. */
    static const int order[]={1,0,2,3,4};
    int loaded=guest_span(P4_G32(0x8814ac),50);
    for(int i=0;i<5;i++){
        int r=loaded?datCategoryRank(order[i]):1;
        next.rank[i]=r<1?1:r>5?5:r;
    }
    unsigned slot=P4_G16(0x797f88);
    if(next.dungeon && slot<12) {
        uint32_t record=0x797f8c+slot*48;
        int id=P4_G16(record+2);
        uint32_t names=P4_G32(0x764530),table=P4_G32(0x7644c4);
        if((P4_G16(record)&1) && id>0 && id<256 &&
           guest_span(names,256*17) && guest_span(table,256*14)) {
            lcd_name(next.persona,names+17*id,17);
            next.persona_level=P4_G8(record+4);
            next.arcana=P4_G8(table+14*id+2);
            uint32_t arcana=P4_G32(0x76453c); /* MSG.TBL section 0 */
            if(next.arcana && next.arcana<32 && guest_span(arcana,32*21))
                lcd_name(next.arcana_name,arcana+21*next.arcana,21);
        }
    }
    pending.page=next.dungeon;
    if(!memcmp(&next,&dashboard,sizeof next)) return 0;
    dashboard=next;
    return 1;
}

/* Scan-convert the five rank vertices. A low rank can make the polygon
 * concave, so use pairs of sorted crossings rather than a convex hull. */
static void radar(Canvas b,int down)
{
    static const int dx[]={0,58,36,-36,-58},dy[]={-61,-19,49,49,-19};
    int x[5],y[5];
    for(int i=0;i<5;i++){
        x[i]=160+dx[i]*dashboard.rank[i]/5;
        y[i]=133+dy[i]*dashboard.rank[i]/5;
    }
    for(int row=72;row<183;row++){
        int edge[5],n=0;
        for(int i=0,j=4;i<5;j=i++){
            if((y[i]>row)==(y[j]>row)) continue;
            int value=x[i]+(row-y[i])*(x[j]-x[i])/(y[j]-y[i]);
            int k=n++;
            while(k && edge[k-1]>value){edge[k]=edge[k-1];--k;}
            edge[k]=value;
        }
        for(int i=1;i<n;i+=2)
            for(int u=edge[i-1];u<edge[i];u++) dot(b,u,row,down?GOLD:0xff9900,224);
    }
    stamp(b,RADAR,PAPER,NULL);
    static const char *names[]={"Knowledge","Courage","Diligence","Understanding","Expression"};
    for(int i=0;i<5;i++){
        ring(b,x[i],y[i],3,3,GOLD);
        stamp(b,KNOW+i,down?GOLD:PAPER,names[i]);
    }
}

static const char *weather_word(int kind)
{
    static const char *const words[]={"Sunny","Cloudy","Rain","Fog","Storm"};
    return (unsigned)kind<5?words[kind]:"Unknown";
}

static const char *period_word(const Dashboard *d)
{
    static const char *const words[]={
        "Early Morning","Morning","Lunchtime","Afternoon","After School","Evening","Daytime"
    };
    int id=d->period;
    if(d->holiday && id==3) id=6;
    return (unsigned)id<7?words[id]:"";
}

/* Smooth anti-aliased tilted rounded pill (matches P4's curved Save Point /
 * dialogue accents without sharp rectangular corners). */
static void tilted_pill(Canvas b,float cx,float cy,float hw,float hh,float r,
                        float slope,unsigned color)
{
    int x0=(int)(cx-hw-hh*0.25f-2), x1=(int)(cx+hw+hh*0.25f+2);
    int y0=(int)(cy-hh-hw*0.25f-2), y1=(int)(cy+hh+hw*0.25f+2);
    float inv=1.f/sqrtf(1.f+slope*slope), cs=inv, sn=slope*inv;
    for(int y=y0;y<=y1;y++){
        float dy=(float)y-cy;
        for(int x=x0;x<=x1;x++){
            float dx=(float)x-cx;
            float u=dx*cs+dy*sn, v=-dx*sn+dy*cs;
            float qx=(u<0?-u:u)-(hw-r), qy=(v<0?-v:v)-(hh-r);
            float ax=qx>0?qx:0, ay=qy>0?qy:0;
            float inside=qx>qy?qx:qy;
            float dist=sqrtf(ax*ax+ay*ay)+(inside<0?inside:0)-r;
            int alpha=(int)(128.f-dist*255.f);
            if(alpha>0) dot(b,x,y,color,alpha>255?255:alpha);
        }
    }
}

static void daily_dashboard_classic(Canvas b,const Dashboard *d,const char *money)
{
    enum {
        RED=0xff8274, BLUE=0x94dafa,
        PAST=0x8d8571, PAST_RED=0xa6746b, PAST_BLUE=0x7394a6
    };
    static const char *const months[]={
        "","January","February","March","April","May","June",
        "July","August","September","October","November","December"
    };
    static const char *const full_days[]={
        "Sunday","Monday","Tuesday","Wednesday","Thursday","Friday","Saturday"
    };
    static const char *const short_days[]={"Sun","Mon","Tue","Wed","Thu","Fri","Sat"};
    char text[40];

    /* Classic PS2 flat #423C2B brown with single #FFA107 orange accents. */
    box(b,(Rect){0,0,320,240},0,BROWN);
    tilted_pill(b,156.f,18.0f,146.f,10.0f,4.5f,0.025f,ORANGE);
    box(b,(Rect){12,7,296,21},5,INK);
    if(d->month && d->month<=12){
        const char *m=months[d->month];
        const char *wd=full_days[d->weekday%7];
        const char *per=period_word(d);
        int w_m=text_width(m,18),w_wd=text_width(wd,18),w_per=text_width(per,18);
        if(w_m+w_wd+w_per+36>272){
            wd=short_days[d->weekday%7];
            w_wd=text_width(wd,18);
        }
        label(b,24,17,w_m+4,18,0,ORANGE,m);
        int mid_left=24+w_m, mid_right=296-w_per;
        label(b,mid_left,17,mid_right-mid_left,18,1,PAPER,wd);
        if(*per) label(b,296-w_per,17,w_per+2,18,0,PAPER,per);
    }

    /* Weekday header pill bar. */
    box(b,(Rect){8,35,304,18},9,INK);
    for(int c=0;c<7;c++){
        int cx=8+(2*c+1)*304/14;
        unsigned col=c==0?RED:c==6?BLUE:PAPER;
        label(b,cx-20,44,40,18,1,col,short_days[c]);
    }

    /* Monthly calendar grid. */
    if(d->month && d->month_days){
        int rows=(d->first_weekday+d->month_days+6)/7;
        int row_h=rows<=5?24:20;
        const int grid_y=55;
        for(int r=1;r<rows;r++){
            int y=grid_y+r*row_h-1;
            for(int x=14;x<306;x++) dot(b,x,y,INK,75);
        }
        for(int day=1;day<=d->month_days;day++){
            int cell=d->first_weekday+day-1;
            int r=cell/7,c=cell%7;
            int cx=8+(2*c+1)*304/14;
            int cy=grid_y+r*row_h+row_h/2;
            snprintf(text,sizeof text,"%d",day);
            if(day==d->day){
                box(b,(Rect){cx-17,cy-10,34,20},9,ORANGE);
                label(b,cx-17,cy,34,18,1,INK,text);
            }else{
                int is_red=c==0 || ((d->holidays>>(day-1))&1u);
                int is_blue=!is_red && c==6;
                int sel=day>d->day && day<=d->day+6 && cal_preview>0 &&
                    (day-d->day-1)==cal_preview && d->forecast[cal_preview]!=0xff;
                if(sel) box(b,(Rect){cx-16,cy-9,32,18},8,INK);
                unsigned col;
                if(day<d->day) col=is_red?PAST_RED:is_blue?PAST_BLUE:PAST;
                else col=is_red?RED:is_blue?BLUE:PAPER;
                label(b,cx-18,cy,36,18,1,col,text);
            }
        }
    }

    /* Forecast pill bar (tap to open TV Forecast). */
    box(b,(Rect){10,180,300,22},11,highlighted==1?0x514633:INK);
    if(d->month){
        int off=(unsigned)cal_preview<6 && d->forecast[cal_preview]!=0xff?cal_preview:0;
        if(off==0) strcpy(text,"Tomorrow");
        else{
            int pday=d->day+1+off;
            int pweek=(d->weekday+1+off)%7;
            if(pday<=d->month_days) snprintf(text,sizeof text,"%s %d",short_days[pweek],pday);
            else snprintf(text,sizeof text,"%s +%d",short_days[pweek],off+1);
        }
        label(b,22,191,96,18,0,ORANGE,text);
        if(d->forecast[off]!=0xff){
            int a=d->forecast[off]&15,c=d->forecast[off]>>4;
            if(a==c) snprintf(text,sizeof text,"%s",weather_word(a));
            else snprintf(text,sizeof text,"%s > %s",weather_word(a),weather_word(c));
            label(b,112,191,186,18,1,PAPER,text);
        }
    }

    /* Footer: Protagonist name and Yen in two separate matching dark pills. */
    int mw=text_width(money,18);
    int yen_w=mw+24;
    if(yen_w<96) yen_w=96;
    if(yen_w>148) yen_w=148;
    int yen_x=310-yen_w;
    int name_w=yen_x-18;
    box(b,(Rect){10,209,name_w,22},11,INK);
    label(b,20,220,name_w-20,18,1,PAPER,d->name);
    box(b,(Rect){yen_x,209,yen_w,22},11,INK);
    label(b,yen_x+8,220,yen_w-16,18,1,PAPER,money);
}

static void daily_dashboard(Canvas b,const Dashboard *d,const char *money)
{
    if(!d->pyrite){ daily_dashboard_classic(b,d,money); return; }
    enum {
        PILL=0x222021, SAVE_YELLOW=0xffee2e, SAVE_ORANGE=0xef9b17,
        RED=0xff7b73, BLUE=0x82c8fa,
        PAST=0xa89f8b, PAST_RED=0xb3847b, PAST_BLUE=0x89a4b0
    };
    static const char *const months[]={
        "","January","February","March","April","May","June",
        "July","August","September","October","November","December"
    };
    static const char *const full_days[]={
        "Sunday","Monday","Tuesday","Wednesday","Thursday","Friday","Saturday"
    };
    static const char *const short_days[]={"Sun","Mon","Tue","Wed","Thu","Fri","Sat"};
    char text[40];
    if(d->pyrite) touch_ui_dialogue_gradient(b);
    else box(b,(Rect){0,0,320,240},0,BROWN);

    /* Unified full-width header badge matching the top HUD's Save Point pill. */
    tilted_pill(b,146.f,17.5f,142.f,10.0f,4.5f,0.026f,SAVE_YELLOW);
    tilted_pill(b,160.f,18.0f,142.f,10.0f,4.5f,0.012f,SAVE_ORANGE);
    box(b,(Rect){12,7,296,21},5,PILL);
    if(d->month && d->month<=12){
        const char *m=months[d->month];
        const char *wd=full_days[d->weekday%7];
        const char *per=period_word(d);
        int w_m=text_width(m,18),w_wd=text_width(wd,18),w_per=text_width(per,18);
        if(w_m+w_wd+w_per+36>272){
            wd=short_days[d->weekday%7];
            w_wd=text_width(wd,18);
        }
        label(b,24,17,w_m+4,18,0,SAVE_YELLOW,m);
        int mid_left=24+w_m, mid_right=296-w_per;
        label(b,mid_left,17,mid_right-mid_left,18,1,PAPER,wd);
        if(*per) label(b,296-w_per,17,w_per+2,18,0,PAPER,per);
    }

    /* Weekday header pill bar. */
    box(b,(Rect){8,35,304,18},9,PILL);
    for(int c=0;c<7;c++){
        int cx=8+(2*c+1)*304/14;
        unsigned col=c==0?RED:c==6?BLUE:PAPER;
        label(b,cx-20,44,40,18,1,col,short_days[c]);
    }

    /* Monthly calendar grid. */
    if(d->month && d->month_days){
        int rows=(d->first_weekday+d->month_days+6)/7;
        int row_h=rows<=5?24:20;
        const int grid_y=55;
        for(int r=1;r<rows;r++){
            int y=grid_y+r*row_h-1;
            for(int x=14;x<306;x++) dot(b,x,y,PILL,60);
        }
        for(int day=1;day<=d->month_days;day++){
            int cell=d->first_weekday+day-1;
            int r=cell/7,c=cell%7;
            int cx=8+(2*c+1)*304/14;
            int cy=grid_y+r*row_h+row_h/2;
            snprintf(text,sizeof text,"%d",day);
            if(day==d->day){
                tilted_pill(b,(float)cx+1.0f,(float)cy+1.2f,17.0f,9.5f,9.0f,0.12f,SAVE_ORANGE);
                tilted_pill(b,(float)cx,(float)cy-0.5f,17.0f,10.0f,9.0f,0.04f,SAVE_YELLOW);
                label(b,cx-17,cy,34,18,1,PILL,text);
            }else{
                int is_red=c==0 || ((d->holidays>>(day-1))&1u);
                int is_blue=!is_red && c==6;
                int sel=day>d->day && day<=d->day+6 && cal_preview>0 &&
                    (day-d->day-1)==cal_preview && d->forecast[cal_preview]!=0xff;
                if(sel) box(b,(Rect){cx-16,cy-9,32,18},8,PILL);
                unsigned col;
                if(day<d->day) col=is_red?PAST_RED:is_blue?PAST_BLUE:PAST;
                else col=is_red?RED:is_blue?BLUE:PAPER;
                label(b,cx-18,cy,36,18,1,col,text);
            }
        }
    }

    /* Forecast pill bar (tap to open TV Forecast). */
    box(b,(Rect){10,180,300,22},11,highlighted==1?0x4d4538:PILL);
    if(d->month){
        int off=(unsigned)cal_preview<6 && d->forecast[cal_preview]!=0xff?cal_preview:0;
        if(off==0) strcpy(text,"Tomorrow");
        else{
            int pday=d->day+1+off;
            int pweek=(d->weekday+1+off)%7;
            if(pday<=d->month_days) snprintf(text,sizeof text,"%s %d",short_days[pweek],pday);
            else snprintf(text,sizeof text,"%s +%d",short_days[pweek],off+1);
        }
        label(b,22,191,96,18,0,SAVE_YELLOW,text);
        if(d->forecast[off]!=0xff){
            int a=d->forecast[off]&15,c=d->forecast[off]>>4;
            if(a==c) snprintf(text,sizeof text,"%s",weather_word(a));
            else snprintf(text,sizeof text,"%s > %s",weather_word(a),weather_word(c));
            label(b,112,191,186,18,1,PAPER,text);
        }
    }

    /* Footer: Protagonist name and Yen in two separate matching dark pills. */
    int mw=text_width(money,18);
    int yen_w=mw+24;
    if(yen_w<96) yen_w=96;
    if(yen_w>148) yen_w=148;
    int yen_x=310-yen_w;
    int name_w=yen_x-18;
    box(b,(Rect){10,209,name_w,22},11,PILL);
    label(b,20,220,name_w-20,18,1,PAPER,d->name);
    box(b,(Rect){yen_x,209,yen_w,22},11,PILL);
    label(b,yen_x+8,220,yen_w-16,18,1,PAPER,money);
}

static void field_dashboard(Canvas b)
{
    enum { DARK=0x292622,YELLOW=0xffe628 };
    const Dashboard *d=&dashboard;
    if(d->dungeon && !SHOW_TV_DASHBOARD){ box(b,(Rect){0,0,320,240},0,BROWN); return; }
    char text[32];
    lcd_assets(1);
    unsigned m=d->yen;
    if(m>=1000000) snprintf(text,sizeof text,"%u,%03u,%03u yen",m/1000000,m/1000%1000,m%1000);
    else if(m>=1000) snprintf(text,sizeof text,"%u,%03u yen",m/1000,m%1000);
    else snprintf(text,sizeof text,"%u yen",m);
    if(!d->dungeon){ daily_dashboard(b,d,text); return; }
    box(b,(Rect){0,0,320,240},0,BROWN);
    strip(b,0,320,0,45,6,ORANGE);
    strip(b,0,320,0,40,5,YELLOW);
    strip(b,177,143,12,22,6,DARK);
    label(b,186,21,130,18,1,PAPER,text);
    label(b,52,13,121,18,0,INK,d->name);
    stamp(b,LEVEL,DARK,"LEVEL");
    snprintf(text,sizeof text,"%u",d->level);
    label(b,125,30,45,18,0,INK,text);
    stamp(b,FACE,0,NULL);
    radar(b,highlighted==0);
    strip(b,0,320,201,60,12,ORANGE);
    strip(b,0,320,207,54,10,highlighted==1?PAPER:YELLOW);
    strip(b,0,113,193,21,0,DARK);
    stamp(b,PERSONA,YELLOW,"Persona");
    if(*d->persona) {
        label(b,7,227,92,24,0,INK,d->persona);
        if(d->arcana==1) stamp(b,FOOL,INK,"Fool");
        else label(b,101,226,60,18,1,INK,d->arcana_name);
        snprintf(text,sizeof text,"Lv %u",d->persona_level);
        label(b,163,226,49,18,1,INK,text);
    } else label(b,12,227,185,18,0,INK,"---");
    box(b,(Rect){215,212,120,25},12,DARK);
    label(b,222,204,93,18,1,INK,"Play Time");
    snprintf(text,sizeof text,"%02u:%02u:%02u",d->seconds/3600,d->seconds/60%60,d->seconds%60);
    label(b,221,225,96,18,1,PAPER,text);
}
