#include <am.h>
#include <klib.h>
#include <klib-macros.h>

#define FPS            30
//字符生成数量
#define CPS             1
#define CHAR_W          8
#define CHAR_H         16
#define NCHAR         128
#define COL_WHITE    0xeeeeee
#define COL_RED      0xff0033
#define COL_GREEN    0x00cc33
#define COL_PURPLE   0x2a0a29
//自己加的颜色
#define COL_PINK     0xff66cc  // 浅粉色
#define COL_BLUE     0x0066ff  // 亮蓝色

enum { WHITE = 0, RED, GREEN, PURPLE };
//一个字符的结构体
struct character {
  char ch;
  int x, y, v, t;
} chars[NCHAR];

int screen_w, screen_h, hit, miss, wrong;
//颜色索引， 字符索引， 像素索引
uint32_t texture[3][26][CHAR_W * CHAR_H], blank[CHAR_W * CHAR_H];

//输出最小值
int min(int a, int b) {
  return (a < b) ? a : b;
}

//生成随机数
int randint(int l, int r) {
  return l + (rand() & 0x7fffffff) % (r - l + 1);
}

//随机生成一个字母
void new_char() {
  for (int i = 0; i < LENGTH(chars); i++) {
    struct character *c = &chars[i];
	//随机生成一个随机字母，x轴位置固定，y轴为0在顶部
    if (!c->ch) {
		c->ch = 'A' + randint(0, 25);
		c->x = randint(0, screen_w - CHAR_W);
		c->y = 0;
		//下落速度
		c->v = (screen_h - CHAR_H + 1) / randint(FPS * 3 / 2, FPS * 2);
		c->t = 0;
		return;
    }
  }
}

//游戏逻辑更新
void game_logic_update(int frame) {
  if (frame % (FPS / CPS) == 0) new_char();
  //对每一个字符进行更新
  for (int i = 0; i < LENGTH(chars); i++) {
    struct character *c = &chars[i];
    if (c->ch) {
      if (c->t > 0) {
		//触底时不会直接清楚，而是等一会
        if (--c->t == 0) {
          c->ch = '\0';
        }
      } else {
		//移动
        c->y += c->v;
		//触顶清空
        if (c->y < 0) {
          c->ch = '\0';
        }
		//字符触底，设置一个t，等会再清空
        if (c->y + CHAR_H >= screen_h) {
          miss++;
          c->v = 0;
		  //确保对齐
          c->y = screen_h - CHAR_H;
          c->t = FPS;
        }
      }
    }
  }
}

void render(uint32_t blank_line_blue[], uint32_t blank_line_pink[]) {
	//记录了上一帧所有字符的xy位置
	static int x[NCHAR], y[NCHAR], n = 0;
	
// =========================在更新所以东西前，先更新了一下背景========================
	for (int y = 0; y < screen_h/2; y ++){
		io_write(AM_GPU_FBDRAW, 0, y, blank_line_blue, screen_w, 1, false);
		io_write(AM_GPU_FBDRAW, 0, y + screen_h / 2, blank_line_pink, screen_w, 1, false);
	}
	for (int i = 0; i < n; i++) {
		io_write(AM_GPU_FBDRAW, x[i], y[i], blank, CHAR_W, CHAR_H, false);
	}
// =========================================================================
	n = 0;
	for (int i = 0; i < LENGTH(chars); i++) {
		struct character *c = &chars[i];
		if (c->ch) {
			x[n] = c->x; 
			y[n] = c->y; 
			n++;
			//选择使用那一套字符
			int col = (c->v > 0) ? WHITE : (c->v < 0 ? GREEN : RED);
			io_write(AM_GPU_FBDRAW, c->x, c->y, texture[col][c->ch - 'A'], CHAR_W, CHAR_H, false);
		}
	}
	//刷新
	io_write(AM_GPU_FBDRAW, 0, 0, NULL, 0, 0, true);
	//输出信息
	for (int i = 0; i < 40; i++) putch('\b');
	printf("Hit: %d; Miss: %d; Wrong: %d", hit, miss, wrong);
}

//检查是否按对了
void check_hit(char ch) {
  int m = -1; //最佳匹配的索引
  for (int i = 0; i < LENGTH(chars); i++) {
    struct character *c = &chars[i];
	//找到最靠下的那个字符
    if (ch == c->ch && c->v > 0 && (m < 0 || c->y > chars[m].y)) {
      m = i;
    }
  }
  if (m == -1) {
    wrong++;
  } else {
    hit++;
	//速度反向实现命中效果
    chars[m].v = -(screen_h - CHAR_H + 1) / (FPS);
  }
}


void video_init() {
	//读出屏幕大小
	screen_w = io_read(AM_GPU_CONFIG).width;
	screen_h = io_read(AM_GPU_CONFIG).height;

	extern char font[];
	for (int i = 0; i < CHAR_W * CHAR_H; i++){
		blank[i] = COL_PINK;
	}

	uint32_t blank_line_blue[screen_w];
	uint32_t blank_line_pink[screen_w];
	for (int i = 0; i < screen_w; i++){
		//背景颜色
		blank_line_blue[i] = COL_BLUE;
		blank_line_pink[i] = COL_PINK;
	}
	
	//居然是在一行一行写入
	for (int y = 0; y < screen_h/2; y ++){
		io_write(AM_GPU_FBDRAW, 0, y, blank_line_blue, screen_w, 1, false);
		io_write(AM_GPU_FBDRAW, 0, y + screen_h / 2, blank_line_pink, screen_w, 1, false);
	}

	for (int ch = 0; ch < 26; ch++) {
		//获得front中具体要涂的颜色
		char *c = &font[CHAR_H * ch];
		//初始化3套字符的颜色
		for (int i = 0, y = 0; y < CHAR_H; y++){
			for (int x = 0; x < CHAR_W; x++, i++) {
				int t = (c[y] >> (CHAR_W - x - 1)) & 1;
				texture[WHITE][ch][i] = t ? COL_WHITE : COL_PURPLE;
				texture[GREEN][ch][i] = t ? COL_GREEN : COL_PURPLE;
				texture[RED  ][ch][i] = t ? COL_RED   : COL_PURPLE;
			}
		}
	}
}

char lut[256] = {
	[AM_KEY_A] = 'A', [AM_KEY_B] = 'B', [AM_KEY_C] = 'C', [AM_KEY_D] = 'D',
	[AM_KEY_E] = 'E', [AM_KEY_F] = 'F', [AM_KEY_G] = 'G', [AM_KEY_H] = 'H',
	[AM_KEY_I] = 'I', [AM_KEY_J] = 'J', [AM_KEY_K] = 'K', [AM_KEY_L] = 'L',
	[AM_KEY_M] = 'M', [AM_KEY_N] = 'N', [AM_KEY_O] = 'O', [AM_KEY_P] = 'P',
	[AM_KEY_Q] = 'Q', [AM_KEY_R] = 'R', [AM_KEY_S] = 'S', [AM_KEY_T] = 'T',
	[AM_KEY_U] = 'U', [AM_KEY_V] = 'V', [AM_KEY_W] = 'W', [AM_KEY_X] = 'X',
  	[AM_KEY_Y] = 'Y', [AM_KEY_Z] = 'Z',
};

int main() {
	ioe_init();
	//初始化了，背景板，3套字符颜色，以及拖尾
	video_init();

	panic_on(!io_read(AM_TIMER_CONFIG).present, "requires timer");
	panic_on(!io_read(AM_INPUT_CONFIG).present, "requires keyboard");

	printf("Type 'ESC' to exit\n");

	int current = 0, rendered = 0;
	uint64_t t0 = io_read(AM_TIMER_UPTIME).us;

	uint32_t blank_line_blue[screen_w];
	uint32_t blank_line_pink[screen_w];
	for (int i = 0; i < screen_w; i++){
		//背景颜色
		blank_line_blue[i] = COL_BLUE;
		blank_line_pink[i] = COL_PINK;
	}

  while (1) {
	//现在是第几帧
    int frames = (io_read(AM_TIMER_UPTIME).us - t0) / (1000000 / FPS);

	//更新所有字符的位置
    for (; current < frames; current++) {
      game_logic_update(current);
    }
	
	while (1) {
		AM_INPUT_KEYBRD_T ev = io_read(AM_INPUT_KEYBRD);
		//没按下退出
		if (ev.keycode == AM_KEY_NONE) break;
		//按下esc键直接结束程序
		if (ev.keydown && ev.keycode == AM_KEY_ESCAPE) halt(0);
		//按下啦！！！！
		if (ev.keydown && lut[ev.keycode]) {
			check_hit(lut[ev.keycode]);
		}
    };
	//更新所有字符
    if (current > rendered) {
		//将更新的所有字符的位置都进行显示
      render(blank_line_blue,blank_line_pink);
      rendered = current;
    }
  }
}
