# 课程设计文档

本目录集中存放课程设计的报告、汇报 PPT、模板和制作素材。除本说明和小组分工文档外，其余文件按仓库根目录的 `.gitignore` 保留在本地，不纳入版本控制。

## 文件说明

- `数据结构课程设计报告.docx`：课程设计报告（23 页）。
- `数据结构课程设计汇报.pptx`：15 分钟答辩汇报，21 页，含逐页讲稿备注。
- `数据结构大作业汇报高:阮.pptx`：高子涵、阮懿绵的修改版，是最终汇报的合并来源。
- `附录1 课程设计报告模板（2026-12）(1).docx`：学校报告模板。
- `数据结构课程设计-小组作业分工.docx`：小组分工记录。
- `report_work/`：报告和 PPT 的生成脚本、图表与截图素材。
- `演示/`：大顶堆、区间树的本地互动演示 HTML、截图和讲解卡（不纳入版本控制）。

## 重新生成

在仓库根目录运行以下命令（需要能导入 `python-docx` 和 `python-pptx` 的 Python）：

```bash
python3 docs/report_work/build_report.py
python3 docs/report_work/build_ppt.py
python3 docs/report_work/merge_ppt.py
```

`build_ppt.py` 会先生成合并前的底稿 `report_work/ppt_before_merge.pptx`，`merge_ppt.py` 再把高子涵、阮懿绵的修改版合入，生成最终的 `数据结构课程设计汇报.pptx`。
