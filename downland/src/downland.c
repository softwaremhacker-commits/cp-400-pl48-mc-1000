/*  * DOWNLAND MC-1000 - conversao homebrew CP 400 Color/CoCo -> CCE MC-1000
 * Recriacao ORIGINAL das regras publicamente descritas do classico
 * Downland (Spectral Associates, 1983): explorar camaras
 * subterraneas, pegar a chave, abrir a porta, recolher tesouros
 * e administrar o ar, desviando de morcegos e aranhas.
 * Nenhuma ROM foi baixada; nenhum codigo, desenho, mapa ou som
 * do original foi copiado. Sequencia 01 do conjunto
 * "CP 400 - PL48 + MC 1000" (mais de 16 KB: exige ROM B + PL48).
 * Credito: Preparado por Marcelo Coelho Silva.
 * Motor dos portes provados: modo de jogo (gaming), CG6 CSS=0
 * (verde/amarelo/azul/vermelho; azul e a caverna, vermelho a
 * rocha, amarelo plataformas/tesouro, verde escadas), desenho
 * incremental com save-under, matriz direta pelo AY-3-8910 com
 * reg7 reescrito a cada varredura, IRQ propria de 368 Hz sem
 * encadear a da ROM, modo de entrada por quem comeca (Q e o
 * mesmo ponto eletrico do baixo do joystick 1).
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

static const unsigned int mus_down_a[56]={339,0,285,0,254,0,285,0,339,0,381,0,339,0,0,0,428,0,339,0,285,0,339,0,381,0,453,0,381,0,0,0,339,0,285,0,254,0,214,0,226,0,254,0,285,0,339,0,381,0,339,0,0,0,0,0};
static const unsigned int mus_down_b[56]={1017,0,0,0,1358,0,0,0,1017,0,0,0,1358,0,0,0,1281,0,0,0,855,0,0,0,1017,0,0,0,1358,0,0,0,1017,0,0,0,1017,0,0,0,1358,0,0,0,1017,0,0,0,1358,0,0,0,1281,0,0,0};
#define MUS_DOWN_LEN 56
/* 28 camaras originais: # rocha = plataforma H escada T tesouro
   K chave D porta S inicio ^ espinhos ~ lava b morcego s aranha */
static const char *const chamber_data[28][11]={
 {"................","...T..K.........","======H===......","......H...H.....","..########H#....","..........H.H...","....========H...","...H..T.....H...","###H####....H...",".S.H..........D.","################"},
 {"................","...H....K..T....",".==H========....","...H..HT........","..####H####.....","....T.H.........","....==H=====....","......H....H....",".##########H....",".S.........H..D.","################"},
 {"................","..K......H......","..=======H......",".......THH......","....####H######.","........H....H..","....=======..H..","...H....b....H..","###H######...H..",".S.H..........D.","################"},
 {"................",".....K...H....D.","=======..H....=.","....H....H......","####H##..H......","....H...H.......","..======H=====..","......T.Hb.H....","....#######H####",".S.........H....","##########~#####"},
 {"................",".......H....K...","=======H........","....T.HH........","######H####.....","..T..HH.........","..===H===.......",".....H.....H....","#######....H....",".S.........H..D.","############^###"},
 {"................","....K.H.........","======H==.......","......H....H....","..#########H##..",".......H...H....",".======H...H....",".....H.H..b.....","....#H########..",".S...H........D.","###########~####"},
 {"................","........KTH.....","....======H.....","....T..H..H.....","...####H#######.",".....H.H........","....=H=========.","....HH..^..T....","...#H##########.",".S..H.........D.","#########^######"},
 {"................","..K......H....D.","...======H=...=.","...H.....H......",".##H#########...","...H.......H....","..=========H=...",".....^..H..T.b..","....####H####...",".S......H.......","###########~####"},
 {"................","..........K.H...","..==========H...",".....H...s..H...","#####H####..H...",".....H....H.T...","...=======H===..","..H.......H^....","..H.###########.",".SH...........D.","####^###########"},
 {"................","..K.........H...","==========..H...","....HT......H...","####H##.....H...","...HH...b.......","...H=======.....","...H.T...^.H....","...########H##..",".S.........H..D.","############~###"},
 {"................","...T.....HK.....","========.H......","....Hs...H.b....","....H######.....","..T.H...........","..==H=========..","....HH..........",".####H####......",".S...H........D.","######^###^#####"},
 {"................",".....H......K.D.",".====H=======.=.",".....H..........","....#H##########",".....H...H..T...","....=====H====..","...H..s..H^.....","..#H#######.....",".S.H............","###~#########~##"},
 {"................",".........K...H..","..=======....H..",".......H.....H..","#######H.....H..",".......Hs.H.....","..========H==...","....H....bH.^...","..##H########...",".S..H.........D.","#####^#######^##"},
 {"................","...K.....H.T....","..=======H====..","...T.....HsH....","...########H##..","....T......HH...","...=========H=..",".....H^.....H...","..###H########..",".S...H........D.","#####~###~######"},
 {"................","....H..T.K......","====H======.....","....H...H.s.....","..######H##.....","...H....H.......","===H====H.......","...H.^.H........","...####H######..",".S.....H......D.","####^#######^###"},
 {"................","...H..K.......D.","===H=====.....=.","...H.....Hs.....","#########H......",".......H.H...T..","...====H=======.","..H.^..H........","..H#########....",".SH.............","##########~~####"},
 {"................","...K...T.H......","....=====H====..","........TH......","..#######H#.....","..HT.....H......","..H=========....","..H^.b..H...s...","########H##.....",".S......H.....D.","#####^#######^##"},
 {"................","..K........H....",".==========H=...","....H......H....","....H######H....","....H..T..H.....",".=========H.....","......^.sHH.....","..#######HH.....",".S.......H....D.","#####~######~###"},
 {"................","...K...TH.......","...=====H=====..","....b..HH.......",".######H#.......",".......H...H....","========...H....","......b..^.H....","..########.H....",".S.........H..D.","###^#########^##"},
 {"................","....K.T.......D.","...=H=======..=.",".T..H......H....","###########H....","....bT..s.HH....","==========HH....","....T...^.HH....","..#########H#...",".S.........H....","###~####~#######"},
 {"................",".......H...K....",".======H=====...",".......H....s...",".######H#.......",".....H.H........","..===H===.......",".....HHT....b...","....##H#######..",".S....H.......D.","#####^##^#######"},
 {"................","...........K....","========...H....",".........T.H.H..",".##########H.H..","........Hb...H..","...=====H====H..","..H^...THs...b..","..H############.",".SH...........D.","###~####~###~###"},
 {"................","........K..T.H..","....=========H==","....b..T..H..H..","..########H..H..","......bH..H.....","..=====H=.H.....","...^T..H...H.s..",".##########H....",".S.........H..D.","####^#^#^#######"},
 {"................","........HK...TD.","....====H======.","......b.HHT.....","...######H#.....","........bT..H...",".===========H...","...HT.......H...",".##H#######.H...",".S.H............","#####~######~~##"},
 {"................","..H........K....","..H.===========.","..H....H....b...","..H.###H#######.","....b..H.T.s.H..","..===========H..",".....^T....H.H..","...#######.H.H..",".S.........H..D.","#####^####^##^##"},
 {"................",".......K..H.....","=========.H.....",".......T.HH..b..","...######H#.....",".......sTH......","....=====H===...","....b.T..H..H...","....########H...",".S..........H.D.","######~##~######"},
 {"................","....K....T...H..",".==========..H..","....b.....H..H..","....######H###..","....H.b...H.....","...=H==========.","....H...T.......",".###H#####......",".S..H.........D.","#####^#######^##"},
 {"................","......T...K..HD.","===========..H=.",".....HTb.....H..","...##H######.H..",".....H....H.....",".=========H.....","....^T....HH.b..","########..HH....",".S.........H....","####~###~####~##"},
};
static const char *const chamber_names[28]={"ENTRADA","GALERIA UMIDA","POCO SECO","SALA DAS GOTAS","CORREDOR BAIXO","CAMARA DO ECO","FENDA ESTREITA","SALAO DE PEDRA","GALERIA FUNDA","POCO DAS ARANHAS","SALA DO RIO","CORREDOR DO VENTO","CAMARA ESCURA","GALERIA ALTA","POCO VELHO","SALA DOS MORCEGOS","FENDA LONGA","SALAO FRIO","GALERIA TORTA","CAMARA DO TESOURO","POCO SEM FUNDO","SALA DE CRISTAL","CORREDOR FINAL","GALERIA QUENTE","CAMARA SELADA","POCO DO REI","SALA DA CHAVE","ULTIMA CAMARA"};

/* DOWNLAND MC-1000 - jogo (motor comum acima) */
#define TILE_W 8
#define TILE_H 16
#define HUD_H 16
int hero_x,hero_y,chamber_no,keys_held,treasures_found,deaths_count;
int chambers_cleared,jumps_count,air_left,enemy_x[4],enemy_y[4];
static int hero_vy,grounded,on_ladder,facing,invuln,frame_no;
static int taken[11][16];
static int enemy_kind[4],enemy_base_y[4],enemy_dir[4],enemy_on[4];
static int start_x,start_y;
static const char *const spr_hero[2][14]={
 {"..1111..",".111111.",".131131.","..1111..",".000000.","00000000","0.0000.0","..0000..","..3333..",".33..33.",".3....3.",".3....3.","33....33","........"},
 {"..1111..",".111111.",".131131.","..1111..",".000000.","00000000","0.0000.0","..0000..","..3333..","..3333..",".3.33.3.","3..33..3","3......3","........"}};
static const char *const spr_bat[8]={
 "33....33","333..333",".333333.","..3113..","..3333..","...33...","..3..3..","........"};
static const char *const spr_spider[10]={
 "...11...","..1111..",".131131.","11111111","1.1111.1","1..11..1","...11...","..1..1..",".1....1.","........"};
static const char *const spr_key[8]={
 ".111....","1...1...","1...1111",".111.1.1",".....1..","........","........","........"};
static const char *const spr_gem[8]={
 "...11...","..1111..",".113311.","11111111",".111111.","..1111..","...11...","........"};
static char tile_at(int tx,int ty){
 if(tx<0) return '#'; if(tx>15) return '#';
 if(ty<0) return '.'; if(ty>10) return '#';
 if(taken[ty][tx]) return '.';
 return chamber_data[chamber_no][ty][tx];
}
static int solid_tile(char t){
 if(t=='#') return 1; if(t=='=') return 1; return 0; }
static int tile_px(int tx){ return tx*TILE_W; }
static int tile_py(int ty){ return HUD_H+ty*TILE_H; }
static void draw_tile(int tx,int ty){
 char t=tile_at(tx,ty); int x=tile_px(tx),y=tile_py(ty),i;
 rect_fast(x,y,8,16,COL2);
 if(t=='#'){
  rect_fast(x,y,8,16,COL3);
  plot(x+1,y+3,COL2); plot(x+5,y+7,COL2); plot(x+2,y+11,COL2);
  rect_fast(x,y,8,2,COL1);
 } else if(t=='='){
  rect_fast(x,y,8,4,COL1); rect_fast(x,y+4,8,2,COL3);
 } else if(t=='H'){
  rect_fast(x+1,y,2,16,COL0); rect_fast(x+5,y,2,16,COL0);
  for(i=0;i<4;i++) rect_fast(x+1,y+2+i*4,6,1,COL0);
 } else if(t=='^'){
  for(i=0;i<4;i++){ plot(x+i*2,y+15,COL1); plot(x+i*2+1,y+12,COL1);
   plot(x+i*2+1,y+9,COL1); }
  rect_fast(x,y+14,8,2,COL3);
 } else if(t=='~'){
  rect_fast(x,y+8,8,8,COL3);
  for(i=0;i<8;i+=2) plot(x+i,y+7,COL1);
 } else if(t=='D'){
  rect_fast(x,y,8,16,COL0); draw_box(x,y,8,16,COL1);
  plot(x+5,y+8,COL1);
  if(!keys_held) draw_map(x,y+4,spr_key,8,0);
 } else if(t=='K'){
  draw_map(x,y+4,spr_key,8,0);
 } else if(t=='T'){
  draw_map(x,y+6,spr_gem,8,0);
 } else if(t=='.'){
  if(((tx*7+ty*13+chamber_no)%9)==0) plot(x+3,y+5,COL0);
 }
}
static void draw_hud(void){
 rect_fast(0,0,128,HUD_H,COL2);
 draw_text(2,2,"PONTOS",COL0,1); draw_num(28,2,score,5,COL1);
 draw_text(56,2,"VIDAS",COL0,1); draw_num(80,2,(unsigned int)lives,1,COL1);
 draw_text(90,2,"CAM",COL0,1); draw_num(104,2,(unsigned int)(chamber_no+1),2,COL1);
 draw_text(2,9,"AR",COL0,1);
 rect_fast(14,9,60,5,COL3);
 rect_fast(14,9,clampi(air_left/3,0,60),5,COL0);
 if(keys_held) draw_map(80,7,spr_key,8,0);
 draw_text(92,9,"TES",COL0,1); draw_num(108,9,(unsigned int)treasures_found,2,COL1);
}
static void setup_chamber(void){
 int tx,ty,ne=0;
 clear_saves();
 for(ty=0;ty<11;ty++) for(tx=0;tx<16;tx++){
  taken[ty][tx]=0;
  { char t=chamber_data[chamber_no][ty][tx];
    if(t=='S'){ start_x=tile_px(tx); start_y=tile_py(ty)+2; }
    if(t=='b'){ if(ne<4){ enemy_kind[ne]=1; enemy_x[ne]=tile_px(tx);
      enemy_y[ne]=tile_py(ty)+4; enemy_base_y[ne]=enemy_y[ne];
      enemy_dir[ne]=1; enemy_on[ne]=1; ne++; } }
    if(t=='s'){ if(ne<4){ enemy_kind[ne]=2; enemy_x[ne]=tile_px(tx);
      enemy_y[ne]=tile_py(ty)+2; enemy_base_y[ne]=enemy_y[ne];
      enemy_dir[ne]=1; enemy_on[ne]=1; ne++; } }
  }
 }
 for(;ne<4;ne++) enemy_on[ne]=0;
 hero_x=start_x; hero_y=start_y; hero_vy=0; grounded=0;
 on_ladder=0; facing=1; invuln=60;
}
static void draw_chamber(void){
 int tx,ty;
 fill_screen(COL2);
 for(ty=0;ty<11;ty++) for(tx=0;tx<16;tx++) draw_tile(tx,ty);
 draw_hud();
 rect_fast(0,186,128,6,COL2);
 draw_text_c(187,chamber_names[chamber_no],COL1,1);
}
static void draw_entities(void){
 int i;
 for(i=0;i<4;i++) if(enemy_on[i]){
  save_under(i,enemy_x[i],enemy_y[i],8,12);
  if(enemy_kind[i]==1) draw_map(enemy_x[i],enemy_y[i],spr_bat,8,0);
  else { draw_line(enemy_x[i]+4,enemy_base_y[i],enemy_x[i]+4,enemy_y[i],COL1);
         draw_map(enemy_x[i],enemy_y[i],spr_spider,10,0); }
 }
 if(invuln>0){ if(frame_no&2) return; }
 save_under(8,hero_x,hero_y,8,14);
 draw_map(hero_x,hero_y,spr_hero[(frame_no>>3)&1],14,facing<0);
}
static void erase_entities(void){
 int i;
 restore_under(8);
 for(i=3;i>=0;i--) if(enemy_on[i]){
  restore_under(i);
  if(enemy_kind[i]==2)
   draw_line(enemy_x[i]+4,enemy_base_y[i],enemy_x[i]+4,enemy_y[i],COL2);
 }
}
static int hero_tile_x(void){ return (hero_x+4)>>3; }
static int hero_feet_ty(void){ return (hero_y+14-HUD_H)>>4; }
static int standing_on_solid(void){
 int ty=hero_feet_ty();
 char a=tile_at(hero_x>>3,ty),b=tile_at((hero_x+7)>>3,ty);
 if(solid_tile(a)) return 1;
 if(solid_tile(b)) return 1;
 return 0;
}
/* devolve 0 normal, 1 morreu, 2 porta aberta */
static int update_hero(int input,int jump_edge){
 int cx=hero_tile_x(),cy=(hero_y+7-HUD_H)>>4;
 char here=tile_at(cx,cy),below=tile_at(cx,hero_feet_ty());
 if(here=='H'){ if(input&(MOVE_UP|MOVE_DOWN)) on_ladder=1; }
 if(on_ladder){
  if(here!='H') on_ladder=0;
  else {
   hero_vy=0;
   if(input&MOVE_UP) hero_y-=2;
   if(input&MOVE_DOWN) hero_y+=2;
   if(input&MOVE_LEFT){ hero_x-=2; facing=-1; }
   if(input&MOVE_RIGHT){ hero_x+=2; facing=1; }
   if(jump_edge){ on_ladder=0; hero_vy=-7; jumps_count++; sfx_start(1); }
  }
 }
 if(!on_ladder){
  if(input&MOVE_LEFT){ hero_x-=2; facing=-1; }
  if(input&MOVE_RIGHT){ hero_x+=2; facing=1; }
  hero_x=clampi(hero_x,0,120);
  if(jump_edge){ if(grounded){ hero_vy=-8; grounded=0;
    jumps_count++; sfx_start(1); } }
  hero_vy++; if(hero_vy>7) hero_vy=7;
  hero_y+=hero_vy;
  grounded=0;
  if(hero_vy>=0){
   int feet=hero_y+14;
   int ty=(feet-HUD_H)>>4;
   if(standing_on_solid()){
    int top=HUD_H+ty*TILE_H;
    if(feet>=top){ if(feet<top+10){ hero_y=top-14; hero_vy=0; grounded=1; } }
   }
  } else {
   int ty=(hero_y-HUD_H)>>4;
   if(solid_tile(tile_at(hero_x>>3,ty))){ hero_y=HUD_H+(ty+1)*TILE_H; hero_vy=0; }
   else if(solid_tile(tile_at((hero_x+7)>>3,ty))){
    hero_y=HUD_H+(ty+1)*TILE_H; hero_vy=0; }
  }
 }
 hero_x=clampi(hero_x,0,120);
 if(hero_y<HUD_H) hero_y=HUD_H;
 if(hero_y>178) return 1;
 /* perigos e coletas no tile do corpo/pes */
 here=tile_at(hero_tile_x(),(hero_y+10-HUD_H)>>4);
 below=tile_at(hero_tile_x(),hero_feet_ty());
 if(here=='^') return 1;
 if(here=='~') return 1;
 if(below=='^'){ if(grounded) return 1; }
 if(below=='~'){ if(grounded) return 1; }
 if(here=='K'){ taken[(hero_y+10-HUD_H)>>4][hero_tile_x()]=1;
  keys_held=1; add_score(100); sfx_start(2);
  draw_tile(hero_tile_x(),(hero_y+10-HUD_H)>>4); draw_hud(); }
 if(here=='T'){ taken[(hero_y+10-HUD_H)>>4][hero_tile_x()]=1;
  treasures_found++; add_score(250); air_left+=90;
  if(air_left>270) air_left=270;
  sfx_start(2); draw_tile(hero_tile_x(),(hero_y+10-HUD_H)>>4); draw_hud(); }
 if(here=='D'){ if(keys_held) return 2; }
 return 0;
}
static void update_enemies(void){
 int i;
 for(i=0;i<4;i++) if(enemy_on[i]){
  if(enemy_kind[i]==1){
   enemy_x[i]+=enemy_dir[i];
   if(enemy_x[i]>116) enemy_dir[i]=-1;
   if(enemy_x[i]<4) enemy_dir[i]=1;
   enemy_y[i]=enemy_base_y[i]+(((frame_no+i*7)%24)<12?
     ((frame_no+i*7)%12):(12-((frame_no+i*7)%12)))-6;
  } else {
   enemy_y[i]+=enemy_dir[i];
   if(enemy_y[i]>enemy_base_y[i]+34) enemy_dir[i]=-1;
   if(enemy_y[i]<enemy_base_y[i]) enemy_dir[i]=1;
  }
 }
}
static int enemy_hit(void){
 int i;
 if(invuln>0) return 0;
 for(i=0;i<4;i++) if(enemy_on[i])
  if(overlap(hero_x+1,hero_y+1,6,12,enemy_x[i],enemy_y[i],8,9)) return 1;
 return 0;
}
static void banner(const char *a,const char *b){
 rect_fast(14,70,100,44,COL2); draw_box(14,70,100,44,COL1);
 draw_text_c(80,a,COL1,1);
 if(b) draw_text_c(92,b,COL0,1);
}
static void game_play(void){
 int prev=0xFFFF,air_tick=0;
 score=0; lives=3; level_no=1; chamber_no=0; keys_held=0;
 treasures_found=0; deaths_count=0; chambers_cleared=0;
 jumps_count=0; air_left=270; frame_no=0;
 music_start(mus_down_a,mus_down_b,MUS_DOWN_LEN,7);
 setup_chamber(); draw_chamber();
 while(lives>0){
  int input=read_input(),jump_edge=0,result=0;
  if(input&(MOVE_UP|MOVE_FIRE)){ if(!(prev&(MOVE_UP|MOVE_FIRE))) jump_edge=1; }
  prev=input;
  erase_entities();
  result=update_hero(input,jump_edge);
  update_enemies();
  if(result==0){ if(enemy_hit()) result=1; }
  if(++air_tick>=10){ air_tick=0; air_left--;
   if(air_left<=0) result=1;
   if((air_left%3)==0) draw_hud(); }
  if(invuln>0) invuln--;
  frame_no++;
  draw_entities(); music_tick(); sfx_tick(1); frame_wait();
  if(result==2){
   chambers_cleared++; add_score(500); keys_held=0;
   sfx_start(6); banner("CAMARA VENCIDA","+500 PONTOS");
   { int i; for(i=0;i<45;i++){ music_tick(); sfx_tick(1); frame_wait(); } }
   chamber_no++;
   if(chamber_no>=28){ chamber_no=0; level_no++; lives++;
    banner("VOCE ESCAPOU!","NIVEL SEGUINTE +1 VIDA");
    { int i; for(i=0;i<60;i++){ music_tick(); sfx_tick(1); frame_wait(); } } }
   air_left=270; setup_chamber(); draw_chamber(); prev=0xFFFF;
  } else if(result==1){
   lives--; deaths_count++; sfx_start(4);
   banner("VOCE MORREU",air_left<=0?"SEM AR":"CUIDADO");
   { int i; for(i=0;i<40;i++){ sfx_tick(1); frame_wait(); } }
   if(lives<=0) break;
   air_left=270; keys_held=0; setup_chamber(); draw_chamber(); prev=0xFFFF;
  }
 }
 music_stop();
}
static void game_title(void){
 chamber_no=0; score=0; lives=3; level_no=1; keys_held=0;
 treasures_found=0; air_left=270; frame_no=0;
 setup_chamber(); draw_chamber();
 rect_fast(8,26,112,58,COL2); draw_box(8,26,112,58,COL1);
 draw_text_c(34,"DOWNLAND",COL3,3);
 draw_text_c(32,"DOWNLAND",COL1,3);
 draw_text_c(54,"CP 400 - PL48 + MC 1000",COL0,1);
 draw_text_c(64,"PEGUE A CHAVE E SAIA",COL1,1);
 draw_text_c(73,"TESOURO DA AR E PONTOS",COL0,1);
 rect_fast(8,140,112,40,COL2); draw_box(8,140,112,40,COL1);
 draw_text_c(146,"O P ANDA Q PULA/SOBE",COL1,1);
 draw_text_c(155,"A DESCE ESCADA M PULA",COL0,1);
 draw_text_c(164,"M TECLADO - FOGO JOYSTICK",COL1,1);
 if(hi_score>0){ draw_text(34,172,"RECORDE",COL0,1);
  draw_num(62,172,hi_score,5,COL1); }
 music_start(mus_down_a,mus_down_b,MUS_DOWN_LEN,7);
 draw_entities();
 wait_start();
 music_stop();
}
static void game_over(void){
 banner("FIM DE JOGO",NULL);
 draw_text(34,92,"PONTOS",COL0,1); draw_num(62,92,score,5,COL1);
 draw_text(34,101,"CAMARAS",COL0,1);
 draw_num(66,101,(unsigned int)chambers_cleared,2,COL1);
 draw_text_c(128,"FOGO VOLTA",COL1,1);
 wait_fire();
}
