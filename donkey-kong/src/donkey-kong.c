/*  * DONKEY KONG MC-1000 - conversao homebrew CP 400 Color/CoCo
 * -> CCE MC-1000. Recriacao ORIGINAL das regras publicamente
 * descritas do classico Donkey Kong (Nintendo, 1981; versao
 * CoCo): subir as vigas e escadas, pular barris, usar o
 * martelo, alcancar a princesa nas fases de rampas, esteiras
 * e elevadores e remover os oito rebites na fase final, com
 * bonus decrescente. Nenhuma ROM foi baixada; nenhum codigo,
 * desenho, traçado ou som do original foi copiado (os
 * tracados sao proprios, com variantes espelhadas no nivel
 * par). Sequencia 01 do conjunto "CP 400 - PL48 + MC 1000"
 * (mais de 16 KB: exige ROM B + PL48). CG6 CSS=0
 * (verde/amarelo/azul/vermelho: azul e o fundo, vermelho as
 * vigas e barris, amarelo escadas e bonus, verde esteiras e
 * elevador). Modo de jogo, desenho incremental com
 * save-under, matriz direta pelo AY-3-8910 com reg7 reescrito
 * a cada varredura, IRQ propria de 368 Hz sem encadear a da
 * ROM, entrada por quem comeca (Q e o baixo do joystick 1).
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

static const unsigned int mus_dk_a[57]={285,0,214,0,170,0,143,0,170,0,214,0,285,0,0,254,0,190,0,160,0,127,0,160,0,190,0,254,0,0,285,0,214,0,170,0,143,0,127,0,143,0,170,0,214,0,190,0,0,226,0,0,214,0,0,0,0};
static const unsigned int mus_dk_b[57]={855,0,0,0,1141,0,0,0,1281,0,0,0,855,0,0,0,855,0,0,0,1141,0,0,0,1141,0,0,0,855,0,0,0,855,0,0,0,1141,0,0,0,1281,0,0,0,855,0,0,0,855,0,0,0,1141,0,0,0,1141};
#define MUS_DK_LEN 57
/* 8 tracados originais (4 fases + variantes espelhadas do nivel 2) 16x22: = viga C esteira H escada X rebite
   K gorila P princesa O tambor U bonus S inicio M martelo */
static const char *const stage_data[8][22]={
 {"................","................","................","................","..KK........P...",".==============.",".......H........",".......H........",".==============.","..H.............","..H.............",".==============.",".............H..",".............H..",".==============.","..H.............","..H.....M.......",".==============.",".............H..",".OS..........U..","================","................"},
 {"................","................","................","................","..KK........P...","================","........H.......","........H.......","CCCCCCCCHCCCCCCC","..H.............","..H.............","..H.............","================",".............H..",".............H..",".......M.....H..","CCCCCCCCCCCCCCCC","..H.............","..H.............",".OS..........U..","================","................"},
 {"................","................","................","................","..KK........P...","=====......=====","........H.......","........H.......","=====...H..=====","..H.............","..H.............","..H.............","=====......=====",".............H..",".............H..","............MH..","=====......=====","..H.............","..H.............",".OS..........U..","================","................"},
 {"................","................","................","................",".......KK...P...","================",".............H..",".............H..","====X======X=H==","..H.............","..H.............","..H.............","====X======X====",".............H..",".............H..",".......M.....H..","====X======X====","..H.............","..H.............","..S..........U..","====X======X====","................"},
 {"................","................","................","................","...P........KK..",".==============.","........H.......","........H.......",".==============.",".............H..",".............H..",".==============.","..H.............","..H.............",".==============.",".............H..",".......M.....H..",".==============.","..H.............","..U..........SO.","================","................"},
 {"................","................","................","................","...P........KK..","================",".......H........",".......H........","CCCCCCCHCCCCCCCC",".............H..",".............H..",".............H..","================","..H.............","..H.............","..H.....M.......","CCCCCCCCCCCCCCCC",".............H..",".............H..","..U..........SO.","================","................"},
 {"................","................","................","................","...P........KK..","=====......=====",".......H........",".......H........","=====..H...=====",".............H..",".............H..",".............H..","=====......=====","..H.............","..H.............","..HM............","=====......=====",".............H..",".............H..","..U..........SO.","================","................"},
 {"................","................","................","................","...P...KK.......","================","..H.............","..H.............","==H=X======X====",".............H..",".............H..",".............H..","====X======X====","..H.............","..H.............","..H.....M.......","====X======X====",".............H..",".............H..","..U..........S..","====X======X====","................"},
};
static const char *const stage_names[4]={
 "RAMPAS E BARRIS","ESTEIRAS","ELEVADORES","REBITES"};

/* DONKEY KONG MC-1000 - jogo (motor comum acima) */
int hero_x,hero_y,stage_no,barrels_jumped,deaths_count,stages_cleared;
int rivets_left,bonus_left,jumps_count,hammer_on,layout_no;
#define HUD_H 16
#define MAXBAR 6
static int hero_vy,grounded,on_ladder,facing,invuln,frame_no;
int bar_x[MAXBAR],bar_y[MAXBAR],bar_dir[MAXBAR],bar_on[MAXBAR];
static int bar_kind[MAXBAR]; /* 0 barril 1 bola de fogo 2 torta 3 mola */
static int bar_vy[MAXBAR],throw_timer,hammer_timer,bonus_tick;
static int elev_y,elev_dir,on_elevator;
static int rivet_taken[22][16];
static int start_x,start_y,kong_x,kong_y;
int pauline_x,pauline_y;
static const char *const spr_hero[2][12]={
 {"..3333..",".333333.",".311113.","..3333..",".000000.","00000000","0.0000.0","..0000..","..1111..",".11..11.",".1....1.","11....11"},
 {"..3333..",".333333.",".311113.","..3333..",".000000.","00000000","0.0000.0","..0000..","..1111..","..1111..",".1.11.1.","1..11..1"}};
static const char *const spr_kong[16]={
 "..33333333..",".3333333333.","333111111333","331131131133","331111111133",
 ".3311111133.","..33333333..",".3333333333.","333333333333","33.333333.33",
 "33.311113.33",".3.311113.3.","...333333...","..333..333..",".333....333.","333......333"};
static const char *const spr_pauline[14]={
 "..1111..",".111111.",".131131.","..1111..",".333333.","33333333",
 "3.3333.3","..3333..",".333333.","33333333","33333333",".33..33.",".3....3.","33....33"};
static const char *const spr_barrel[8]={
 ".333333.","33333333","31111113","33333333","33333333","31111113",
 "33333333",".333333."};
static const char *const spr_fire[8]={
 "...33...","..3333..",".331133.","33111133","31111113",".311113.",
 "..3333..","...33..."};
static char tile_at(int tx,int ty){
 if(tx<0) return '='; if(tx>15) return '=';
 if(ty<0) return '.'; if(ty>21) return '=';
 if(rivet_taken[ty][tx]) return '=';
 return stage_data[layout_no][ty][tx];
}
static int solid_tile(char t){
 if(t=='=') return 1; if(t=='C') return 1; if(t=='X') return 1;
 return 0; }
static void draw_tile(int tx,int ty){
 char t=tile_at(tx,ty); int x=tx*8,y=HUD_H+ty*8,i;
 rect_fast(x,y,8,8,COL2);
 if(t=='='){ rect_fast(x,y,8,3,COL3); rect_fast(x,y+3,8,1,COL1);
  plot(x+2,y+5,COL3); plot(x+6,y+6,COL3); }
 else if(t=='C'){ rect_fast(x,y,8,3,COL0);
  for(i=0;i<8;i+=2) plot(x+i,y+1,COL1); rect_fast(x,y+3,8,1,COL3); }
 else if(t=='X'){ rect_fast(x,y,8,3,COL3);
  rect_fast(x+3,y-2,2,2,COL1); }
 else if(t=='H'){ rect_fast(x+1,y,2,8,COL1); rect_fast(x+5,y,2,8,COL1);
  rect_fast(x+1,y+3,6,1,COL1); }
 else if(t=='O'){ rect_fast(x+1,y,6,8,COL3); rect_fast(x+1,y,6,2,COL1);
  draw_map(x,y-4,spr_fire,8,0); }
 else if(t=='U'){ draw_line(x+4,y,x+4,y+7,COL1);
  rect_fast(x,y,8,2,COL0); plot(x+4,y-1,COL0); }
 else if(t=='M'){ draw_line(x+2,y+7,x+5,y+2,COL1);
  rect_fast(x+3,y,5,3,COL3); }
}
static void draw_hud(void){
 rect_fast(0,0,128,HUD_H,COL2);
 draw_text(2,2,"PONTOS",COL0,1); draw_num(28,2,score,5,COL1);
 draw_text(56,2,"VIDAS",COL0,1); draw_num(80,2,(unsigned int)lives,1,COL1);
 draw_text(90,2,"FASE",COL0,1);
 draw_num(108,2,(unsigned int)(stage_no+1),1,COL1);
 draw_text(2,9,"BONUS",COL0,1); draw_num(26,9,(unsigned int)bonus_left,4,COL1);
 draw_text(52,9,"NIVEL",COL0,1); draw_num(76,9,(unsigned int)level_no,2,COL1);
 if(stage_no==3){ draw_text(90,9,"REBITES",COL0,1);
  draw_num(120,9,(unsigned int)rivets_left,1,COL1); }
 if(hammer_on) draw_text(90,9,"MARTELO",COL3,1);
}
static void setup_stage(void){
 int tx,ty,i;
 layout_no=stage_no;
 if((level_no&1)==0) layout_no=stage_no+4;
 clear_saves();
 rivets_left=0;
 for(ty=0;ty<22;ty++) for(tx=0;tx<16;tx++){
  rivet_taken[ty][tx]=0;
  { char t=stage_data[layout_no][ty][tx];
    if(t=='S'){ start_x=tx*8; start_y=HUD_H+ty*8-4; }
    if(t=='K'){ if(kong_x==0){ kong_x=tx*8; kong_y=HUD_H+ty*8-8; } }
    if(t=='P'){ pauline_x=tx*8; pauline_y=HUD_H+ty*8-6; }
    if(t=='X') rivets_left++;
  }
 }
 /* kong: primeira ocorrencia da esquerda */
 kong_x=0;
 for(ty=0;ty<22;ty++) for(tx=0;tx<16;tx++)
  if(stage_data[layout_no][ty][tx]=='K'){ if(kong_x==0){
   kong_x=tx*8; kong_y=HUD_H+ty*8-8; } }
 for(i=0;i<MAXBAR;i++) bar_on[i]=0;
 hero_x=start_x; hero_y=start_y; hero_vy=0; grounded=0;
 on_ladder=0; facing=1; invuln=60; hammer_on=0; hammer_timer=0;
 throw_timer=60; elev_y=120; elev_dir=-1; on_elevator=0;
 bonus_left=5000-level_no*250;
 if(bonus_left<2000) bonus_left=2000;
}
static void draw_stage(void){
 int tx,ty;
 fill_screen(COL2);
 for(ty=0;ty<22;ty++) for(tx=0;tx<16;tx++) draw_tile(tx,ty);
 draw_map(kong_x,kong_y,spr_kong,16,0);
 draw_map(pauline_x,pauline_y,spr_pauline,14,0);
 draw_text(pauline_x-8,pauline_y-8,"HELP!",COL1,1);
 draw_hud();
}
static void draw_entities(void){
 int i;
 for(i=0;i<MAXBAR;i++) if(bar_on[i]){
  save_under(i,bar_x[i],bar_y[i],8,8);
  if(bar_kind[i]==1) draw_map(bar_x[i],bar_y[i],spr_fire,8,0);
  else if(bar_kind[i]==2){ rect_fast(bar_x[i],bar_y[i]+3,8,4,COL1);
   plot(bar_x[i]+3,bar_y[i]+2,COL3); }
  else if(bar_kind[i]==3){ draw_line(bar_x[i],bar_y[i]+7,bar_x[i]+7,bar_y[i],COL1);
   draw_line(bar_x[i],bar_y[i],bar_x[i]+7,bar_y[i]+7,COL1); }
  else draw_map(bar_x[i],bar_y[i],spr_barrel,8,0);
 }
 if(stage_no==2){ save_under(9,52,elev_y,20,6);
  rect_fast(52,elev_y,20,4,COL0); rect_fast(52,elev_y,20,1,COL1);
  draw_line(62,elev_y,62,HUD_H+40,COL1); }
 if(invuln>0){ if(frame_no&2) return; }
 save_under(8,hero_x,hero_y-4,16,20);
 draw_map(hero_x,hero_y,spr_hero[(frame_no>>3)&1],12,facing<0);
 if(hammer_on){
  int hx=facing>0?hero_x+8:hero_x-6;
  int hy=hero_y-4+((frame_no>>2)&1)*8;
  draw_line(hx,hy+6,hx+3,hy+1,COL1);
  rect_fast(hx+1,hy-1,6,4,COL3);
 }
}
static void erase_entities(void){
 int i;
 restore_under(9);
 restore_under(8);
 for(i=MAXBAR-1;i>=0;i--) if(bar_on[i]) restore_under(i);
}
static int hero_cx(void){ return (hero_x+4)>>3; }
static int feet_ty(void){ return (hero_y+12-HUD_H)>>3; }
static int standing(void){
 char a=tile_at(hero_x>>3,feet_ty());
 char b=tile_at((hero_x+7)>>3,feet_ty());
 if(solid_tile(a)) return 1;
 if(solid_tile(b)) return 1;
 return 0;
}
/* devolve 0 normal 1 morreu 2 fase vencida */
static int update_hero(int input,int jump_edge){
 int cy;
 if(stage_no==2){
  if((frame_no&1)==0){
   elev_y+=elev_dir;
   if(elev_y<64) elev_dir=1;
   if(elev_y>164) elev_dir=-1;
   if(on_elevator) hero_y+=elev_dir;
  }
 }
 cy=(hero_y+6-HUD_H)>>3;
 char here=tile_at(hero_cx(),cy);
 if(here=='H'){ if(input&(MOVE_UP|MOVE_DOWN)){ if(!hammer_on) on_ladder=1; } }
 if(on_ladder){
  if(here!='H') on_ladder=0;
  else{
   hero_vy=0;
   if(input&MOVE_UP) hero_y-=1;
   if(input&MOVE_DOWN) hero_y+=1;
   if(input&MOVE_LEFT){ hero_x-=1; facing=-1; }
   if(input&MOVE_RIGHT){ hero_x+=1; facing=1; }
  }
 }
 if(!on_ladder){
  if(input&MOVE_LEFT){ hero_x-=2; facing=-1; }
  if(input&MOVE_RIGHT){ hero_x+=2; facing=1; }
  hero_x=clampi(hero_x,0,120);
  if(jump_edge){ if(grounded){ if(!hammer_on){ hero_vy=-6;
    grounded=0; jumps_count++; sfx_start(1); } } }
  hero_vy++; if(hero_vy>6) hero_vy=6;
  hero_y+=hero_vy;
  grounded=0; on_elevator=0;
  if(stage_no==2){ if(hero_vy>=0){
   if(hero_x+8>52){ if(hero_x<72){
    if(hero_y+12>=elev_y){ if(hero_y+12<elev_y+8){
     hero_y=elev_y-12; hero_vy=0; grounded=1; on_elevator=1; } }
   } }
  } }
  if(hero_vy>=0){
   if(standing()){
    int top=HUD_H+feet_ty()*8;
    if(hero_y+12>=top){ if(hero_y+12<top+7){
     /* queda alta mata */
     if(hero_vy>=6){ if(top-(hero_y+12-hero_vy)>26) return 1; }
     hero_y=top-12; hero_vy=0; grounded=1; } }
   }
  }
 }
 hero_x=clampi(hero_x,0,120);
 if(hero_y>180) return 1;
 /* esteira empurra */
 if(grounded){
  char below=tile_at(hero_cx(),feet_ty());
  if(below=='C') hero_x+=((feet_ty()>>2)&1)?1:-1;
  /* rebite pisado sai */
  if(below=='X'){
   rivet_taken[feet_ty()][hero_cx()]=1; rivets_left--;
   add_score(100); sfx_start(2);
   draw_tile(hero_cx(),feet_ty());
   if(rivets_left<=0) return 2;
  }
 }
 here=tile_at(hero_cx(),(hero_y+6-HUD_H)>>3);
 if(here=='U'){ rivet_taken[(hero_y+6-HUD_H)>>3][hero_cx()]=1;
  add_score(300); sfx_start(2);
  draw_tile(hero_cx(),(hero_y+6-HUD_H)>>3); }
 if(here=='M'){ if(!hammer_on){
  rivet_taken[(hero_y+6-HUD_H)>>3][hero_cx()]=1;
  hammer_on=1; hammer_timer=360; sfx_start(6);
  draw_tile(hero_cx(),(hero_y+6-HUD_H)>>3); draw_hud(); } }
 if(hammer_on){ hammer_timer--; if(hammer_timer<=0){ hammer_on=0; draw_hud(); } }
 /* princesa alcancada (fases 1-3) */
 if(stage_no<3){
  if(overlap(hero_x,hero_y,8,12,pauline_x,pauline_y,8,14)) return 2;
 }
 return 0;
}
static void spawn_barrel(void){
 int i,kind=0;
 if(stage_no==1) kind=2;
 else if(stage_no==2) kind=3;
 else if(stage_no==3) kind=1;
 for(i=0;i<MAXBAR;i++) if(!bar_on[i]){
  bar_on[i]=1; bar_kind[i]=kind;
  bar_x[i]=kong_x+12; bar_y[i]=kong_y+16;
  bar_dir[i]=1; bar_vy[i]=0;
  return;
 }
}
static int update_barrels(void){
 int i;
 throw_timer--;
 if(throw_timer<=0){
  throw_timer=110-level_no*8;
  if(throw_timer<45) throw_timer=45;
  spawn_barrel();
 }
 for(i=0;i<MAXBAR;i++) if(bar_on[i]){
  int ty=(bar_y[i]+8-HUD_H)>>3;
  char below=tile_at((bar_x[i]+4)>>3,ty);
  if(bar_kind[i]==1){
   /* bola de fogo persegue devagar */
   if((frame_no&1)==0){
    if(bar_x[i]<hero_x) bar_x[i]++;
    else if(bar_x[i]>hero_x) bar_x[i]--;
    if(bar_y[i]<hero_y) bar_y[i]++;
    else if(bar_y[i]>hero_y) bar_y[i]--;
   }
  } else if(solid_tile(below)){
   int top=HUD_H+ty*8;
   bar_y[i]=top-8; bar_vy[i]=0;
   bar_x[i]+=bar_dir[i]*2;
   if(bar_kind[i]==3) bar_y[i]-=((frame_no>>2)&3);
   if(bar_x[i]>=120){ bar_x[i]=120; bar_dir[i]=-1; }
   if(bar_x[i]<=0){ bar_x[i]=0; bar_dir[i]=1; }
   /* barril pode descer escada */
   if(bar_kind[i]==0){
    if(tile_at((bar_x[i]+4)>>3,ty)=='H'){ if(rnd(3)==0) bar_y[i]+=4; }
   }
  } else {
   bar_vy[i]++; if(bar_vy[i]>5) bar_vy[i]=5;
   bar_y[i]+=bar_vy[i];
   bar_x[i]+=bar_dir[i];
   if(bar_y[i]>184) bar_on[i]=0;
  }
  /* contato com o heroi */
  if(overlap(hero_x+1,hero_y+1,6,11,bar_x[i],bar_y[i],8,8)){
   if(hammer_on){
    bar_on[i]=0; add_score(300); sfx_start(5); draw_hud();
   } else if(invuln<=0) return 1;
  }
  /* pulou por cima do barril */
  if(bar_kind[i]==0){
   if(!grounded){
    if(hero_y+12<bar_y[i]+2){
     if(hero_x+4>bar_x[i]-2){ if(hero_x+4<bar_x[i]+10){
      if(bar_vy[i]!=99){ bar_vy[i]=99; barrels_jumped++;
       add_score(100); sfx_start(2); } } }
    }
   }
  }
 }
 return 0;
}
static void banner(const char *a,const char *b){
 rect_fast(14,76,100,40,COL2); draw_box(14,76,100,40,COL1);
 draw_text_c(86,a,COL1,1);
 if(b) draw_text_c(97,b,COL0,1);
}
static void game_play(void){
 int prev=0xFFFF;
 score=0; lives=3; level_no=1; stage_no=0;
 barrels_jumped=0; deaths_count=0; stages_cleared=0;
 jumps_count=0; frame_no=0; bonus_tick=0; kong_x=0;
 music_start(mus_dk_a,mus_dk_b,MUS_DK_LEN,6);
 setup_stage(); draw_stage();
 while(lives>0){
  int input=read_input(),jump_edge=0,result=0;
  if(input&(MOVE_UP|MOVE_FIRE)){ if(!(prev&(MOVE_UP|MOVE_FIRE))) jump_edge=1; }
  prev=input;
  erase_entities();
  result=update_hero(input,jump_edge);
  if(result==0) result=update_barrels();
  if(++bonus_tick>=30){ bonus_tick=0; bonus_left-=100;
   if(bonus_left<=0){ bonus_left=0; result=1; }
   draw_hud(); }
  if(invuln>0) invuln--;
  frame_no++;
  draw_entities(); music_tick(); sfx_tick(1); frame_wait();
  if(result==2){
   stages_cleared++; add_score((unsigned int)bonus_left);
   sfx_start(6); banner("FASE VENCIDA","BONUS SOMADO");
   { int i; for(i=0;i<50;i++){ music_tick(); sfx_tick(1); frame_wait(); } }
   stage_no++;
   if(stage_no>=4){ stage_no=0; level_no++;
    banner("GORILA CAIU!","NIVEL SEGUINTE");
    { int i; for(i=0;i<50;i++){ music_tick(); sfx_tick(1); frame_wait(); } } }
   setup_stage(); draw_stage(); prev=0xFFFF;
  } else if(result==1){
   lives--; deaths_count++; sfx_start(4);
   banner("VOCE MORREU",bonus_left<=0?"SEM BONUS":"CUIDADO");
   { int i; for(i=0;i<45;i++){ sfx_tick(1); frame_wait(); } }
   if(lives<=0) break;
   setup_stage(); draw_stage(); prev=0xFFFF;
  }
 }
 music_stop();
}
static void game_title(void){
 score=0; lives=3; level_no=1; stage_no=0; frame_no=0; kong_x=0;
 setup_stage(); draw_stage(); draw_entities();
 rect_fast(8,30,112,52,COL2); draw_box(8,30,112,52,COL1);
 draw_text_c(36,"DONKEY",COL3,3);
 draw_text_c(34,"DONKEY",COL1,3);
 draw_text_c(52,"KONG",COL3,3);
 draw_text_c(50,"KONG",COL1,3);
 draw_text_c(68,"CP 400 - PL48 + MC 1000",COL0,1);
 rect_fast(8,124,112,44,COL2); draw_box(8,124,112,44,COL1);
 draw_text_c(130,"SUBA E SALVE A PRINCESA",COL1,1);
 draw_text_c(139,"O P ANDA Q PULA/SOBE A DESCE",COL0,1);
 draw_text_c(148,"M TECLADO - FOGO JOYSTICK",COL1,1);
 if(hi_score>0){ draw_text(34,157,"RECORDE",COL0,1);
  draw_num(62,157,hi_score,5,COL1); }
 music_start(mus_dk_a,mus_dk_b,MUS_DK_LEN,6);
 wait_start(); music_stop();
}
static void game_over(void){
 banner("FIM DE JOGO",NULL);
 draw_text(32,122,"PONTOS",COL0,1); draw_num(60,122,score,5,COL1);
 draw_text(32,131,"FASES",COL0,1);
 draw_num(60,131,(unsigned int)stages_cleared,2,COL1);
 draw_text_c(144,"FOGO VOLTA",COL1,1);
 wait_fire();
}
