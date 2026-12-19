/*  * ZAXXON MC-1000 - conversao homebrew CP 400 Color/CoCo ->
 * CCE MC-1000. Recriacao ORIGINAL das regras publicamente
 * descritas do classico Zaxxon (Sega, 1982; versao CoCo):
 * voo isometrico sobre a fortaleza, altitude mostrada pela
 * sombra, muros com abertura, tanques de combustivel que
 * reabastecem ao serem atingidos, torres, radares, silos e
 * setores espaciais contra avioes. Nenhuma ROM foi baixada;
 * nenhum codigo, desenho, percurso ou som do original foi
 * copiado. Sequencia 01 do conjunto "CP 400 - PL48 + MC 1000"
 * (mais de 16 KB: exige ROM B + PL48). CG6 CSS=0
 * (verde/amarelo/azul/vermelho: azul e o solo/ceu, vermelho
 * os tanques e o perigo, amarelo a nave e os tiros, verde a
 * grade do solo e as torres). Modo de jogo, desenho
 * incremental com save-under e pontos do solo rolando sem
 * apagar a tela, matriz direta pelo AY-3-8910 com reg7
 * reescrito a cada varredura, IRQ propria de 368 Hz sem
 * encadear a da ROM, entrada por quem comeca.
 * Credito: Preparado por Marcelo Coelho Silva.
 */
#include <stdint.h>
#include <string.h>
#include <arch/z80.h>

#define MOVE_RIGHT 1
#define MOVE_LEFT  2
#define MOVE_DOWN  4
#define MOVE_UP    8
#define MOVE_FIRE  16
#define COL0 0
#define COL1 1
#define COL2 2
#define COL3 3

static void plot(int x, int y, unsigned char c);
static void rect_fast(int x, int y, int w, int h, unsigned char c);
#asm
_plot:
    push ix
    ld ix,0
    add ix,sp
    ld a,(ix+4)         ; cor
    and 3
    ld (plot_c),a
    ld l,(ix+6)         ; y
    ld h,(ix+7)
    ld (plot_y),hl
    ld l,(ix+8)         ; x
    ld h,(ix+9)
    ld (plot_x),hl
    pop ix
plot_core:
    ld hl,(plot_x)
    ld a,h
    or a
    ret nz
    ld a,l
    cp 128
    ret nc
    ld hl,(plot_y)
    ld a,h
    or a
    ret nz
    ld a,l
    cp 192
    ret nc
    ; p = $8000 + y*32 + x/4
    ld h,0
    add hl,hl
    add hl,hl
    add hl,hl
    add hl,hl
    add hl,hl
    ld de,$8000
    add hl,de
    ld a,(plot_x)
    srl a
    srl a
    ld e,a
    ld d,0
    add hl,de
    ; shift = 6 - (x&3)*2 ; mascara = 3<<shift ; padrao = cor<<shift
    ld a,(plot_x)
    and 3
    add a,a
    ld b,a
    ld a,6
    sub b
    ld b,a
    ld a,3
    ld c,a
    ld a,(plot_c)
    inc b
plot_shift:
    dec b
    jr z,plot_done
    sla c
    sla a
    jr plot_shift
plot_done:
    ld b,a              ; padrao
    ld a,c
    cpl
    and (hl)
    or b
    ld (hl),a
    ret
plot_x: dw 0
plot_y: dw 0
plot_c: db 0

rect_set_pat:
    and 3
    ld b,a
    rlca
    rlca
    or b
    rlca
    rlca
    or b
    rlca
    rlca
    or b
    ld (rect_pat),a
    ret

; span_small: retangulo pequeno com y/h ja validos; recorta so x.
; Entrada: span_x (dw, com sinal), span_y/w/h (db), rect_pat.
span_small:
    ld hl,(span_x)
    bit 7,h
    jr z,span_xok
    ld a,(span_w)
    ld e,a
    ld d,0
    add hl,de
    bit 7,h
    ret nz
    ld a,h
    or l
    ret z
    ld a,l
    ld (span_w),a
    ld hl,0
    ld (span_x),hl
span_xok:
    ld a,(span_x)
    cp 128
    ret nc
    ld b,a
    ld a,(span_w)
    or a
    ret z
    add a,b
    cp 129
    jr c,span_wok
    ld a,128
    sub b
    ld (span_w),a
span_wok:
    ld a,(span_x)
    ld b,a
    ld a,(span_w)
    add a,b
    dec a
    ld (span_x2),a
    ld a,b
    srl a
    srl a
    ld (span_bx),a
    ld a,(span_x2)
    srl a
    srl a
    ld c,a
    ld a,(span_bx)
    ld b,a
    ld a,c
    sub b
    ld (span_n),a
    ld a,(span_x)
    and 3
    ld e,a
    ld d,0
    ld hl,span_m1tab
    add hl,de
    ld a,(hl)
    ld (rect_m1v),a
    ld a,(span_x2)
    and 3
    ld e,a
    ld d,0
    ld hl,span_m2tab
    add hl,de
    ld a,(hl)
    ld (rect_m2v),a
    ld a,(rect_m1v)
    ld b,a
    cpl
    ld (rect_nm1),a
    ld a,(rect_pat)
    and b
    ld (rect_pat1),a
    ld a,(rect_m2v)
    ld b,a
    cpl
    ld (rect_nm2),a
    ld a,(rect_pat)
    and b
    ld (rect_pat2),a
    ld a,(rect_m1v)
    ld b,a
    ld a,(rect_m2v)
    and b
    ld b,a
    cpl
    ld (rect_nm),a
    ld a,(rect_pat)
    and b
    ld (rect_patm),a
    ld a,(span_y)
    ld l,a
    ld h,0
    add hl,hl
    add hl,hl
    add hl,hl
    add hl,hl
    add hl,hl
    ld de,$8000
    add hl,de
    ld a,(span_bx)
    ld e,a
    ld d,0
    add hl,de
    ld a,(span_h)
    ld (span_rows),a
span_row:
    push hl
    ld a,(span_n)
    or a
    jr z,span_single
    ld a,(rect_nm1)
    and (hl)
    ld b,a
    ld a,(rect_pat1)
    or b
    ld (hl),a
    inc hl
    ld a,(span_n)
    dec a
    jr z,span_last
    ld b,a
    ld a,(rect_pat)
span_mid:
    ld (hl),a
    inc hl
    djnz span_mid
span_last:
    ld a,(rect_nm2)
    and (hl)
    ld b,a
    ld a,(rect_pat2)
    or b
    ld (hl),a
    jr span_next
span_single:
    ld a,(rect_nm)
    and (hl)
    ld b,a
    ld a,(rect_patm)
    or b
    ld (hl),a
span_next:
    pop hl
    ld de,32
    add hl,de
    ld a,(span_rows)
    dec a
    ld (span_rows),a
    jr nz,span_row
    ret
rect_pat: db 0
rect_pat1: db 0
rect_pat2: db 0
rect_patm: db 0
rect_m1v: db 0
rect_m2v: db 0
rect_nm1: db 0
rect_nm2: db 0
rect_nm: db 0
span_m1tab: db $FF,$3F,$0F,$03
span_m2tab: db $C0,$F0,$FC,$FF
span_x: dw 0
span_y: db 0
span_w: db 0
span_h: db 0
span_bx: db 0
span_x2: db 0
span_n: db 0
span_rows: db 0

_rect_fast:
    push ix
    ld ix,0
    add ix,sp
    ld a,(ix+4)
    call rect_set_pat
    ld a,(ix+6)
    ld (span_h),a
    ld a,(ix+8)
    ld (span_w),a
    ld a,(ix+10)
    ld (span_y),a
    ld l,(ix+12)
    ld h,(ix+13)
    ld (span_x),hl
    pop ix
    jp span_small
#endasm
#asm
_blit_sprite:
    push ix
    ld ix,0
    add ix,sp
    ld a,(ix+4)         ; mirror
    ld (bs_mirror),a
    ld l,(ix+6)         ; spr
    ld h,(ix+7)
    ld (bs_spr),hl
    ld a,(ix+8)         ; h
    ld (bs_h),a
    ld a,(ix+10)        ; wb
    ld (bs_wb),a
    ld l,(ix+12)        ; y
    ld h,0
    add hl,hl
    add hl,hl
    add hl,hl
    add hl,hl
    add hl,hl
    ld de,$8000
    add hl,de
    ld a,(ix+14)        ; x
    ld b,a
    srl a
    srl a
    ld e,a
    ld d,0
    add hl,de
    ld (bs_dst),hl
    ld a,b
    and 3
    add a,a
    ld (bs_shift),a
    pop ix
bs_row:
    xor a
    ld (bs_pm),a
    ld (bs_pd),a
    ld (bs_col),a
bs_col_loop:
    xor a
    ld (bs_m),a
    ld (bs_d),a
    ld a,(bs_col)
    ld b,a
    ld a,(bs_wb)
    cp b
    jr z,bs_have
    jr c,bs_have
    ld a,(bs_mirror)
    or a
    jr z,bs_idx_ok
    ld a,(bs_wb)
    dec a
    sub b
    ld b,a
bs_idx_ok:
    ld a,b
    add a,a
    ld e,a
    ld d,0
    ld hl,(bs_spr)
    add hl,de
    ld a,(hl)
    ld (bs_m),a
    inc hl
    ld a,(hl)
    ld (bs_d),a
    ld a,(bs_mirror)
    or a
    jr z,bs_have
    ld a,(bs_m)
    call bs_mirror_byte
    ld (bs_m),a
    ld a,(bs_d)
    call bs_mirror_byte
    ld (bs_d),a
bs_have:
    ld a,(bs_shift)
    or a
    jr z,bs_noshift
    ld b,a
    ld a,(bs_m)
    call bs_shr
    ld c,a
    ld a,(bs_shift)
    ld b,a
    ld a,8
    sub b
    ld b,a
    ld a,(bs_pm)
    call bs_shl
    or c
    ld (bs_om),a
    ld a,(bs_shift)
    ld b,a
    ld a,(bs_d)
    call bs_shr
    ld c,a
    ld a,(bs_shift)
    ld b,a
    ld a,8
    sub b
    ld b,a
    ld a,(bs_pd)
    call bs_shl
    or c
    ld (bs_od),a
    jr bs_write
bs_noshift:
    ld a,(bs_m)
    ld (bs_om),a
    ld a,(bs_d)
    ld (bs_od),a
bs_write:
    ld a,(bs_om)
    or a
    jr z,bs_next
    ld hl,(bs_dst)
    ld a,(bs_col)
    ld e,a
    ld d,0
    add hl,de
    ld a,(bs_om)
    cpl
    and (hl)
    ld b,a
    ld a,(bs_od)
    or b
    ld (hl),a
bs_next:
    ld a,(bs_m)
    ld (bs_pm),a
    ld a,(bs_d)
    ld (bs_pd),a
    ld a,(bs_col)
    inc a
    ld (bs_col),a
    ld b,a
    ld a,(bs_wb)
    cp b
    jp nc,bs_col_loop
    ld hl,(bs_spr)
    ld a,(bs_wb)
    add a,a
    ld e,a
    ld d,0
    add hl,de
    ld (bs_spr),hl
    ld hl,(bs_dst)
    ld de,32
    add hl,de
    ld (bs_dst),hl
    ld a,(bs_h)
    dec a
    ld (bs_h),a
    jp nz,bs_row
    ret
bs_mirror_byte:
    ld b,a
    srl a
    srl a
    and $33
    ld c,a
    ld a,b
    sla a
    sla a
    and $CC
    or c
    rlca
    rlca
    rlca
    rlca
    ret
bs_shr:
    srl a
    djnz bs_shr
    ret
bs_shl:
    sla a
    djnz bs_shl
    ret
bs_dst: dw 0
bs_spr: dw 0
bs_wb: db 0
bs_h: db 0
bs_shift: db 0
bs_mirror: db 0
bs_col: db 0
bs_m: db 0
bs_d: db 0
bs_pm: db 0
bs_pd: db 0
bs_om: db 0
bs_od: db 0
#endasm

struct glyph { char ch; unsigned char rows[5]; };
static const struct glyph font[] = {
 {' ',{0,0,0,0,0}},{'0',{7,5,5,5,7}},{'1',{2,6,2,2,7}},
 {'2',{7,1,7,4,7}},{'3',{7,1,3,1,7}},{'4',{5,5,7,1,1}},
 {'5',{7,4,7,1,7}},{'6',{7,4,7,5,7}},{'7',{7,1,2,2,2}},
 {'8',{7,5,7,5,7}},{'9',{7,5,7,1,7}},{'A',{2,5,7,5,5}},
 {'B',{6,5,6,5,6}},{'C',{3,4,4,4,3}},{'D',{6,5,5,5,6}},
 {'E',{7,4,6,4,7}},{'F',{7,4,6,4,4}},{'G',{3,4,5,5,3}},
 {'H',{5,5,7,5,5}},{'I',{7,2,2,2,7}},{'J',{7,1,1,5,2}},
 {'K',{5,5,6,5,5}},{'L',{4,4,4,4,7}},{'M',{5,7,7,5,5}},
 {'N',{5,7,7,7,5}},{'O',{2,5,5,5,2}},{'P',{6,5,6,4,4}},
 {'Q',{2,5,5,6,3}},{'R',{6,5,6,5,5}},{'S',{3,4,2,1,6}},
 {'T',{7,2,2,2,2}},{'U',{5,5,5,5,7}},{'V',{5,5,5,5,2}},
 {'W',{5,5,7,7,5}},{'X',{5,5,2,5,5}},{'Y',{5,5,2,2,2}},
 {'Z',{7,1,2,4,7}},{'-',{0,0,7,0,0}},{'!',{2,2,2,0,2}},
 {':',{0,2,0,2,0}},{'.',{0,0,0,0,2}},{'/',{1,1,2,4,4}},
 {'+',{0,2,7,2,0}},{'?',{7,1,3,0,2}},{'%',{5,1,2,4,5}},
 {'(',{1,2,2,2,1}},{')',{4,2,2,2,4}},{'=',{0,7,0,7,0}},
 {'*',{5,2,5,0,0}},{'<',{1,2,4,2,1}},{'>',{4,2,1,2,4}},
 {0,{0,0,0,0,0}}
};
static void draw_text(int x,int y,const char *s,unsigned char c,int scale){
 int r,col; const struct glyph *g;
 for(;*s;s++){ g=font; while(g->ch && g->ch!=*s) g++;
  for(r=0;r<5;r++) for(col=0;col<3;col++)
   if(g->rows[r]&(4>>col)){
    if(scale==1) plot(x+col,y+r,c);
    else rect_fast(x+col*scale,y+r*scale,scale,scale,c);
   }
  x+=4*scale; }
}
static int text_w(const char *s,int scale){ return (int)strlen(s)*4*scale-scale; }
static void draw_text_c(int y,const char *s,unsigned char c,int scale){
 draw_text((128-text_w(s,scale))/2,y,s,c,scale); }
static void draw_num(int x,int y,unsigned int v,int digits,unsigned char c){
 char buf[7]; int i;
 for(i=digits-1;i>=0;i--){ buf[i]=(char)('0'+v%10); v/=10; }
 buf[digits]=0; draw_text(x,y,buf,c,1); }
static void fill_screen(unsigned char c){
 unsigned char pat=(unsigned char)(c|(c<<2)|(c<<4)|(c<<6));
 memset((void*)0x8000,pat,6144); }
static void draw_line(int x0,int y0,int x1,int y1,unsigned char c){
 int dx,dy,sx,sy,err,e2;
 if(x0==x1){ int y=y0<y1?y0:y1; int h=y0<y1?y1-y0:y0-y1;
  rect_fast(x0,y,1,h+1,c); return; }
 if(y0==y1){ int x=x0<x1?x0:x1; int w=x0<x1?x1-x0:x0-x1;
  rect_fast(x,y0,w+1,1,c); return; }
 dx=x1-x0; if(dx<0)dx=-dx; dy=y1-y0; if(dy<0)dy=-dy;
 sx=1; if(x0>x1)sx=-1; sy=1; if(y0>y1)sy=-1;
 err=dx-dy;
 for(;;){ plot(x0,y0,c);
  if(x0==x1){ if(y0==y1) break; }
  e2=err*2;
  if(e2>-dy){ err-=dy; x0+=sx; }
  if(e2<dx){ err+=dx; y0+=sy; } }
}
static void draw_box(int x,int y,int w,int h,unsigned char c){
 rect_fast(x,y,w,1,c); rect_fast(x,y+h-1,w,1,c);
 rect_fast(x,y,1,h,c); rect_fast(x+w-1,y,1,h,c); }
/* sprite por mapa de caracteres: '.' transparente, '0'..'3' cores */
static void draw_map(int x,int y,const char *const *rows,int h,int mirror){
 int r,col,w; const char *row;
 for(r=0;r<h;r++){ row=rows[r]; w=(int)strlen(row);
  for(col=0;col<w;col++){ char ch=row[mirror?w-1-col:col];
   if(ch>='0'){ if(ch<='3') plot(x+col,y+r,(unsigned char)(ch-'0')); } } }
}
/* save-under generico: 16 slots de ate 20x48 px */
#define NSAVE 16
static unsigned char save_mem[NSAVE*240];
static unsigned char save_bx[NSAVE],save_y[NSAVE],save_h[NSAVE],save_on[NSAVE];
static void save_under(int slot,int x,int y,int w,int h){
 int bx=x>>2,r; unsigned char *dst=save_mem+slot*240;
 const unsigned char *src;
 if(x<0)x=0; if(y<0)y=0; if(y+h>192)h=192-y;
 save_bx[slot]=(unsigned char)bx; save_y[slot]=(unsigned char)y;
 save_h[slot]=(unsigned char)h; save_on[slot]=1;
 src=(const unsigned char*)(0x8000+y*32+bx);
 for(r=0;r<h;r++){ memcpy(dst,src,5); dst+=5; src+=32; }
 (void)w;
}
static void restore_under(int slot){
 int r; unsigned char *dst; const unsigned char *src;
 if(!save_on[slot]) return;
 dst=(unsigned char*)(0x8000+save_y[slot]*32+save_bx[slot]);
 src=save_mem+slot*240;
 for(r=0;r<save_h[slot];r++){ memcpy(dst,src,5); dst+=32; src+=5; }
 save_on[slot]=0;
}
static void clear_saves(void){ int i; for(i=0;i<NSAVE;i++) save_on[i]=0; }

#define AY_MIXER 0x5C
static unsigned char scan_line(unsigned char latch){
 z80_outp(0x20,7); z80_outp(0x60,AY_MIXER);
 z80_outp(0x20,14); z80_outp(0x60,latch);
 z80_outp(0x20,15);
 return (unsigned char)~z80_inp(0x40);
}
int control_joystick_mode;
static int input_fire_joy,input_fire_key;
static int read_input(void){
 int input=0,i; unsigned char y1=scan_line(0xFD);
 static const unsigned char keys[4][3]={
  {0x7F,0x02,MOVE_LEFT},{0xFE,0x04,MOVE_RIGHT},
  {0xDF,0x02,MOVE_FIRE},{0xEF,0x08,MOVE_FIRE}};
 if(y1&0x02) input|=MOVE_UP;
 if(y1&0x04) input|=control_joystick_mode?MOVE_DOWN:MOVE_UP;
 if(y1&0x01) input|=MOVE_DOWN;
 if(y1&0x08) input|=MOVE_LEFT;
 if(y1&0x10) input|=MOVE_RIGHT;
 input_fire_joy=(y1&0x20)!=0;
 if(input_fire_joy) input|=MOVE_FIRE;
 input_fire_key=0;
 for(i=0;i<4;i++) if(scan_line(keys[i][0])&keys[i][1]){
  input|=keys[i][2];
  if(keys[i][2]==MOVE_FIRE) input_fire_key=1; }
 return input;
}
volatile unsigned int ticks;
static unsigned int next_frame;
extern void tick_isr(void);
#asm
_tick_isr:
    push hl
    ld hl,(_ticks)
    inc hl
    ld (_ticks),hl
    pop hl
    ei
    reti
#endasm
static void frame_wait(void){
 unsigned int guard=0;
 next_frame+=12;
 if((int)(ticks-next_frame)>12) next_frame=ticks;
 while((int)(ticks-next_frame)<0){
  if(++guard>20000U){ next_frame=ticks; break; } }
}
static void ay_write(unsigned char reg,unsigned char val){
 z80_outp(0x20,reg); z80_outp(0x60,val); }
static void ay_tone(int chan,int period,int vol){
 ay_write((unsigned char)(chan*2),(unsigned char)(period&0xFF));
 ay_write((unsigned char)(chan*2+1),(unsigned char)((period>>8)&0x0F));
 ay_write((unsigned char)(8+chan),(unsigned char)vol); }
static void ay_noise(int period,int vol){
 ay_write(6,(unsigned char)(period&0x1F));
 ay_write(10,(unsigned char)vol); }
static void ay_init(void){
 ay_write(7,AY_MIXER); ay_tone(0,0,0); ay_tone(1,0,0);
 ay_tone(2,0,0); ay_noise(16,0); }
static void sound_off(void){ ay_tone(0,0,0); ay_tone(1,0,0); ay_noise(16,0); }
/* efeitos genericos no canal A + ruido C */
static int sfx_frames,sfx_kind;
static void sfx_start(int kind){
 sfx_kind=kind;
 if(kind==1)sfx_frames=10; else if(kind==2)sfx_frames=30;
 else if(kind==3)sfx_frames=12; else if(kind==4)sfx_frames=44;
 else if(kind==5)sfx_frames=8; else if(kind==6)sfx_frames=64;
 else if(kind==7)sfx_frames=14; else sfx_frames=20;
}
static void sfx_tick(int dt){
 if(sfx_frames<=0) return;
 sfx_frames-=dt;
 if(sfx_frames<=0){ ay_tone(0,0,0); ay_noise(16,0); }
 else if(sfx_kind==1) ay_tone(0,60+sfx_frames*18,10);
 else if(sfx_kind==2) ay_tone(0,191-((30-sfx_frames)/8)*32,11);
 else if(sfx_kind==3) ay_tone(0,500-sfx_frames*20,11);
 else if(sfx_kind==4) ay_tone(0,100+(44-sfx_frames)*14,12);
 else if(sfx_kind==5){ ay_tone(0,700,12); ay_noise(4,8); }
 else if(sfx_kind==6) ay_tone(0,255-((64-sfx_frames)/12)*36,11);
 else if(sfx_kind==7) ay_noise(6,10);
 else ay_tone(0,300-sfx_frames*8,11);
}
/* musica: tabela de periodos (0=pausa), 2 canais, passo por N quadros */
static const unsigned int *mus_a,*mus_b;
static int mus_len,mus_pos,mus_step,mus_timer,mus_on;
static void music_start(const unsigned int *a,const unsigned int *b,
                        int len,int step){
 mus_a=a; mus_b=b; mus_len=len; mus_pos=0; mus_step=step;
 mus_timer=0; mus_on=1; }
static void music_stop(void){ mus_on=0; ay_tone(1,0,0); }
static void music_tick(void){
 int pa,pb;
 if(!mus_on) return;
 if(--mus_timer>0) return;
 mus_timer=mus_step;
 pa=(int)mus_a[mus_pos]; pb=(int)mus_b[mus_pos];
 if(sfx_frames<=0) ay_tone(0,pa,pa?8:0);
 ay_tone(1,pb,pb?7:0);
 mus_pos++; if(mus_pos>=mus_len) mus_pos=0;
}
unsigned int score;
int lives,level_no;
static unsigned int hi_score;
static int rng_state=1;
static int rnd(int n){
 rng_state=rng_state*1103515245+12345;
 return (int)(((unsigned int)rng_state>>16)%(unsigned int)n); }
static int overlap(int ax,int ay,int aw,int ah,int bx,int by,int bw,int bh){
 if(ax+aw<=bx) return 0; if(bx+bw<=ax) return 0;
 if(ay+ah<=by) return 0; if(by+bh<=ay) return 0; return 1; }
static int clampi(int v,int lo,int hi){ if(v<lo)return lo; if(v>hi)return hi; return v; }
#define MC_PLAY    ((volatile unsigned char *)0x0104)
#define MC_PLAYMX  ((volatile unsigned char *)0x0105)
#define MC_HEAD    ((volatile unsigned char *)0x0106)
#define MC_RCRDPT  ((volatile unsigned int *)0x0109)
#define MC_RECORD  ((volatile unsigned char *)0x010B)
#define MC_KEY0    ((volatile unsigned char *)0x011B)
#define MC_JOB     ((volatile unsigned char *)0x0120)
#define MC_SCOREA  ((volatile unsigned char *)0x0123)
#define MC_SCOREB  ((volatile unsigned char *)0x0124)
#define MC_SHAPE0  ((volatile unsigned char *)0x0125)
#define MC_JOBM    ((volatile unsigned char *)0x0130)
#define MC_DSNAM   ((volatile unsigned int *)0x0163)
#define MC_DENAM   ((volatile unsigned int *)0x0165)
static void mirror_score(void){
 *MC_SCOREA=(unsigned char)((score/100)&0xFF);
 *MC_SCOREB=(unsigned char)(((score/100)>>8)&0xFF); }
static void add_score(unsigned int pts){ score+=pts; mirror_score(); }
static void gaming_mode_init(void){
 int i; volatile unsigned char *page=(volatile unsigned char*)0x0100;
 for(i=0;i<256;i++) page[i]=0xFF;
 *MC_PLAY=0x01; *MC_PLAYMX=0x01; *MC_HEAD=0x00;
 *MC_RCRDPT=0x010B;
 for(i=0;i<16;i++) MC_RECORD[i]=0;
 for(i=0;i<4;i++) MC_KEY0[i]=0xFF;
 *MC_JOB=0xC9; *MC_SCOREA=0; *MC_SCOREB=0;
 *MC_SHAPE0=0xFF; *MC_JOBM=0xC9;
 page[0x39]=0; page[0x42]=0; page[0x4B]=0; page[0x5E]=0;
 *MC_DSNAM=0x8000; *MC_DENAM=0x8200;
}
static void game_title(void);
static void game_play(void);
static void game_over(void);
int main(void){
 hi_score=0;
 __asm__("\tdi\n");
 gaming_mode_init();
 z80_outp(0x80,0x98);
 ay_init();
 *(unsigned char*)0x0038=0xC3;
 *(unsigned int*)0x0039=(unsigned int)tick_isr;
 ticks=0; next_frame=0;
 __asm__("\tei\n");
 for(;;){
  game_title();
  rng_state=(int)ticks|1;
  game_play();
  music_stop(); sound_off();
  if(score>hi_score) hi_score=score;
  mirror_score();
  game_over();
 }
 return 0;
}
/* espera fogo no titulo; define modo de entrada */
static void wait_start(void){
 int input,prev=0xFFFF;
 for(;;){
  input=read_input();
  if(input&MOVE_FIRE){ if(!(prev&MOVE_FIRE)){
   control_joystick_mode=input_fire_joy && !input_fire_key;
   return; } }
  prev=input; music_tick(); sfx_tick(1); frame_wait();
 }
}
static void wait_fire(void){
 int input,prev=0xFFFF;
 for(;;){
  input=read_input();
  if(input&MOVE_FIRE){ if(!(prev&MOVE_FIRE)) return; }
  prev=input; music_tick(); sfx_tick(1); frame_wait();
 }
}

static const unsigned int mus_zax_a[58]={214,0,170,0,143,0,170,0,127,0,143,0,170,0,214,0,190,0,160,0,127,0,160,0,143,0,0,0,0,170,0,0,0,214,0,170,0,143,0,170,0,127,0,143,0,160,0,190,0,170,0,0,0,0,0,0,0,0};
static const unsigned int mus_zax_b[58]={855,0,1141,0,855,0,1141,0,1281,0,855,0,1281,0,855,0,1141,0,762,0,1141,0,762,0,855,0,0,0,0,855,0,1141,0,855,0,1141,0,1281,0,855,0,1281,0,855,0,1141,0,0,0,0,855,0,0,0,0,855,0,1141};
#define MUS_ZAX_LEN 58
/* percurso original: 8 setores x 88 posicoes (tipo,pista,altura)
   1 combustivel 2 torre 3 muro 4 radar 5 aviao 6 silo */
static const unsigned char course_data[8][88][3]={
 {{0,0,0},{0,0,0},{0,0,0},{0,0,0},{1,8,2},{2,4,2},{1,1,2},{6,1,0},{3,5,2},{1,7,0},{2,6,2},{0,0,3},{1,4,2},{0,0,4},{3,4,3},{3,7,4},{1,1,2},{0,6,3},{0,1,4},{2,3,1},{1,8,5},{6,2,1},{4,8,5},{3,4,0},{4,0,0},{4,8,5},{3,5,2},{0,0,4},{2,8,5},{2,0,5},{4,0,3},{3,7,3},{0,6,2},{3,0,3},{2,4,5},{4,2,2},{3,4,1},{4,3,5},{2,5,2},{4,6,1},{2,2,3},{4,7,5},{4,7,2},{2,5,2},{4,0,1},{2,2,4},{3,0,2},{0,7,5},{2,5,5},{0,8,1},{2,0,3},{3,3,3},{1,6,4},{6,0,1},{6,4,1},{3,5,1},{6,4,5},{6,0,4},{0,2,3},{2,6,0},{0,0,1},{1,3,0},{3,1,5},{6,2,1},{3,0,3},{4,5,5},{6,0,4},{4,4,5},{6,0,5},{2,2,4},{1,3,1},{1,1,3},{0,3,2},{2,1,5},{1,2,3},{3,2,3},{1,2,1},{2,3,5},{2,1,3},{0,8,2},{2,1,2},{1,6,3},{1,6,0},{0,6,3},{3,8,5},{0,2,0},{3,5,1},{2,6,0}},
 {{0,0,0},{0,0,0},{0,0,0},{0,0,0},{4,2,3},{3,1,5},{4,2,0},{2,8,3},{3,8,0},{0,2,5},{2,4,0},{1,7,2},{0,6,5},{4,5,2},{0,6,0},{1,2,0},{2,2,3},{3,4,5},{0,4,1},{4,7,0},{6,0,0},{6,7,1},{0,1,4},{2,5,4},{2,0,1},{0,4,3},{0,3,3},{0,2,4},{3,5,5},{0,2,0},{0,4,5},{6,4,5},{0,6,1},{3,8,1},{0,4,2},{0,4,5},{2,7,4},{3,6,4},{3,8,4},{0,1,2},{0,4,3},{0,6,2},{0,3,2},{0,4,4},{0,5,2},{6,7,1},{6,0,0},{0,7,4},{0,8,5},{0,7,0},{0,4,0},{2,7,4},{3,7,1},{0,3,3},{2,3,0},{2,1,3},{0,8,0},{2,7,4},{2,8,3},{1,0,3},{2,8,3},{4,0,5},{3,1,4},{2,4,0},{0,1,5},{2,6,5},{2,2,3},{6,4,1},{0,1,2},{4,3,0},{1,6,1},{1,6,0},{4,3,1},{0,8,5},{0,1,2},{0,2,0},{0,5,4},{2,1,4},{2,4,0},{0,3,1},{0,8,3},{2,1,4},{0,3,0},{1,2,5},{4,7,1},{3,5,4},{1,8,0},{2,3,2}},
 {{0,0,0},{0,0,0},{0,0,0},{0,0,0},{5,5,4},{5,6,4},{5,8,3},{1,1,0},{5,3,0},{5,3,3},{0,0,5},{5,4,5},{5,7,1},{5,0,3},{1,6,4},{5,0,0},{5,1,4},{0,1,5},{5,4,3},{0,3,2},{5,6,4},{0,8,5},{5,5,5},{5,2,1},{1,3,3},{5,3,5},{0,6,5},{0,8,4},{5,8,1},{5,2,2},{5,7,1},{5,4,5},{5,2,4},{5,8,3},{1,5,1},{0,8,4},{5,6,2},{5,5,3},{5,5,4},{1,0,2},{5,1,4},{1,2,4},{5,4,2},{5,5,2},{1,1,2},{0,8,1},{1,1,5},{0,6,1},{0,0,1},{5,1,0},{5,1,5},{5,5,5},{5,2,1},{5,7,3},{5,3,5},{5,3,3},{0,3,0},{1,3,2},{1,8,5},{0,1,3},{5,0,3},{0,7,1},{5,8,1},{5,7,1},{5,0,4},{1,5,3},{5,0,5},{0,4,2},{5,5,2},{5,8,1},{0,2,1},{0,1,4},{1,0,2},{5,4,4},{5,2,2},{1,1,1},{1,1,1},{1,5,0},{5,3,5},{1,5,5},{5,8,1},{5,2,2},{5,4,1},{1,5,4},{5,5,3},{0,5,2},{5,0,1},{0,1,5}},
 {{0,0,0},{0,0,0},{0,0,0},{0,0,0},{1,0,5},{3,4,2},{0,2,5},{4,6,2},{6,2,3},{4,3,4},{4,1,4},{0,3,2},{0,1,1},{1,2,3},{2,7,4},{0,5,1},{6,4,5},{3,5,3},{4,3,5},{0,3,1},{3,2,2},{2,1,2},{4,1,2},{2,4,3},{6,6,2},{2,8,4},{0,0,2},{0,7,3},{2,6,5},{6,1,1},{2,5,5},{0,7,3},{0,8,0},{3,1,0},{2,2,4},{0,6,0},{0,6,1},{3,2,3},{2,7,3},{6,6,4},{2,8,3},{0,4,2},{2,3,5},{3,6,3},{2,3,0},{2,0,1},{4,3,0},{0,2,1},{4,2,0},{0,3,4},{2,7,1},{2,3,4},{3,5,4},{2,7,0},{4,2,2},{0,5,4},{3,2,5},{2,3,3},{3,6,3},{0,8,1},{0,1,2},{1,3,2},{1,1,5},{2,4,3},{2,8,3},{0,4,5},{0,8,3},{1,1,3},{0,1,3},{0,2,2},{3,7,3},{4,7,2},{2,2,1},{2,2,4},{4,2,5},{3,6,4},{2,0,1},{0,5,2},{2,7,4},{2,2,1},{3,4,0},{0,5,2},{0,3,5},{2,0,4},{0,4,0},{0,1,5},{2,3,3},{1,6,4}},
 {{0,0,0},{0,0,0},{0,0,0},{0,0,0},{0,7,3},{2,6,1},{0,5,4},{0,2,3},{0,6,0},{2,1,4},{4,0,1},{2,3,5},{2,8,2},{0,6,1},{0,4,0},{2,0,2},{2,5,1},{1,3,0},{0,5,1},{0,6,4},{0,3,2},{0,3,1},{3,6,2},{2,7,1},{4,4,4},{3,7,3},{0,8,2},{0,5,1},{2,8,5},{3,1,1},{0,3,3},{4,4,4},{2,6,5},{2,4,0},{0,2,0},{2,2,0},{3,0,5},{4,8,5},{4,5,4},{2,7,0},{0,0,3},{4,8,3},{1,5,4},{0,6,2},{4,1,1},{2,1,3},{3,3,3},{4,6,2},{1,7,0},{0,6,2},{4,7,3},{0,3,0},{1,3,3},{4,3,5},{0,5,3},{4,4,3},{0,2,0},{2,2,3},{1,4,4},{3,0,5},{4,1,4},{1,6,4},{0,1,3},{3,0,4},{2,5,5},{0,6,1},{3,7,4},{0,6,2},{4,0,2},{4,6,4},{3,4,2},{4,6,0},{2,8,2},{3,6,2},{0,6,0},{4,6,0},{0,5,5},{4,7,0},{6,0,4},{6,4,1},{0,5,2},{0,3,3},{0,7,4},{2,7,0},{2,8,2},{4,8,2},{2,3,0},{2,0,5}},
 {{0,0,0},{0,0,0},{0,0,0},{0,0,0},{1,3,3},{5,3,1},{5,6,4},{0,6,4},{5,2,5},{5,2,1},{5,4,5},{0,8,0},{0,3,1},{0,6,5},{1,6,5},{5,2,1},{5,7,5},{5,3,4},{5,2,2},{5,4,0},{5,7,4},{5,3,1},{0,4,0},{5,4,4},{5,1,1},{1,0,5},{5,4,1},{5,6,5},{1,1,5},{1,8,4},{1,5,1},{0,3,2},{5,7,0},{5,5,0},{5,4,5},{5,5,1},{5,7,2},{5,1,4},{1,1,3},{5,0,4},{5,6,0},{5,6,1},{1,5,4},{5,6,0},{1,8,1},{1,4,4},{1,2,5},{0,6,5},{0,6,0},{0,0,4},{5,1,5},{5,2,3},{5,5,3},{0,1,0},{5,3,2},{5,2,2},{0,7,1},{1,6,4},{5,6,4},{5,5,0},{0,5,1},{5,0,3},{0,0,2},{5,8,3},{1,5,0},{0,8,3},{1,3,4},{5,4,4},{5,5,5},{0,5,1},{1,2,0},{0,1,2},{5,7,4},{1,2,0},{5,8,2},{5,7,3},{5,0,2},{1,7,2},{5,3,1},{0,7,3},{5,3,1},{5,4,1},{0,3,5},{1,0,0},{1,2,4},{5,3,1},{5,2,1},{5,3,3}},
 {{0,0,0},{0,0,0},{0,0,0},{0,0,0},{2,3,4},{0,5,0},{4,7,5},{2,6,0},{0,6,0},{2,5,4},{0,5,2},{1,2,5},{0,7,5},{6,6,2},{0,8,0},{4,2,5},{4,8,3},{2,5,2},{1,6,2},{1,0,3},{6,6,5},{4,0,2},{2,6,5},{0,3,1},{1,3,2},{2,5,5},{0,2,0},{1,7,1},{0,2,2},{3,4,0},{3,3,1},{0,2,2},{4,2,0},{3,8,1},{2,3,2},{6,6,2},{2,6,0},{2,4,2},{1,8,5},{0,2,5},{6,5,5},{0,8,2},{6,3,5},{2,4,1},{2,0,0},{1,7,1},{6,3,1},{1,3,2},{1,7,4},{2,2,4},{4,5,3},{0,0,2},{1,8,1},{4,4,4},{1,2,4},{3,5,1},{1,1,2},{0,0,4},{4,6,4},{0,1,3},{3,8,4},{0,6,2},{6,1,0},{1,5,1},{4,4,0},{4,1,0},{0,1,1},{4,6,5},{3,7,0},{6,8,5},{2,8,5},{6,0,4},{2,3,4},{0,1,2},{0,7,2},{4,6,5},{0,3,4},{0,4,0},{1,7,1},{4,0,1},{1,6,3},{6,3,5},{1,3,5},{0,5,0},{3,2,3},{3,3,1},{4,7,2},{1,2,5}},
 {{0,0,0},{0,0,0},{0,0,0},{0,0,0},{3,0,3},{0,7,5},{1,1,4},{2,1,4},{4,4,0},{2,4,2},{6,6,1},{6,0,5},{0,2,2},{1,5,1},{4,5,2},{4,7,1},{0,6,5},{2,0,0},{1,5,3},{4,4,5},{0,6,1},{2,6,3},{3,4,0},{3,0,1},{6,7,0},{2,4,5},{0,7,0},{1,0,3},{6,3,3},{0,4,4},{4,6,0},{3,5,5},{6,4,1},{4,3,3},{0,3,1},{3,5,2},{1,8,3},{1,0,1},{1,4,3},{6,3,4},{0,1,3},{3,4,3},{3,5,0},{3,7,0},{4,2,0},{3,4,0},{1,1,5},{6,6,5},{0,6,3},{4,2,2},{4,6,2},{3,4,4},{1,4,4},{6,6,2},{1,6,5},{2,0,3},{1,6,5},{3,6,2},{4,7,0},{3,0,2},{3,8,4},{3,2,4},{1,6,1},{0,8,4},{3,7,1},{0,3,0},{4,1,1},{6,8,4},{4,4,2},{2,0,3},{0,4,5},{2,4,3},{2,3,1},{1,7,5},{3,1,3},{4,3,2},{1,8,5},{2,7,1},{4,5,3},{4,6,2},{2,0,3},{3,7,5},{1,6,5},{2,8,1},{2,5,0},{2,8,0},{3,2,2},{2,5,0}},
};
static const char *const sector_names[8]={
 "FORTALEZA UM","MURALHA NORTE","ESPACO ABERTO","BASE DO RIO",
 "FORTALEZA DOIS","CEU INIMIGO","MURALHA FINAL","NUCLEO ZAXXON"};

/* ZAXXON MC-1000 - jogo (motor comum acima) */
int ship_x,ship_y,ship_alt,fuel,kills_count,shots_count,deaths_count;
int sector_no,dist_count,walls_passed,objects_hit;
#define MAXOBJ 10
#define MAXSHOT 4
int obj_type[MAXOBJ],obj_lane[MAXOBJ],obj_alt[MAXOBJ];
int obj_z[MAXOBJ],obj_on[MAXOBJ],obj_hp[MAXOBJ];
static int shot_x[MAXSHOT],shot_y[MAXSHOT],shot_alt[MAXSHOT],shot_on[MAXSHOT];
static int eshot_x[4],eshot_y[4],eshot_on[4];
static int course_pos,spawn_timer,frame_no,invuln,fire_cool,ground_off;
static int dot_x[40],dot_y[40];
static const char *const spr_ship[10]={
 ".....11.....","....1111....","....1331....","...133331...","..11111111..",
 ".1111111111.","111.1111.111","11..1111..11","....1..1....","...11..11..."};
static const char *const spr_tank[10]={
 "..333333..",".33333333.","3331111333","3331111333","3333333333",
 ".33333333.","..333333..",".33....33.","33......33",".........."};
static const char *const spr_turret[12]={
 "....11....","...1111...","..111111..",".11111111.","1111331111",
 "1111331111",".11111111.","..000000..",".00000000.","0000000000",
 "00......00",".........."};
static const char *const spr_radar[14]={
 ".11111111.","111....111","11..11..11","1...11...1","11..11..11",
 "111....111",".11111111.","....11....","....11....","...1111...",
 "..111111..","..000000..",".00000000.",".........."};
static const char *const spr_plane[10]={
 ".....33.....","....3333....","....3003....","...333333...","..33333333..",
 ".3333333333.","333.3333.333","33..3333..33","....3..3....","...33..33..."};
static const char *const spr_silo[12]={
 "....33....","...3333...","...3003...","..333333..","..333333..",
 ".33333333.",".33333333.","3333333333","3333333333","0000000000",
 "00......00",".........."};
/* projecao isometrica simplificada: pista 0..8, z 0..100 (longe) */
static int obj_screen_x(int lane,int z){
 return 8+lane*9+(100-z)*0+(z*3)/4;
}
static int obj_screen_y(int lane,int z,int alt){
 return 150-(z*11)/10-lane*2-alt*7;
}
static int ship_lane(void){ return clampi((ship_x-8)/9,0,8); }
static void draw_hud(void){
 rect_fast(0,0,128,16,COL2);
 draw_text(2,2,"PONTOS",COL0,1); draw_num(28,2,score,5,COL1);
 draw_text(56,2,"VIDAS",COL0,1); draw_num(80,2,(unsigned int)lives,1,COL1);
 draw_text(90,2,"SETOR",COL0,1);
 draw_num(112,2,(unsigned int)(sector_no+1),1,COL1);
 draw_text(2,9,"COMB",COL0,1);
 rect_fast(22,9,50,5,COL3);
 rect_fast(22,9,clampi(fuel/2,0,50),5,fuel<25?COL3:COL0);
 draw_text(78,9,"ALT",COL0,1);
 rect_fast(94,9,30,5,COL3);
 rect_fast(94,9,ship_alt*6,5,COL1);
}
static void draw_ground(void){
 int i,x,y;
 fill_screen(COL2);
 /* grade do solo em diagonal (fortaleza) ou estrelas (espaco) */
 for(i=0;i<40;i++){
  dot_x[i]=(i*37)%128;
  dot_y[i]=24+((i*53)%150);
  plot(dot_x[i],dot_y[i],sector_no==2||sector_no==5?COL1:COL0);
 }
 if(sector_no!=2){ if(sector_no!=5){
  for(i=0;i<6;i++) draw_line(0,40+i*24,127,16+i*24,COL0);
 } }
 draw_hud();
 rect_fast(0,186,128,6,COL2);
 draw_text_c(187,sector_names[sector_no],COL1,1);
}
static void ground_tick(void){
 int i;
 for(i=0;i<40;i++){
  plot(dot_x[i],dot_y[i],COL2);
  dot_x[i]-=2; dot_y[i]+=1;
  if(dot_x[i]<0) dot_x[i]+=128;
  if(dot_y[i]>184) dot_y[i]=24;
  plot(dot_x[i],dot_y[i],sector_no==2||sector_no==5?COL1:COL0);
 }
}
static void spawn_from_course(void){
 int i,type,lane,alt;
 if(course_pos>=88){
  course_pos=0; sector_no++;
  if(sector_no>=8){ sector_no=0; level_no++; lives++;
   add_score(2000); }
  draw_ground();
 }
 type=course_data[sector_no][course_pos][0];
 lane=course_data[sector_no][course_pos][1];
 alt=course_data[sector_no][course_pos][2];
 course_pos++;
 if(type==0) return;
 for(i=0;i<MAXOBJ;i++) if(!obj_on[i]){
  obj_on[i]=1; obj_type[i]=type; obj_lane[i]=lane;
  obj_alt[i]=alt; obj_z[i]=96;
  obj_hp[i]=type==4?3:(type==6?2:1);
  return;
 }
}
static void draw_objects(void){
 int i;
 for(i=0;i<MAXOBJ;i++) if(obj_on[i]){
  int x=obj_screen_x(obj_lane[i],obj_z[i]);
  int y=obj_screen_y(obj_lane[i],obj_z[i],obj_type[i]==5?obj_alt[i]:0);
  if(x<-12||x>128||y<10||y>190) continue;
  save_under(i,x,y,12,14);
  if(obj_type[i]==1) draw_map(x,y,spr_tank,10,0);
  else if(obj_type[i]==2) draw_map(x,y,spr_turret,12,0);
  else if(obj_type[i]==3){
   /* muro com abertura na altura obj_alt */
   rect_fast(x,y-30,6,14,COL3);
   rect_fast(x,y-30+14+obj_alt[i]*2,6,16-obj_alt[i]*2,COL3);
   rect_fast(x,y-30,6,2,COL1);
  }
  else if(obj_type[i]==4) draw_map(x,y,spr_radar,14,0);
  else if(obj_type[i]==5) draw_map(x,y,spr_plane,10,0);
  else draw_map(x,y,spr_silo,12,0);
 }
 for(i=0;i<MAXSHOT;i++) if(shot_on[i]){
  save_under(10+i,shot_x[i],shot_y[i],8,4);
  rect_fast(shot_x[i],shot_y[i],6,2,COL1);
 }
 for(i=0;i<4;i++) if(eshot_on[i]){
  plot(eshot_x[i],eshot_y[i],COL3); plot(eshot_x[i]+1,eshot_y[i],COL3);
 }
}
static void erase_objects(void){
 int i;
 for(i=MAXSHOT-1;i>=0;i--) if(shot_on[i]) restore_under(10+i);
 for(i=MAXOBJ-1;i>=0;i--) if(obj_on[i]) restore_under(i);
 for(i=0;i<4;i++) if(eshot_on[i]){
  plot(eshot_x[i],eshot_y[i],COL2); plot(eshot_x[i]+1,eshot_y[i],COL2);
 }
}
static void draw_ship(void){
 int shadow_y=ship_y+16+ship_alt*4;
 if(invuln>0){ if(frame_no&2) return; }
 save_under(15,ship_x,ship_y,14,44);
 /* sombra no solo: mostra a altitude de verdade */
 rect_fast(ship_x+2,shadow_y,10,3,COL0);
 draw_map(ship_x,ship_y,spr_ship,10,0);
}
static void erase_ship(void){ restore_under(15); }
/* devolve 1 se morreu */
static int update_world(int input,int fire_edge){
 int i;
 if(input&MOVE_LEFT) ship_x-=2;
 if(input&MOVE_RIGHT) ship_x+=2;
 if(input&MOVE_UP){ if(ship_alt<5) ship_alt++; }
 if(input&MOVE_DOWN){ if(ship_alt>0) ship_alt--; }
 ship_x=clampi(ship_x,2,112);
 ship_y=128-ship_alt*9;
 if(fire_cool>0) fire_cool--;
 if(fire_edge){ if(fire_cool==0){
  for(i=0;i<MAXSHOT;i++) if(!shot_on[i]){
   shot_on[i]=1; shot_x[i]=ship_x+10; shot_y[i]=ship_y+3;
   shot_alt[i]=ship_alt; shots_count++; fire_cool=8;
   sfx_start(7); break; }
 } }
 for(i=0;i<MAXSHOT;i++) if(shot_on[i]){
  shot_x[i]+=4; shot_y[i]-=3;
  if(shot_x[i]>126||shot_y[i]<18) shot_on[i]=0;
 }
 spawn_timer--;
 if(spawn_timer<=0){ spawn_timer=10; spawn_from_course(); }
 dist_count++;
 for(i=0;i<MAXOBJ;i++) if(obj_on[i]){
  int x,y;
  obj_z[i]-=2;
  x=obj_screen_x(obj_lane[i],obj_z[i]);
  y=obj_screen_y(obj_lane[i],obj_z[i],obj_type[i]==5?obj_alt[i]:0);
  /* torre/silo atira quando perto */
  if(obj_type[i]==2||obj_type[i]==6){
   if(obj_z[i]==40){ int j;
    for(j=0;j<4;j++) if(!eshot_on[j]){
     eshot_on[j]=1; eshot_x[j]=x; eshot_y[j]=y; break; } }
  }
  /* tiro acerta objeto */
  { int j;
    for(j=0;j<MAXSHOT;j++) if(shot_on[j]){
     if(overlap(shot_x[j],shot_y[j],6,2,x,y-6,12,18)){
      int alt_ok=1;
      if(obj_type[i]==5){ if(shot_alt[j]!=obj_alt[i]) alt_ok=0; }
      if(obj_type[i]==3) alt_ok=0;
      if(alt_ok){
       shot_on[j]=0; obj_hp[i]--;
       if(obj_hp[i]<=0){
        obj_on[i]=0; kills_count++; objects_hit++;
        if(obj_type[i]==1){ fuel+=35; if(fuel>100)fuel=100;
         add_score(100); }
        else if(obj_type[i]==4) add_score(300);
        else if(obj_type[i]==5) add_score(200);
        else add_score(150);
        sfx_start(5);
       } else sfx_start(3);
      }
     }
    }
  }
  /* objeto alcanca a nave: colisao por pista e altura */
  if(obj_z[i]<=6){
   int same_lane=obj_lane[i]==ship_lane();
   if(obj_type[i]==3){
    if(same_lane){
     if(ship_alt==obj_alt[i]){ walls_passed++; add_score(200);
      sfx_start(2); }
     else if(invuln<=0) return 1;
    }
   } else if(obj_type[i]==5){
    if(same_lane){ if(ship_alt==obj_alt[i]){ if(invuln<=0) return 1; } }
   } else {
    if(same_lane){ if(ship_alt==0){ if(invuln<=0) return 1; } }
   }
   obj_on[i]=0;
  }
 }
 for(i=0;i<4;i++) if(eshot_on[i]){
  eshot_x[i]-=3; eshot_y[i]+=2;
  if(eshot_x[i]<0||eshot_y[i]>188) eshot_on[i]=0;
  else if(overlap(eshot_x[i],eshot_y[i],2,2,ship_x,ship_y,12,10)){
   if(invuln<=0) return 1;
  }
 }
 ground_off++;
 if((frame_no%20)==0){ fuel--; if(fuel<=0) return 1; draw_hud(); }
 if(invuln>0) invuln--;
 return 0;
}
static void reset_field(void){
 int i;
 for(i=0;i<MAXOBJ;i++) obj_on[i]=0;
 for(i=0;i<MAXSHOT;i++) shot_on[i]=0;
 for(i=0;i<4;i++) eshot_on[i]=0;
 clear_saves();
 ship_x=20; ship_alt=2; ship_y=128-ship_alt*9;
 invuln=90; fire_cool=0;
}
static void game_play(void){
 int prev=0xFFFF;
 score=0; lives=3; level_no=1; sector_no=0; course_pos=0;
 fuel=100; kills_count=0; shots_count=0; deaths_count=0;
 dist_count=0; walls_passed=0; objects_hit=0; frame_no=0;
 spawn_timer=0; ground_off=0;
 reset_field(); draw_ground();
 music_start(mus_zax_a,mus_zax_b,MUS_ZAX_LEN,6);
 while(lives>0){
  int input=read_input(),fire_edge=0,result;
  if(input&MOVE_FIRE){ if(!(prev&MOVE_FIRE)) fire_edge=1; }
  prev=input;
  erase_ship(); erase_objects();
  if(frame_no&1) ground_tick();
  result=update_world(input,fire_edge);
  frame_no++;
  draw_objects(); draw_ship();
  if((frame_no&15)==0) draw_hud();
  music_tick(); sfx_tick(1); frame_wait();
  if(result==1){
   lives--; deaths_count++; sfx_start(4);
   rect_fast(24,76,80,36,COL2); draw_box(24,76,80,36,COL1);
   draw_text_c(86,fuel<=0?"SEM COMBUSTIVEL":"NAVE DESTRUIDA",COL3,1);
   draw_text_c(96,"ATIRE NOS TANQUES",COL0,1);
   { int i; for(i=0;i<45;i++){ sfx_tick(1); frame_wait(); } }
   if(lives<=0) break;
   fuel=100; reset_field(); draw_ground(); prev=0xFFFF;
  }
 }
 music_stop();
}
static void game_title(void){
 score=0; lives=3; level_no=1; sector_no=0; fuel=100;
 frame_no=0; ground_off=0; reset_field(); invuln=0;
 draw_ground(); draw_ship();
 rect_fast(8,26,112,58,COL2); draw_box(8,26,112,58,COL1);
 draw_text_c(34,"ZAXXON",COL3,3);
 draw_text_c(32,"ZAXXON",COL1,3);
 draw_text_c(54,"CP 400 - PL48 + MC 1000",COL0,1);
 draw_text_c(64,"VOE BAIXO, ATIRE, ABASTECA",COL1,1);
 draw_text_c(73,"NOS TANQUES VERMELHOS",COL0,1);
 rect_fast(8,118,112,44,COL2); draw_box(8,118,112,44,COL1);
 draw_text_c(124,"O P PISTA Q SOBE A DESCE",COL1,1);
 draw_text_c(133,"M/ESPACO ATIRA - SOMBRA = ALT",COL0,1);
 draw_text_c(142,"M TECLADO - FOGO JOYSTICK",COL1,1);
 if(hi_score>0){ draw_text(34,150,"RECORDE",COL0,1);
  draw_num(62,150,hi_score,5,COL1); }
 music_start(mus_zax_a,mus_zax_b,MUS_ZAX_LEN,6);
 wait_start(); music_stop();
}
static void game_over(void){
 rect_fast(14,56,100,76,COL2); draw_box(14,56,100,76,COL1);
 draw_text_c(64,"FIM DE JOGO",COL3,2);
 draw_text_c(62,"FIM DE JOGO",COL1,2);
 draw_text(28,84,"PONTOS",COL0,1); draw_num(56,84,score,5,COL1);
 draw_text(28,93,"ABATES",COL0,1);
 draw_num(56,93,(unsigned int)kills_count,3,COL1);
 draw_text(28,102,"MUROS",COL0,1);
 draw_num(56,102,(unsigned int)walls_passed,3,COL1);
 draw_text_c(118,"FOGO VOLTA",COL1,1);
 wait_fire();
}
