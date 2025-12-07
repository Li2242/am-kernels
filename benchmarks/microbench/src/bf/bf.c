/*
 Brainfuck-C ( http://github.com/kgabis/brainfuck-c )
 Copyright (c) 2012 Krzysztof Gabis

 Permission is hereby granted, free of charge, to any person obtaining a copy
 of this software and associated documentation files (the "Software"), to deal
 in the Software without restriction, including without limitation the rights
 to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
 copies of the Software, and to permit persons to whom the Software is
 furnished to do so, subject to the following conditions:

 The above copyright notice and this permission notice shall be included in
 all copies or substantial portions of the Software.

 THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
 FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
 AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
 LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
 OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN
 THE SOFTWARE.
*/

#include <benchmark.h>

static int ARR_SIZE;

#define CODE            ">>+>>>>>,[>+>>,]>+[--[+<<<-]<[<+>-]<[<[->[<<<+>>>>+<-]<<[>>+>[->]<<[<]" \
                        "<-]>]>>>+<[[-]<[>+<-]<]>[[>>>]+<<<-<[<<[<<<]>>+>[>>>]<-]<<[<<<]>[>>[>>" \
                        ">]<+<<[<<<]>-]]+<<<]+[->>>]>>]>>[.>>>]"

//定义 Brainfuck 的八个命令对应的内部操作码
#define OP_END          0
// > 数据指针增加
#define OP_INC_DP       1
// < 数据指针减少
#define OP_DEC_DP       2
// + 当前单元格的值增加
#define OP_INC_VAL      3
// - 当前单元格的值减少
#define OP_DEC_VAL      4
//. 输出当前单元格的值
#define OP_OUT          5
//, 输入一个值到当前单元格
#define OP_IN           6
// [ 如果当前单元格的值为 零，则跳转到匹配的 ] 之后
#define OP_JMP_FWD      7
// ] 如果当前单元格的值 非零，则跳转到匹配的 [ 之后
#define OP_JMP_BCK      8

#define SUCCESS         0
#define FAILURE         1

//编译后可存储的指令最大数量
#define PROGRAM_SIZE    4096
//编译时用于匹配 [ 和 ] 的栈大小
#define STACK_SIZE      512
//Brainfuck 数据数组的大小    
#define DATA_SIZE       4096

#define STACK_PUSH(A)   (STACK[SP++] = A)
#define STACK_POP()     (STACK[--SP])
#define STACK_EMPTY()   (SP == 0)
#define STACK_FULL()    (SP == STACK_SIZE)

struct instruction_t {
  unsigned short operator;	//操作码
  unsigned short operand;	//操作数
};

static struct instruction_t *PROGRAM;
static unsigned short *STACK;
static unsigned int SP;
static const char *code;
static char *input;

static int compile_bf() {
  unsigned short pc = 0, jmp_pc;
  for (; *code; code ++) {
    int c = *code;
	//如果pc > 指令的最大值 就退出循环
    if (pc >= PROGRAM_SIZE) break;
    switch (c) {
      case '>': PROGRAM[pc].operator = OP_INC_DP; break;
      case '<': PROGRAM[pc].operator = OP_DEC_DP; break;
      case '+': PROGRAM[pc].operator = OP_INC_VAL; break;
      case '-': PROGRAM[pc].operator = OP_DEC_VAL; break;
      case '.': PROGRAM[pc].operator = OP_OUT; break;
      case ',': PROGRAM[pc].operator = OP_IN; break;
      case '[':
        PROGRAM[pc].operator = OP_JMP_FWD;
		//栈满
        if (STACK_FULL()) {
          return FAILURE;
        }
        STACK_PUSH(pc);
        break;
      case ']':
	  //栈空
        if (STACK_EMPTY()) {
          return FAILURE;
        }
        jmp_pc = STACK_POP();
        PROGRAM[pc].operator = OP_JMP_BCK;
        PROGRAM[pc].operand = jmp_pc;
        PROGRAM[jmp_pc].operand = pc;
        break;
      default: pc--; break;
    }
    pc++;
  }
  //如果 栈不是空 或者 pc达到了 指令储存的最大值 就失败
  if (!STACK_EMPTY() || pc == PROGRAM_SIZE) {
    return FAILURE;
  }
  //最后给一个结束标志
  PROGRAM[pc].operator = OP_END;
  return SUCCESS;
}

static unsigned short *data;
static char *output;
static int noutput;

static void execute_bf() {
	//pc 当前执行指令的索引
	//ptr 当前指向Brainfunck数据数组的单元格索引
  unsigned int pc = 0, ptr = 0;
  //
  while (PROGRAM[pc].operator != OP_END && ptr < DATA_SIZE) {
    switch (PROGRAM[pc].operator) {
      case OP_INC_DP: ptr++; break;
      case OP_DEC_DP: ptr--; break;
      case OP_INC_VAL: data[ptr]++; break;
      case OP_DEC_VAL: data[ptr]--; break;
      case OP_OUT: output[noutput ++] = data[ptr]; break;
      case OP_IN: data[ptr] = *(input ++); break;
      case OP_JMP_FWD: if(!data[ptr]) { pc = PROGRAM[pc].operand; } break;
      case OP_JMP_BCK: if(data[ptr]) { pc = PROGRAM[pc].operand; } break;
      default: return;
    }
    pc++;
  }
}

//准备工作
void bench_bf_prepare() {
  ARR_SIZE = setting->size;
  SP = 0;
  PROGRAM = bench_alloc(sizeof(PROGRAM[0]) * PROGRAM_SIZE);
  STACK = bench_alloc(sizeof(STACK[0]) * STACK_SIZE);
  data = bench_alloc(sizeof(data[0]) * DATA_SIZE);
  code = CODE;
  input = bench_alloc(ARR_SIZE + 1);
  output = bench_alloc(DATA_SIZE);
  noutput = 0;

  //输入数据的生成
  bench_srand(1);
  for (int i = 0; i < ARR_SIZE; i ++) {
    input[i] = "0123456789abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ"[bench_rand() % 62];
  }
}

//测试
void bench_bf_run() {
  compile_bf();
  execute_bf();
}

//验证
int bench_bf_validate() {
  uint32_t cs = checksum(output, output + noutput);
  return noutput == ARR_SIZE && cs == setting->checksum;
}
