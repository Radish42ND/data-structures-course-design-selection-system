# 高校选课调度系统的构建文件（模块负责人：joker）。
# 目标：
#   make        编译所有 src/*.cpp，生成项目根目录下的 ds_course；
#   make clean  删除 tmp/ 中间产物和 ds_course。
#
# 对象文件（.o）和头文件依赖文件（.d）都放在 tmp/，保持 src/ 目录干净。
# 这份 Makefile 供 macOS/Linux 的 make 使用；Dev-C++ 不使用它，而是使用项目根目录的
# ds_course.dev 工程文件（源码本身只用 C++98 兼容写法）。

# 编译器和 C++17 编译选项：开启常用警告，并使用 include/ 作为头文件目录。
CXX      = g++
CXXFLAGS = -std=c++17 -Wall -Wextra -O2 -Iinclude

# -MMD -MP：编译时顺便生成 .d 依赖文件，头文件改了也会触发重新编译。
DEPFLAGS = -MMD -MP

# 自动找出 src/ 下的全部 .cpp 文件。
SRC      = $(wildcard src/*.cpp)

# 把 src/xxx.cpp 映射为 tmp/xxx.o，并得到对应的 .d 文件。
OBJDIR   = tmp
OBJ      = $(patsubst src/%.cpp,$(OBJDIR)/%.o,$(SRC))
DEPS     = $(OBJ:.o=.d)
TARGET   = ds_course

# 默认目标：生成可执行文件。
all: $(TARGET)

# 把所有对象文件链接成可执行文件。
$(TARGET): $(OBJ)
	$(CXX) $(CXXFLAGS) -o $@ $(OBJ)

# 编译单个源文件：源文件来自 src/，输出到 tmp/。
# | $(OBJDIR) 表示“先确保 tmp 目录存在”，这样 tmp 目录不存在时也能从零编译。
$(OBJDIR)/%.o: src/%.cpp | $(OBJDIR)
	$(CXX) $(CXXFLAGS) $(DEPFLAGS) -c $< -o $@

# 如果 tmp/ 不存在就创建它。
$(OBJDIR):
	mkdir -p $(OBJDIR)

# 清理所有编译产物。
clean:
	rm -rf $(OBJDIR) $(TARGET)

# 把生成的依赖文件包含进来，使 make 能感知头文件变化。
-include $(DEPS)

.PHONY: all clean
