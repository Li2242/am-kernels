.PHONY: all run gdb clean latest $(ALL)

# 创建或清空.result文件（用于临时存储测试结果）
# RESULT 定义了一个临时文件 .result，用于记录每个测试用例的执行结果（成功 / 失败）。
RESULT = .result
$(shell > $(RESULT))

COLOR_RED   = \033[1;31m
COLOR_GREEN = \033[1;32m
COLOR_NONE  = \033[0m
# 找到test下到所有文件，去掉路径，去掉后缀
ALL = $(basename $(notdir $(shell find tests/. -name "*.c")))

#all 是默认总目标，依赖于$(addprefix Makefile., $(ALL)) —— 为每个测试用例生成一个临时的 Makefile.测试名,如:Makefile.dummy。
all: $(addprefix Makefile., $(ALL))
	@echo "test list [$(words $(ALL)) item(s)]:" $(ALL)

$(ALL): %: Makefile.%


# -f $@：指定使用当前目标文件（临时 Makefile）作为规则文件。
Makefile.%: tests/%.c latest
	@/bin/echo -e "NAME = $*\nSRCS = $<\ninclude $${AM_HOME}/Makefile" > $@
	@if make -s -f $@ ARCH=$(ARCH) $(MAKECMDGOALS); then \
		printf "[%14s] $(COLOR_GREEN)PASS$(COLOR_NONE)\n" $* >> $(RESULT); \
	else \
		printf "[%14s] $(COLOR_RED)***FAIL***$(COLOR_NONE)\n" $* >> $(RESULT); \
	fi
	-@rm -f Makefile.$*

run: all
	@cat $(RESULT)
	@rm $(RESULT)

gdb: all

clean:
	rm -rf Makefile.* build/

latest:
