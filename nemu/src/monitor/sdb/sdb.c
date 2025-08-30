/***************************************************************************************
* Copyright (c) 2014-2024 Zihao Yu, Nanjing University
*
* NEMU is licensed under Mulan PSL v2.
* You can use this software according to the terms and conditions of the Mulan PSL v2.
* You may obtain a copy of Mulan PSL v2 at:
*          http://license.coscl.org.cn/MulanPSL2
*
* THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND,
* EITHER EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT,
* MERCHANTABILITY OR FIT FOR A PARTICULAR PURPOSE.
*
* See the Mulan PSL v2 for more details.
***************************************************************************************/

#include <isa.h>
#include <cpu/cpu.h>
#include <readline/readline.h>
#include <readline/history.h>
#include "sdb.h"
#include <memory/vaddr.h>

static int is_batch_mode = false;

void init_regex();
void init_wp_pool();

/* We use the `readline' library to provide more flexibility to read from stdin. */
static char* rl_gets() {
  static char *line_read = NULL;

  if (line_read) {
    free(line_read);
    line_read = NULL;
  }

  line_read = readline("(nemu) ");

  if (line_read && *line_read) {
    add_history(line_read);
  }

  return line_read;
}

//继续运行
static int cmd_c(char *args) {
  cpu_exec(-1);
  return 0;
}

//退出
static int cmd_q(char *args) {
	nemu_state.state = NEMU_QUIT;
	return -1;
}

//帮助
static int cmd_help(char *args);

//单步执行
static int cmd_si(char *args);

//打印程序状态
static int cmd_info(char *args);

//扫描内存
static int cmd_x(char *args);

//表达式求值
static int cmd_p(char *args);

//设置监视点
static int cmd_w(char *args);

//删除监视点
static int cmd_d(char *args);

static struct {
  const char *name;
  const char *description;
  int (*handler) (char *);
} cmd_table [] = {
  { "help", "Display information about all supported commands", cmd_help },
  { "c", "Continue the execution of the program", cmd_c },
  { "q", "Exit NEMU", cmd_q },
	{"si", "format:si [N] description:execute N instructions in a single step, N=1 when N is not specified", cmd_si},
	{"info", "format:info r or w  description:print the information of register or watch point",cmd_info},
	{"x", "format:x N EXPR description:find the value of EXPR and use the value as starting memory address,then output N 4 bytes in hexadecimal form", cmd_x},
	{"p", "format:p EXPR description:pinrt the value of EXPR", cmd_p},
	{"w", "format:w EXPR description:suspend the program when the value of EXPR change", cmd_w},
	{"d", "format:d N description:delete the watch point with serial N number", cmd_d},

  /* TODO: Add more commands */

};

#define NR_CMD ARRLEN(cmd_table)

static int cmd_help(char *args) {
  /* extract the first argument */
  char *arg = strtok(NULL, " ");
  int i;

  if (arg == NULL) {
    /* no argument given */
    for (i = 0; i < NR_CMD; i ++) {
      printf("%s - %s\n", cmd_table[i].name, cmd_table[i].description);
    }
  }
  else {
    for (i = 0; i < NR_CMD; i ++) {
      if (strcmp(arg, cmd_table[i].name) == 0) {
        printf("%s - %s\n", cmd_table[i].name, cmd_table[i].description);
        return 0;
      }
    }
    printf("Unknown command '%s'\n", arg);
  }
  return 0;
}

static int cmd_si(char *args){
	static uint64_t n = 1;
	static char* endptr;

	if(args != NULL){
		n = (uint64_t)strtoull(args,&endptr,0);

		if((endptr - args) != strlen(args)){
			printf("please enter a number\n");
			return 0;
		}

	}
	else n = 1;


	cpu_exec(n);
	return 0;	
}

static int cmd_info(char *args){
	if(args == NULL) printf("no argument\n");
	else if(strcmp("r",args) == 0){
		isa_reg_display();
	}
	else if(strcmp("w",args) == 0){
	
	} 
	else printf("error argument\n");

	return 0;
}

static int cmd_x(char *args){
	char * endptr;
	uint32_t N  = (uint32_t)strtoul(strtok(args," "),&endptr,0);
//	char * expr = strtok(args," ",&endptr,0);
//	word_t value = expr(strtok(args," ",&endptr,0));
	vaddr_t value = (uint32_t)strtoul(strtok(NULL," "),&endptr,0);
	int len = 4;
	for(uint32_t i = 0; i < N; ++i){
		printf(FMT_WORD":" FMT_WORD"\n",value,vaddr_read(value,len));
		value += 4;
	}

	return 0;	
}

static int cmd_p(char *args){

	return 0;	
}

static int cmd_w(char *args){

	return 0;	
}

static int cmd_d(char *args){

	return 4;	
}

void sdb_set_batch_mode() {
  is_batch_mode = true;
}

void sdb_mainloop() {
  if (is_batch_mode) {
    cmd_c(NULL);
    return;
  }

  for (char *str; (str = rl_gets()) != NULL; ) {
    char *str_end = str + strlen(str);

    /* extract the first token as the command */
    char *cmd = strtok(str, " ");
    if (cmd == NULL) { continue; }

    /* treat the remaining string as the arguments,
     * which may need further parsing
     */
    char *args = cmd + strlen(cmd) + 1;
    if (args >= str_end) {
      args = NULL;
    }

#ifdef CONFIG_DEVICE
    extern void sdl_clear_event_queue();
    sdl_clear_event_queue();
#endif

    int i;
    for (i = 0; i < NR_CMD; i ++) {
      if (strcmp(cmd, cmd_table[i].name) == 0) {
        if (cmd_table[i].handler(args) < 0) { return; }
        break;
      }
    }

    if (i == NR_CMD) { printf("Unknown command '%s'\n", cmd); }
  }
}

void init_sdb() {
  /* Compile the regular expressions. */
  init_regex();

  /* Initialize the watchpoint pool. */
  init_wp_pool();
}
