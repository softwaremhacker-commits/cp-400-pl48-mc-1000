/*  * DUNGEONS OF DAGGORATH MC-1000 - conversao homebrew
 * CP 400 Color/CoCo -> CCE MC-1000. Recriacao ORIGINAL das
 * regras publicamente descritas do classico Dungeons of
 * Daggorath (DynaMicro, 1982): masmorra em primeira pessoa,
 * cinco niveis, criaturas, itens e o coracao que dispara com
 * o esforco e precisa descansar. Nenhuma ROM foi baixada;
 * nenhum codigo, desenho, mapa ou som do original foi
 * copiado. Sequencia 01 do conjunto "CP 400 - PL48 + MC 1000"
 * (mais de 16 KB: exige ROM B + PL48). O original usa o modo
 * monocromatico PMODE 4, sem cor de artefato; aqui a cor e a
 * real do MC6847 em CG6 CSS=0 (verde/amarelo/azul/vermelho:
 * azul e a pedra fria, vermelho as paredes laterais e o
 * perigo, amarelo a parede frontal e a tocha, verde o chao).
 * Credito: Preparado por Marcelo Coelho Silva. Modo de jogo, desenho incremental (a vista
 * so redesenha quando algo muda), matriz direta pelo
 * AY-3-8910 com reg7 reescrito a cada varredura, IRQ propria
 * de 368 Hz sem encadear a da ROM, entrada por quem comeca.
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

static const unsigned int mus_dag_a[44]={381,0,0,320,0,0,339,0,0,381,0,0,404,0,0,381,0,0,0,0,0,0,508,0,0,428,0,0,453,0,0,508,0,0,539,0,0,508,0,0,0,0,0,0};
static const unsigned int mus_dag_b[44]={762,0,0,0,0,0,0,0,1017,0,0,0,0,0,0,0,762,0,0,0,0,0,0,0,1017,0,0,0,0,0,0,0,762,0,0,0,0,0,0,0,1017,0,0,0};
#define MUS_DAG_LEN 44
/* 5 niveis originais 24x24: # parede. chao S inicio > buraco
   f frasco t tocha w espada h escudo r anel W mago */
static const char *const maze_data[5][24]={
 {"########################","#S#.....#.............##","#.###.###.#####.#####.##","#...#........r#.....#.##","###.#.#.#########.#.#.##","#...#...#...#...#.#.#.##","#.#######.#.#.#..##.#.##","#.#.......#.#.#.....#.##","#.#.#######.#.#.#####.##","#...#.#...#...#.....#.##","#####.#w#.#####.#####.##","#.#...#.#..f....#.....##","#.#.#.#.###.###.#.######","#...#.....#.#...#.#..h##","#.#########.#####.###.##","#...#...#...#.....#.f.##","###.#.###.###.#####.#.##","#...#.#...#...#.....#.##","#.###.#.###.###.########","#.#...#.#.>..........t##","#.###.#.#.#####.#####.##","#.....#...............##","##.#####################","########################"},
 {"########################","#S....#...........#..t##","#####.#.###.###.#.###.##","#.#...#...#.....#.....##","#.#.###.#####...#####.##","#h#...#.#...#.#.#.....##","#.###.###.#.###.########","#.#...#.>.#...#.......##","#.#.###.#####.#######.##","#.#...#.#.......#...#.##","#.###.#.#.#.###.#.#.#.##","#.#...#.#.#...#.f.#.#.##","#.#.###.#.#.#.#.###.#.##","#.#...#.#.#.......#.#.##","#.###.#.#.#######.#.#.##","#...#.#.#.......#.....##","#.#.#.#.#######.##.##.##","#.#.f.#.....#.#.....#.##","#.#########.#.#####.#.##","#.#.......#.#..w..#.#.##","#.#.###.#.#...##..#.#.##","#...#.......#...#.r...##","########################","########################"},
 {"########################","#S....#.........#...#.##","#####.#####.###.#.#.#..#","#...#.#.....#...#.#...##","#.###.#..####.###.###.##","#...#.#.#.....#...#...##","###...#h#.#####.#...####","#...#.#r..#.....#.#...##","#.#.#.#.#.###.###.######","#.#.#...#...#...#.....##","#.#####.###.###.#####.##","#...#.....#.#...#....t##","#.#.#.#.###.#####.#.####","#.#...#...#.#.....#....#","#.#######.#.#.###.#.#.##","#...#.#f..#.#.#...#.#.##","###.#.#.###f#.#####.#.##","#...#.#.#...#......>#.##","#.###.#.#.###.#######.##","#.#...#...#...#...w...##","#.###.#########.#####.##","#...............#.....##","#####.###########.######","########################"},
 {"########################","#S#...#.........#.....##","#.#.#.#.###.###t###.#.##","#.#.#.#.#.#.#.......#.##","#.###.#.#...#########.##","#...#.#...#.....#...#.##","###.#.###..####.#...#.##","#.#.#...#.#...#...#.#.##","#.#.#.###.#.#.###.#.#r##","#...#...#.#.#...#.#.#.##","#.###.#.#.##..###.#.#.##","#...#.#.......#...#.#.##","###.#######.###.###.#.##","#...#.....#w#...#.....##","#.###.###.###.#.#####.##","#...#...#...#.......#.##","###.#.#.###.####>##.####","#.#.#.#...#h......#...##","#.#.#.###.#.#.###.###.##","#.#.#...#...#..f#.f...##","#.#.#######.#.###.###.##","#...........#.........##","##############.#########","########################"},
 {"########################","#S#.......#.........#.##","#f#.#####.###.#####.#.##","#.......#...#t....#...##","#######.###.#.###.###.##","#.#.......#.#...#...#.##","#.#.#.#####.#r#####.#.##","#...#.#.....#.#.....#.##","#.###.#.#####.#.########","#...#.#...#.#.#.......##","#.###.###...#.######..##","#.#...#...#.......#...##","#.#..##.###########...##","#.#...#.............#.##","#.###.###############.##","#..f#h..#......wW...#.##","#######.#.###.#.#####.##","#.......#.#.#.#.#......#","#.#######.#.#.#.#.######","#.#.....#...#.#.#.#...##","#.#..#..###.#.###.#.#.##","#.....#.....#.......#.##","########################","########################"},
};
static const char *const creature_names[10]={
 "ARANHA","COBRA","GELATINA","MORCEGO","ESQUELETO",
 "ORC","CAVALEIRO","GOLEM","DEMONIO","MAGO"};
static const unsigned char creature_hpt[10]={6,9,14,8,18,24,34,46,60,90};
static const unsigned char creature_powt[10]={2,3,3,2,5,6,8,10,13,16};
static const unsigned int creature_scoret[10]={50,80,120,60,200,300,500,800,1200,3000};
static const char *const item_names[8]={
 "ESPADA CURTA","ESPADA LONGA","ESCUDO","TOCHA","FRASCO","ANEL","CHAVE","MAPA"};

/* DUNGEONS OF DAGGORATH MC-1000 - jogo (motor comum acima) */
int player_x,player_y,player_dir,dungeon_level,heart_rate,health;
int creature_hp,kills_count,steps_count,turns_count,attacks_count;
int creature_kind,has_torch,sword_power,shield_on,flasks;
static int creature_maxhp,frame_no,resting,torch_left,ring_on;
static int wizard_dead,exertion;
static unsigned long item_taken[5][24];
static const int dir_dx[4]={0,1,0,-1};
static const int dir_dy[4]={-1,0,1,0};
static char maze_at(int x,int y){
 if(x<0) return '#'; if(x>23) return '#';
 if(y<0) return '#'; if(y>23) return '#';
 return maze_data[dungeon_level][y][x];
}
static int is_wall(int x,int y){ return maze_at(x,y)=='#'; }
static void draw_hud(void){
 int i;
 rect_fast(0,168,128,24,COL2);
 draw_text(2,170,"PONTOS",COL0,1); draw_num(28,170,score,5,COL1);
 draw_text(56,170,"NIVEL",COL0,1);
 draw_num(82,170,(unsigned int)(dungeon_level+1),1,COL1);
 draw_text(92,170,"VIDA",COL0,1); draw_num(112,170,(unsigned int)health,3,COL1);
 draw_text(2,178,"CORACAO",COL0,1);
 rect_fast(36,178,50,5,COL3);
 rect_fast(36,178,clampi((heart_rate-50)/2,0,50),5,
           heart_rate>120?COL3:COL0);
 draw_num(90,178,(unsigned int)heart_rate,3,COL1);
 draw_text(2,186,"ESP",COL0,1); draw_num(18,186,(unsigned int)sword_power,1,COL1);
 if(shield_on) draw_text(28,186,"ESCUDO",COL0,1);
 if(has_torch) draw_text(58,186,"TOCHA",COL1,1);
 draw_text(86,186,"FRASCOS",COL0,1); draw_num(118,186,(unsigned int)flasks,1,COL1);
 (void)i;
}
/* desenha uma parede lateral/frontal em perspectiva simples */
static void wall_panel(int x0,int y0,int x1,int y1,unsigned char c){
 int i;
 draw_line(x0,y0,x1,y0,c); draw_line(x0,y1,x1,y1,c);
 draw_line(x0,y0,x0,y1,c); draw_line(x1,y0,x1,y1,c);
 for(i=1;i<4;i++)
  draw_line(x0+(x1-x0)*i/4,y0+2,x0+(x1-x0)*i/4,y1-2,c);
 draw_line(x0,(y0+y1)/2,x1,(y0+y1)/2,c);
}
static void draw_creature(int kind,int scale){
 int cx=64,cy=96,s=scale;
 unsigned char c=COL3;
 if(kind==1) c=COL0; if(kind==2) c=COL0; if(kind==6) c=COL1;
 if(kind==9) c=COL1;
 if(kind==0){ /* aranha */
  rect_fast(cx-s/2,cy-s/3,s,s*2/3,c);
  draw_line(cx-s/2,cy,cx-s,cy-s/2,c); draw_line(cx+s/2,cy,cx+s,cy-s/2,c);
  draw_line(cx-s/2,cy+s/4,cx-s,cy+s/2,c);
  draw_line(cx+s/2,cy+s/4,cx+s,cy+s/2,c);
  plot(cx-3,cy-2,COL1); plot(cx+3,cy-2,COL1);
 } else if(kind==1){ /* cobra */
  rect_fast(cx-s,cy+s/3,s*2,s/4,c);
  rect_fast(cx-s/2,cy-s/4,s/2,s*2/3,c);
  rect_fast(cx-s/3,cy-s/2,s*2/3,s/3,c);
  plot(cx-2,cy-s/3,COL3); plot(cx+3,cy-s/3,COL3);
  draw_line(cx,cy-s/4,cx,cy-s/8,COL3);
 } else if(kind==2){ /* gelatina */
  rect_fast(cx-s,cy,s*2,s/2,c);
  rect_fast(cx-s*2/3,cy-s/3,s*4/3,s/3,c);
  plot(cx-4,cy+2,COL2); plot(cx+4,cy+2,COL2);
 } else if(kind==3){ /* morcego */
  rect_fast(cx-s/4,cy-s/3,s/2,s*2/3,c);
  draw_line(cx-s/4,cy,cx-s,cy-s/2,c); draw_line(cx+s/4,cy,cx+s,cy-s/2,c);
  draw_line(cx-s,cy-s/2,cx-s/2,cy+s/4,c);
  draw_line(cx+s,cy-s/2,cx+s/2,cy+s/4,c);
  plot(cx-2,cy-s/4,COL1); plot(cx+2,cy-s/4,COL1);
 } else { /* humanoide: esqueleto/orc/cavaleiro/golem/demonio/mago */
  rect_fast(cx-s/3,cy-s,s*2/3,s/2,c);          /* cabeca */
  rect_fast(cx-s/2,cy-s/2,s,s,c);              /* tronco */
  rect_fast(cx-s/2,cy+s/2,s/3,s/2,c);          /* pernas */
  rect_fast(cx+s/6,cy+s/2,s/3,s/2,c);
  draw_line(cx+s/2,cy-s/3,cx+s,cy-s,c);        /* arma */
  draw_line(cx-s/2,cy-s/3,cx-s,cy+s/4,c);
  plot(cx-3,cy-s*3/4,COL3); plot(cx+3,cy-s*3/4,COL3);
  if(kind==9){ /* chapeu do mago */
   draw_line(cx-s/2,cy-s,cx,cy-s-s/2,COL1);
   draw_line(cx+s/2,cy-s,cx,cy-s-s/2,COL1);
   draw_line(cx-s/2,cy-s,cx+s/2,cy-s,COL1);
  }
  if(kind==6) rect_fast(cx-s/2,cy-s/4,s,s/5,COL3); /* faixa do cavaleiro */
 }
}
/* vista em primeira pessoa: redesenha so quando algo muda */
static void draw_view(void){
 int d,fx,fy,lx,ly,rx,ry,depth_seen=4;
 fill_screen(COL2);
 /* teto e chao */
 rect_fast(0,0,128,20,COL2);
 draw_line(0,20,44,64,COL0); draw_line(127,20,84,64,COL0);
 draw_line(0,167,44,128,COL0); draw_line(127,167,84,128,COL0);
 fx=player_x; fy=player_y;
 for(d=1;d<=4;d++){
  int inset=d*11,top=20+d*11,bottom=168-d*10;
  int nx=fx+dir_dx[player_dir],ny=fy+dir_dy[player_dir];
  int ldir=(player_dir+3)&3,rdir=(player_dir+1)&3;
  lx=nx+dir_dx[ldir]; ly=ny+dir_dy[ldir];
  rx=nx+dir_dx[rdir]; ry=ny+dir_dy[rdir];
  if(is_wall(lx,ly))
   wall_panel(inset-11,top-11,inset,bottom,COL3);
  else
   draw_line(inset,top,inset,bottom,COL0);
  if(is_wall(rx,ry))
   wall_panel(128-inset,top-11,139-inset,bottom,COL3);
  else
   draw_line(128-inset,top,128-inset,bottom,COL0);
  if(is_wall(nx,ny)){
   wall_panel(inset,top,128-inset,bottom,COL1);
   depth_seen=d; break;
  }
  fx=nx; fy=ny;
  if(d==4) wall_panel(inset,top,128-inset,bottom,COL0);
 }
 /* item ou buraco a frente */
 { char ahead=maze_at(player_x+dir_dx[player_dir],
                      player_y+dir_dy[player_dir]);
   if(ahead=='>'){ rect_fast(48,132,32,10,COL3);
    draw_text_c(120,"BURACO",COL1,1); }
   else if(ahead=='f'||ahead=='t'||ahead=='w'||ahead=='h'||ahead=='r'){
    rect_fast(58,124,12,12,COL1); draw_box(58,124,12,12,COL3);
    draw_text_c(112,"ALGO NO CHAO",COL1,1); }
 }
 if(creature_hp>0){
  int scale=34;
  if(depth_seen>1) scale=24;
  draw_creature(creature_kind,scale);
  draw_text_c(8,creature_names[creature_kind],COL1,1);
  rect_fast(34,16,60,4,COL3);
  rect_fast(34,16,clampi(creature_hp*60/creature_maxhp,0,60),4,COL0);
 }
 if(!has_torch){
  /* sem tocha: so o contorno perto */
  rect_fast(0,0,18,168,COL2); rect_fast(110,0,18,168,COL2);
  draw_text_c(158,"ESCURO - ACHE UMA TOCHA",COL1,1);
 }
 draw_hud();
}
static void spawn_creature(void){
 int band=dungeon_level*2;
 creature_kind=band+rnd(2);
 if(creature_kind>9) creature_kind=9;
 if(dungeon_level==4){ if(rnd(4)==0) creature_kind=9; }
 creature_hp=(int)creature_hpt[creature_kind]+dungeon_level*3;
 creature_maxhp=creature_hp;
}
static void message(const char *s){
 rect_fast(8,146,112,14,COL2); draw_box(8,146,112,14,COL1);
 draw_text_c(150,s,COL1,1);
}
static void exert(int amount){
 exertion+=amount;
 heart_rate+=amount;
 if(heart_rate>170) heart_rate=170;
}
static void pickup(char t){
 if(t=='f'){ flasks++; message("FRASCO PEGO - A USA"); }
 else if(t=='t'){ has_torch=1; torch_left=900; message("TOCHA ACESA"); }
 else if(t=='w'){ sword_power++; message("ESPADA MELHOR"); }
 else if(t=='h'){ shield_on=1; message("ESCUDO PEGO"); }
 else if(t=='r'){ ring_on=1; message("ANEL DO CORACAO"); }
 add_score(50); sfx_start(2);
}
static void descend(void){
 dungeon_level++;
 player_x=1; player_y=1; player_dir=1;
 creature_hp=0;
 add_score(500); sfx_start(6);
 draw_view(); message("DESCEU UM NIVEL +500");
}
static void game_play(void){
 int prev=0xFFFF,tick=0,encounter_timer=0;
 score=0; lives=1; level_no=1; dungeon_level=0;
 player_x=1; player_y=1; player_dir=1;
 health=100; heart_rate=72; creature_hp=0; creature_kind=0;
 kills_count=0; steps_count=0; turns_count=0; attacks_count=0;
 has_torch=0; torch_left=0; sword_power=1; shield_on=0;
 flasks=1; ring_on=0; wizard_dead=0; exertion=0; frame_no=0;
 { int a,b; for(a=0;a<5;a++) for(b=0;b<24;b++) item_taken[a][b]=0; }
 music_start(mus_dag_a,mus_dag_b,MUS_DAG_LEN,10);
 draw_view(); message("ACHE O BURACO E DESCA");
 while(health>0){
  int input=read_input(),edge=input&~prev;
  int changed=0;
  prev=input; frame_no++; tick++;
  if(edge&MOVE_LEFT){ player_dir=(player_dir+3)&3; turns_count++;
   exert(1); changed=1; }
  else if(edge&MOVE_RIGHT){ player_dir=(player_dir+1)&3; turns_count++;
   exert(1); changed=1; }
  else if(edge&MOVE_UP){
   int nx=player_x+dir_dx[player_dir],ny=player_y+dir_dy[player_dir];
   if(creature_hp>0){ message("A CRIATURA BLOQUEIA"); sfx_start(3); }
   else if(is_wall(nx,ny)){ message("PAREDE"); sfx_start(5); exert(2); }
   else {
    char t=maze_at(nx,ny);
    player_x=nx; player_y=ny; steps_count++; exert(2);
    changed=1;
    if(t=='>'){ if(dungeon_level<4) descend(); }
    else if(t=='f'||t=='t'||t=='w'||t=='h'||t=='r'){
     if(!(item_taken[dungeon_level][ny]&(1UL<<nx))){
      item_taken[dungeon_level][ny]|=(1UL<<nx); pickup(t); } }
    else if(t=='W'){ creature_kind=9;
     creature_hp=(int)creature_hpt[9]; creature_maxhp=creature_hp;
     message("O MAGO APARECEU!"); sfx_start(4); }
   }
  }
  else if(edge&MOVE_DOWN){
   int nx=player_x-dir_dx[player_dir],ny=player_y-dir_dy[player_dir];
   if(!is_wall(nx,ny)){ player_x=nx; player_y=ny; steps_count++;
    exert(2); changed=1; }
  }
  if(edge&MOVE_FIRE){
   attacks_count++; exert(6);
   if(creature_hp>0){
    int dmg=sword_power*3+rnd(6);
    if(heart_rate>140) dmg=dmg/2;
    creature_hp-=dmg; sfx_start(7); changed=1;
    if(creature_hp<=0){
     kills_count++;
     add_score(creature_scoret[creature_kind]);
     sfx_start(6);
     if(creature_kind==9){ wizard_dead=1; health=0; }
     changed=1;
    } else message("ACERTOU!");
   } else {
    /* fogo sem criatura: usa frasco se ferido */
    if(health<70){ if(flasks>0){ flasks--; health+=40;
      if(health>100) health=100; message("FRASCO USADO +40");
      sfx_start(2); changed=1; } }
    else { message("ESPADA NO AR"); sfx_start(7); }
   }
  }
  /* encontros aleatorios ao andar */
  if(creature_hp<=0){ if(changed){ if(rnd(9)==0) spawn_creature(); } }
  /* ataque da criatura a cada ~2 s */
  if(creature_hp>0){
   encounter_timer++;
   if(encounter_timer>=60){
    encounter_timer=0;
    { int dmg=(int)creature_powt[creature_kind]+rnd(4);
      if(shield_on) dmg=dmg*2/3;
      health-=dmg; exert(4); sfx_start(4); changed=1;
      message("A CRIATURA FERIU VOCE"); }
   }
  } else encounter_timer=0;
  /* coracao: acalma parado, acelera com esforco */
  if(tick>=15){
   tick=0;
   if(exertion>0) exertion--;
   else { heart_rate-=ring_on?3:2; if(heart_rate<60) heart_rate=60; }
   if(heart_rate>=165){ health-=3; message("CORACAO DISPARADO! PARE"); }
   if(has_torch){ torch_left--; if(torch_left<=0){ has_torch=0;
     message("A TOCHA APAGOU"); changed=1; } }
   draw_hud();
   /* batimento */
   if(heart_rate>100) ay_tone(1,900,6);
  }
  if(changed) draw_view();
  music_tick(); sfx_tick(1); frame_wait();
 }
 music_stop();
 if(wizard_dead) add_score(3000);
}
static void game_title(void){
 dungeon_level=0; player_x=1; player_y=1; player_dir=1;
 health=100; heart_rate=72; creature_hp=0; has_torch=1;
 sword_power=1; shield_on=0; flasks=1; score=0; lives=1; level_no=1;
 draw_view();
 rect_fast(8,24,112,66,COL2); draw_box(8,24,112,66,COL1);
 draw_text_c(30,"DUNGEONS OF",COL3,2);
 draw_text_c(42,"DAGGORATH",COL3,2);
 draw_text_c(40,"DAGGORATH",COL1,2);
 draw_text_c(56,"CP 400 - PL48 + MC 1000",COL0,1);
 draw_text_c(66,"DESCA 5 NIVEIS E MATE",COL1,1);
 draw_text_c(75,"O MAGO - CUIDE DO CORACAO",COL0,1);
 rect_fast(8,118,112,44,COL2); draw_box(8,118,112,44,COL1);
 draw_text_c(124,"O P VIRA Q AVANCA A RECUA",COL1,1);
 draw_text_c(133,"M/ESPACO ATACA OU USA FRASCO",COL0,1);
 draw_text_c(142,"M TECLADO - FOGO JOYSTICK",COL1,1);
 if(hi_score>0){ draw_text(34,152,"RECORDE",COL0,1);
  draw_num(62,152,hi_score,5,COL1); }
 music_start(mus_dag_a,mus_dag_b,MUS_DAG_LEN,10);
 wait_start(); music_stop();
}
static void game_over(void){
 rect_fast(14,52,100,84,COL2); draw_box(14,52,100,84,COL1);
 if(wizard_dead){ draw_text_c(62,"O MAGO CAIU!",COL1,2);
  draw_text_c(80,"VOCE VENCEU",COL0,1); }
 else { draw_text_c(62,"VOCE MORREU",COL3,2);
  draw_text_c(80,"NAS PROFUNDEZAS",COL0,1); }
 draw_text(30,94,"PONTOS",COL0,1); draw_num(58,94,score,5,COL1);
 draw_text(30,103,"ABATES",COL0,1);
 draw_num(58,103,(unsigned int)kills_count,2,COL1);
 draw_text(30,112,"NIVEL",COL0,1);
 draw_num(58,112,(unsigned int)(dungeon_level+1),1,COL1);
 draw_text_c(124,"FOGO VOLTA",COL1,1);
 wait_fire();
}
