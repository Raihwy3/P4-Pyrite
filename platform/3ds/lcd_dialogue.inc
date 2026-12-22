/* Each window publishes its handle during the original window procedure.
 * Copy the revealed glyphs at presentation, after frFont has advanced them.
 * Handles can be recycled. Never follow a list from a previous frame. */
enum { HISTORY=24, LINE_BYTES=256, MAX_REPLIES=5, REPLY_TOP=96 };
typedef struct {
    char speaker[40],text[LINE_BYTES];
    uint32_t record;
    uint16_t index;
} Speech;
static Speech history[HISTORY];
static int newest, entries, absent, scroll_y, scroll_max;
static uint32_t published, ready_window, reply_window;
static char answers[MAX_REPLIES][LINE_BYTES];
static int answer_count, answer_cursor, answer_changed, reply_phase;
enum { REPLY_OPEN=11, REPLY_ACTIVE=12, REPLY_CLOSE=13 };
static int log_dirty, log_ready, log_theme, indicator_frame;
static int start_x,start_y,dragging,scroll_start,down_row=-1,log_release=-1;

static uint32_t window_address(int handle)
{
    if(!p4_guest_base || (unsigned)handle>=64) return 0;
    uint32_t w=P4_G32(0x881808u+32u*handle);
    return !(w&3) && guest_span(w,0x94)?w:0;
}

void p4_3ds_dialogue_window(int handle)
{
    published=window_address(handle);
}

void touch_ui_log_ready(int handle)
{
    ready_window=window_address(handle);
}

int touch_ui_log_active(void)
{
    return published && (!pending.mode || pending.mode==TOUCH_FIELD || pending.mode==TOUCH_FORECAST);
}

/* FrFontTextRun and FrFontGlyphData (decomp/include/fr_font_objects.h).
 * The returned list can point at the final run. Runs with the same baseline
 * can split a word for a colour change or a substituted name. */
static int lcd_text(uint32_t run,char *dst,int capacity,int reveal)
{
    int n=0,prev_y=0;
    dst[0]=0;
    for(int steps=0;run;steps++){
        if(steps>=128 || run&3 || !guest_span(run,0x44)) return 0;
        uint32_t prev=P4_G32(run+36);
        if(!prev) break;
        run=prev;
    }
    for(int steps=0;run;run=P4_G32(run+40)){
        if(++steps>128 || run&3 || !guest_span(run,0x44)) return 0;
        int y=(int32_t)P4_G32(run+8);
        int limit=0;
        for(uint32_t g=P4_G32(run+28);g;g=P4_G32(g+40)){
            if(++limit>512 || g&3 || !guest_span(g,0x2c)) return 0;
            if(reveal && !P4_G8(g+16) && !P4_G16(g+2)) return n;
            unsigned c=P4_G16(g);
            /* frFont expands ASCII spaces into its blank glyph. */
            if(c==0x83f6) c=' ';
            if(c<32) continue;
            if(n && ((int64_t)y>prev_y+64LL || (int64_t)y<prev_y-64LL) && n<capacity-1) dst[n++]='\n';
            prev_y=y;
            if(n>=capacity-1) return 0;
            dst[n++]=c<127?(char)c:'?';
            dst[n]=0;
        }
    }
    return n;
}

/* Only take over choices when the visible rows decode one-to-one. The
 * original GPU path handles other menus, extra rows and unusual layouts. */
static int decode_replies(int handle,int count)
{
    uint32_t w=window_address(handle);
    if(!w || count<1 || count>MAX_REPLIES || (!published && (!entries || absent>6))) return 0;
    if(pending.mode && pending.mode!=TOUCH_FIELD && pending.mode!=TOUCH_FORECAST) return 0;
    char text[512];
    if(!lcd_text(P4_G32(w+0x40),text,sizeof text,0)) return 0;
    char *row[MAX_REPLIES],*next=text;
    for(int i=0;i<count;i++){
        if(!next || !*next) return 0;
        row[i]=next;
        next=strchr(next,'\n');
        if(next) *next++=0;
        if(!*row[i] || strlen(row[i])>=LINE_BYTES || text_width(row[i],18)>276) return 0;
    }
    if(next) return 0;
    int selected=P4_G16(w+0x4a);
    /* The game sets an uninitialised cursor to zero only after drawing
     * the first glyph list. It is not a reason to switch renderers. */
    if(selected==0xffff) selected=0;
    if(selected>=count) return 0;
    for(int i=0;i<count;i++){
        if(strcmp(row[i],answers[i])) answer_changed=1;
        strcpy(answers[i],row[i]);
    }
    reply_window=w;
    answer_count=count;
    answer_cursor=selected;
    return 1;
}

/* The glyph list exists before op 11. Claim the display before the
 * original choice procedure queues any geometry, including its transitions. */
int touch_ui_reply_phase(int handle,int phase)
{
    uint32_t w=window_address(handle);
    if(!w || phase<REPLY_OPEN || phase>REPLY_CLOSE) return 0;
    if(phase==REPLY_CLOSE && visible.mode==TOUCH_REPLIES && visible.owner==w){
        /* The closing window can release its glyph list. Keep the last rows. */
        reply_window=w;
    }else if(!decode_replies(handle,P4_G16(w+0x4e))) return 0;
    reply_phase=phase;
    return 1;
}

static int log_row(int y)
{
    if(visible.mode==TOUCH_LOG) return 0;
    if(visible.mode!=TOUCH_REPLIES || visible.page!=REPLY_ACTIVE || y<REPLY_TOP || y>=232) return -1;
    return (y-REPLY_TOP)*visible.count/(232-REPLY_TOP);
}

static void log_input(int down,int held,unsigned x,unsigned y)
{
    log_release=-1;
    if(visible.mode!=TOUCH_LOG && visible.mode!=TOUCH_REPLIES){
        down_row=-1;
        return;
    }
    if(down){
        start_x=x; start_y=y; scroll_start=scroll_y;
        dragging=0;
        down_row=visible.mode==TOUCH_REPLIES && (x<7 || x>=313)?-1:log_row(y);
    }
    if(down_row<0) return;
    if(held){
        if(abs((int)y-start_y)>6 || abs((int)x-start_x)>6) dragging=1;
        if(visible.mode==TOUCH_REPLIES){
            if(x<7 || x>=313 || log_row(y)!=down_row) down_row=-1;
        }else if(dragging){
            int pos=scroll_start+(int)y-start_y;
            if(pos<0) pos=0;
            if(pos>scroll_max) pos=scroll_max;
            if(pos!=scroll_y){scroll_y=pos;log_dirty=1;}
        }
    }else{
        if(!dragging || visible.mode==TOUCH_REPLIES) log_release=down_row;
        down_row=-1;
    }
}

int touch_ui_log_tap(const void *window)
{
    if(visible.mode!=TOUCH_LOG || !window || P4_G2H(visible.owner)!=window) return -1;
    if(log_release<0) return 0;
    log_release=-1;
    if(scroll_y){scroll_y=0;log_dirty=1;return 0;}
    return log_ready;
}

int touch_ui_reply_tap(const void *window)
{
    if(visible.mode!=TOUCH_REPLIES || !window || P4_G2H(visible.owner)!=window) return -2;
    int result=log_release;
    log_release=-1;
    return result;
}

static void remember_line(uint32_t w)
{
    Speech line={.record=P4_G32(w+0x1c),.index=P4_G16(w+0x2c)};
    if(!lcd_text(P4_G32(w+0x20),line.text,sizeof line.text,1)) return;
    /* Narration can carry a placeholder in the label list. Classify it
     * from the first revealed glyph so the log never adds a phantom name. */
    if(line.text[0]!='>' && !(P4_G32(w)&0x30000))
        lcd_text(P4_G32(w+0x14),line.speaker,sizeof line.speaker,0);
    Speech *last=&history[newest];
    if(entries && !strcmp(line.speaker,last->speaker) && !strcmp(line.text,last->text)){
        last->record=line.record;
        last->index=line.index;
        return;
    }
    if(!entries || line.record!=last->record || line.index!=last->index ||
       strcmp(line.speaker,last->speaker) || strncmp(last->text,line.text,strlen(last->text))){
        newest=(newest+1)%HISTORY;
        if(entries<HISTORY) entries++;
        scroll_y=0;
        down_row=-1;
        log_dirty=1;
    }
    /* The current line stays on the top LCD. Revealing another glyph
     * does not change any visible history. */
    history[newest]=line;
}

static int log_commit(int hidden)
{
    int active=!hidden && (published || reply_window) &&
        (!pending.mode || pending.mode==TOUCH_FIELD || pending.mode==TOUCH_FORECAST);
    if(active){
        if(published) remember_line(published);
        int ready=published && ready_window==published && !reply_window;
        int theme=p4_3ds_pyrite_ui();
        if(log_ready!=ready || log_theme!=theme) log_dirty=1;
        /* The top indicator turns half a revolution during its five
         * opening frames. Once settled the LCD can stay idle. */
        if(!ready) indicator_frame=0;
        else if(indicator_frame<5){ indicator_frame++; log_dirty=1; }
        log_ready=ready;
        log_theme=theme;

        pending=(TouchPanel){.owner=reply_window?reply_window:published,
            .mode=reply_window?TOUCH_REPLIES:TOUCH_LOG,
            .page=reply_window?reply_phase:0,.count=reply_window?answer_count:0,.selected=reply_window?answer_cursor:-1};
        if(!same_page(&pending,&visible) || answer_changed) down_row=-1;
        absent=0;
    }else{
        if(absent<45) absent++;
        if(absent>=45 || pending.mode==TOUCH_FIELD){
            entries=scroll_y=scroll_max=0;
        }
        down_row=-1;
        log_ready=indicator_frame=0;
    }
    int changed=active && (log_dirty || answer_changed);
    published=ready_window=reply_window=0;
    log_dirty=answer_changed=0;
    log_release=-1;
    return changed;
}

/* Use the message face across the entire LCD, with no second window. */
void touch_ui_dialogue_gradient(Canvas b)
{
    int k=2;
    for(int x=0;x<320;x++){
        int u=8+x*381/319;
        while(u>panel_stops[k+1].x) k++;
        int t=(u-panel_stops[k].x)*255/(panel_stops[k+1].x-panel_stops[k].x);
        unsigned rim=mix_rgb(panel_stops[k].rim,panel_stops[k+1].rim,t);
        unsigned centre=mix_rgb(panel_stops[k].centre,panel_stops[k+1].centre,t);
        for(int j=0;j<120;j++){
            unsigned color=mix_rgb(rim,centre,j*255/119);
            dot(b,x,j,color,255);
            dot(b,x,239-j,color,255);
        }
    }
}

/* Match the exposed 25px yellow and 20px orange sheets on the upper LCD.
 * Both LCDs are 240px high, so keep the height and taper across 320px. */
enum { LOG_EDGE=25, LOG_TOP=LOG_EDGE+4 };
/* Subpixel coverage keeps the shallow diagonals smooth at 320px. */
static void log_edge(Canvas b)
{
    for(int x=0;x<320;x++){
        int edge=LOG_EDGE*256-x*17;
        int yellow=5*256-x*4;
        unsigned orange=log_theme?mix_rgb(accent_tint[1],accent_tint[3],x*255/319):ORANGE;
        for(int y=0;y<LOG_EDGE;y++){
            int cover=edge-y*256;
            if(cover<=0) break;
            dot(b,x,y,orange,cover);
            if(log_theme) dot(b,x,y,PANEL_YELLOW,yellow-y*256);
        }
    }
}

/* Break at spaces where possible. Preserve whole words and explicit line
 * breaks on short lines, allow one final compressed line for long prompts. */
typedef struct { char bytes[LINE_BYTES+6]; char *row[6]; int n; } Wrapped;
static void wrap(Wrapped *out,const char *s,int width,int size,int limit)
{
    out->n=0;
    char *p=out->bytes;
    const Glyph *font=size==24?glyphs24:glyphs18;
    while(*s && out->n<limit){
        const char *q=s,*space=NULL;
        int w=0;
        while(*q){
            unsigned i=(uint8_t)*q-32u;
            if(*q==' ') space=q;
            w+=i && i<95?font[i].width+1:size/3;
            if(out->n+1<limit && (*q=='\n' || w>width)){
                if(*q!='\n' && space && space>s) q=space;
                break;
            }
            q++;
        }
        out->row[out->n++]=p;
        while(s<q){*p++=*s=='\n'?' ':*s;s++;}
        *p++=0;
        while(*s==' ' || *s=='\n') s++;
    }
}

static void log_history(Canvas b,int bottom)
{
    if(entries<2){ scroll_y=scroll_max=0; return; }
    int replies=visible.mode==TOUCH_REPLIES;
    if(replies) scroll_y=0;
    int pos=bottom-7+scroll_y;
    Wrapped block;
    for(int i=1;i<entries;i++){
        const Speech *s=&history[(newest+HISTORY-i)%HISTORY];
        wrap(&block,s->text,275,18,6);
        pos-=block.n*19+(*s->speaker?20:0)+10;
        int cy=pos+10;
        if(*s->speaker){
            if(cy>=LOG_TOP+10 && cy<=bottom-10) label(b,16,cy,266,18,0,GOLD,s->speaker);
            cy+=20;
        }
        for(int j=0;j<block.n;j++,cy+=19)
            if(cy>=LOG_TOP+10 && cy<=bottom-10) label(b,26,cy,275,18,0,PAPER,block.row[j]);
    }
    if(replies){ scroll_max=0; return; }
    scroll_max=scroll_y-pos+LOG_TOP;
    if(scroll_max<0) scroll_max=0;
    if(scroll_y>scroll_max) scroll_y=scroll_max;
    if(scroll_max){
        int h=bottom-LOG_TOP-8,thumb=h*h/(scroll_max+h);
        if(thumb<8) thumb=8;
        box(b,(Rect){307,LOG_TOP,2,h},1,0x605645);
        box(b,(Rect){307,LOG_TOP+(h-thumb)*(scroll_max-scroll_y)/scroll_max,2,thumb},1,ORANGE);
    }
}

static void reply_bar(Canvas b,int cy,int height)
{
    const Stamp *s=&stamps[CAP];
    if(!s->alpha){box(b,(Rect){10,cy-height/2,288,height},height/2,PAPER);return;}
    box(b,(Rect){26,cy-height/2,254,height},0,PAPER);
    for(int j=0;j<height;j++) for(int i=0;i<16;i++){
        int a=s->alpha[(2+j*29/height)*18+i];
        dot(b,10+i,cy-height/2+j,PAPER,a);
        dot(b,295-i,cy-height/2+j,PAPER,a);
    }
}

static void advance_stamp(Canvas b)
{
    const Stamp *s=&stamps[ADVANCE];
    if(!s->alpha){ring(b,297,218,10,2,ORANGE);return;}
    /* Inverse rotation, 8.8 fixed point. Only sample the 21px ring. */
    static const int turn[][2]={{256,0},{145,211},{-70,246},{-211,145},{-253,39},{-256,0}};
    int c=turn[indicator_frame][0], sn=turn[indicator_frame][1];
    for(int y=-10;y<=10;y++) for(int x=-10;x<=10;x++){
        int u=10+((x*c+y*sn+128)>>8);
        int v=10+((y*c-x*sn+128)>>8);
        if((unsigned)u<21 && (unsigned)v<21)
            dot(b,s->x+x,s->y+y,ORANGE,s->alpha[v*21+u]);
    }
    stamp(b,CENTRE,ORANGE,NULL);
}

static void log_render(Canvas b)
{
    lcd_assets(0);
    int replies=visible.mode==TOUCH_REPLIES;
    if(log_theme) touch_ui_dialogue_gradient(b);
    else box(b,(Rect){0,0,320,240},0,BROWN);
    log_history(b,replies?REPLY_TOP:207);
    log_edge(b);
    if(replies){
        box(b,(Rect){7,REPLY_TOP,306,137},5,0x211d15);
        for(int i=0;i<visible.count;i++){
            int cy=REPLY_TOP+(2*i+1)*(232-REPLY_TOP)/(2*visible.count);
            int chosen=i==visible.selected;
            if(chosen) reply_bar(b,cy,visible.count==5?24:29);
            label(b,32,cy,260,24,0,chosen?0x1b1b1b:PAPER,answers[i]);
        }
    }else if(log_ready) advance_stamp(b);
}
