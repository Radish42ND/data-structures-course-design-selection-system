# 基于区间树与优先队列的高校选课调度系统

数据结构课程设计（选课系统）  
语言标准：C++17（g++）  
约束：不使用第三方库，不使用 STL；输入输出使用 C 标准库。

本项目实现一个命令行选课系统，支持课程/学生数据的 CSV 加载与保存、选课、退课、个人课表查询、时间冲突检测、先修课校验、候补队列、统一抽签和统计报表。

## 功能概览

- CSV 加载/保存：课程数据、学生数据
- 学生选课、退课、查询个人课表
- 选课校验：学号/课程存在性、重复选课、时间冲突、先修课
- 课程满员时进入候补队列；退课时候补自动递补
- 统一抽签：按年级与随机数生成优先级，结果可用 seed 复现
- 统计报表：课程/学生总览、热门课程 Top K、候补概况

## 目录结构

```
.
├── include/
│   ├── data.h        公共结构体、常量、错误码（Radish）
│   ├── io.h          CSV 读写接口（joker）
│   ├── course.h      查询与显示接口（joker）
│   ├── conflict.h    时间冲突与先修课校验接口（Radish）
│   ├── lottery.h     选课/退课、抽签、候补队列接口（Radish）
│   └── report.h      统计报表接口（joker）
├── src/
│   ├── main.cpp      菜单主循环（joker）
│   ├── io.cpp        CSV 读写（joker）
│   ├── course.cpp    查询、显示（joker）
│   ├── conflict.cpp  时间重叠判断、冲突检测（Radish）
│   ├── lottery.cpp   选课/退课、抽签、候补堆（Radish）
│   ├── report.cpp    统计报表（joker）
│   └── data.cpp      可选占位文件
├── data/
│   ├── courses.csv
│   └── students.csv
├── Makefile
└── README.md
```

## 构建与运行

需要支持 C++17 的 g++：

```bash
make
./ds_course
```

清理编译产物：

```bash
make clean
```

> 程序使用相对路径读取 `data/courses.csv` 和 `data/students.csv`，请在项目根目录下运行 `./ds_course`。

## 数据文件格式

### courses.csv

```csv
id,name,credit,capacity,slotCnt,slots,prereqCnt,prereqs
101,数据结构,3,50,2,1:1-2|3:5-6,0,
102,数据库原理,3,40,1,4:3-4,1,101
```

- `slots`：多个时间段用 `|` 分隔，每个时间段是 `day:start-end`。
- `day` 取 1..7（周一..周日），`start` / `end` 取 1..12。
- `prereqs`：先修课 id 用 `|` 分隔；没有先修课则留空。
- 课程名中不能出现英文逗号。

### students.csv

```csv
sid,name,grade,chosenCnt,chosen
B26011101,张三,2026,2,101|102
B26011102,李四,2026,0,
```

- `chosen`：已选课程 id 用 `|` 分隔；没有已选课程则留空。

### 示例数据说明

当前 `data/` 中提供 4 门课程和 4 名学生的示例数据：

- 课程 103（操作系统）容量为 2，初始已有 1 人选上，可用于演示候补队列；
- 课程 104（计算机网络）与课程 102（数据库原理）的时间段有重叠，可用于演示时间冲突；
- 课程 102、103 都有先修课要求，可用于演示先修课校验。

## 核心实现说明

### 固定数组

- 课程池：`Course courses[MAX_COURSES]`
- 学生池：`Student students[MAX_STUDENTS]`
- 候补队列池：`WaitList waitlists[MAX_COURSES]`，与课程下标一一对应

公共结构体、长度上限和错误码都定义在 `include/data.h`。所有数据都使用固定数组，不需要 `malloc` 或容器扩容。

### 时间冲突检测与区间树

`src/conflict.cpp` 实现以下函数：

- `interval_overlap`：两个时间段在同一天且区间相交时返回 1；端点相接也算重叠。
- `course_conflict`：两门课任意一对时间段重叠即为冲突。
- `student_conflict`：判断学生选择某门课后是否与自己已选课程冲突。
- `prereq_check`：检查学生是否已修完目标课程的全部先修课。

内部使用区间树做冲突查询。由于每周 1..7 天、每天 1..12 节，代码把时间段编码为整数区间：

```
lo = day * 100 + start
hi = day * 100 + end
```

不同星期的区间天然分离，同一天仍保持节次顺序。区间树是一棵以 `lo` 为键的二叉搜索树，额外维护每个子树的最大右端点 `maxHi`，查询时根据 `maxHi` 剪枝。树用固定数组存储，不使用 STL。

### 候补队列（优先队列）

`WaitList` 用固定数组实现大顶堆：

- `priority` 数值越大，优先级越高；
- `waitlist_top` / `waitlist_pop` 永远操作堆顶，即当前优先级最高的候补者；
- `waitlist_push` 插入后向上调整；
- `waitlist_pop` 取出堆顶后向下调整；
- `waitlist_remove` 删除任意学号后按情况向上或向下调整；
- 所有堆操作都是手写的，不使用 `std::priority_queue`。

候补队列按课程下标对应：`waitlists[i]` 是 `courses[i]` 的候补队列。

### 选课、退课与抽签

**选课 `enroll_course`**依次检查：

1. 学生、课程是否存在；
2. 是否已选该课或已经在该课程的候补队列中；
3. 与已选课程是否时间冲突；
4. 先修课是否满足；
5. 课程未满则正式选上；已满则按默认优先级加入候补。

默认优先级按 Word 文档第 10 节的暂定规则计算：

```cpp
priority = 学生年级 * 100 + (rand() % 100);
```

**退课 `drop_course`**：

1. 从学生的 `chosen` 中移除课程，并把 `enrolled` 减 1；
2. 如果该课程候补队列非空，弹出优先级最高者自动递补；
3. 递补时同步更新候补学生的 `chosen` 与课程的 `enrolled`。

递补路径（退课和抽签）都会在正式写入 `chosen` 前重新检查时间冲突与先修课；不合格的候补记录会被跳过并从该课程候补队列中移除，不再递补。

**统一抽签 `lottery_run`**：

1. 用 `srand(seed)` 初始化随机数；
2. 对每门还有空位且候补非空的课程，重新计算候补者优先级；
3. 重建大顶堆；
4. 按优先级从高到低递补到满员，未递补者继续留在候补队列中。

同一份初始数据和同一个 `seed` 会得到相同结果。默认优先级公式中的随机权重是 Word 中“待确认”项，如后续调整，只需修改 `src/lottery.cpp`。

### 不变量

选课、退课和递补必须同时维护：

- `Student.chosen`（学生已选列表）
- `Course.enrolled`（课程已选人数）

两边的数量必须始终一致；任何模块都不能只改其中一边。

## 模块分工

- **Radish（核心逻辑）**：`include/data.h`、`include/conflict.h`、`include/lottery.h`、`src/conflict.cpp`、`src/lottery.cpp`
- **joker（数据与界面）**：`include/io.h`、`include/course.h`、`include/report.h`、`src/io.cpp`、`src/course.cpp`、`src/report.cpp`、`src/main.cpp`、`Makefile`

## 当前状态

全部模块已经完成：公共数据结构、CSV 读写、课程/学生查询与显示、时间冲突检测、先修课校验、候补堆、选课/退课、统一抽签、菜单主循环和统计报表。项目可以通过 `make` 编译并运行。

## 菜单

```
1. 查看全部课程
2. 学生选课
3. 学生退课
4. 查看个人课表
5. 查询课程候补
6. 运行统一抽签
7. 统计报表
0. 保存并退出
```

## 致谢

感谢蓝色大肥鱼（deepseek harness）的付出QAQ
