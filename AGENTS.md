# AlgoPlasma Development and Review Rules

These rules apply to AlgoPlasma algorithms, tests, examples, documentation, and web pages. Before starting, review the relevant source code, README files, documentation, and tests. Follow any rules specific to the module.

## 1. Repository and Scope

- Verify the repository, remote URL, current branch, and PR target. For routine development, open the PR from a personal fork against the `develop` branch of the AlgoPlasma organization repository on Gitee.
- Make only changes relevant to the task and preserve existing work in the working tree. Follow the project's file naming and directory layout. Review the diff before committing and keep local configuration, temporary files, and unrelated output out of the commit.
- For tasks limited to documentation, tests, or examples, preserve solver behavior and public interfaces. If a public interface changes, describe the impact on callers in the PR and update the examples, documentation, and tests.

## 2. Contribution Records and Attribution

- When adding or editing a file, use its existing comment format, preserve earlier entries, and append the **actual contributor's formal name and edit time**. Each entry only needs the name and time. A suggested format is `YYYY-MM-DD HH:mm ±HH:mm | Contributor's English name`. You may add `Codex-assisted` when Codex helped.
- Images, binary files, third-party assets, files whose parsing would be affected by comments, and files whose contribution records would be overwritten during generation are exempt from recording the name and time of the current edit.
- Preserve the original authors, sources, and licenses. Verify the sources of papers, code, figures, tables, and data. When updating benchmark data, describe its source, how it was generated, and why it changed. Update the corresponding verification records.

## 3. Algorithms, Tests, and Examples

- Keep modules independent, interfaces clear, and dependencies explicit. Describe the purpose, applicability, inputs, and outputs. Check formulas, units, normalization, coordinates, precision, array shapes, indexing, and boundary conditions. For MPI, explain subdomain ownership and guard-cell requirements.
- In an algorithm PR, state whether numerical behavior changes and describe the impact of any change. A new algorithm should have a minimal usage example and a check that can be run on its own.
- Use `tests/` to verify correctness with clear, reproducible pass criteria. Use `examples/` to demonstrate how to call the code. Describe dependencies, inputs, the calling sequence, and what the outputs mean. Link related tests, examples, and APIs from the module page and state when a standalone test or example is absent.

## 4. Documentation and Web Pages

- **Write clearly and precisely.** Organize content around the question at hand and build from basic concepts to more advanced material. Define terms, symbols, and units when they first appear. Use technical terms where they clarify the explanation. Keep essential derivations, assumptions, and conditions of applicability. Avoid dense jargon and preemptive responses to hypothetical objections.
- **Keep the page easy to follow.** Repeat essential material from other pages when it helps the reader and link to those pages. Explain parameters and methods together in one place within a document.
- **README files.** Briefly explain the purpose, main entry points, and minimal usage. Add file roles, compiler options, and key references as needed. Use English in `README.md` and Simplified Chinese in `README.zh-CN.md`. Link the two at the top and keep their technical content consistent.
- **Sphinx and Doxygen.** Put detailed formulas, derivations, parameter tables, boundary cases, and references in Sphinx. Each public routine page should make sense on its own. Use Doxygen comments in the Fortran source to document interface purpose, parameters, precision, and units. Update the documentation when an algorithm or interface changes.
- **Bilingual pages.** Follow the existing `ap-language-switch`, `ap-lang-zh`, and `ap-lang-en` conventions. Put prose, formulas, tables, and code in the appropriate language blocks. Put `Generated API` in the English block by default. Use the Chinese block to explain purpose, calling conventions, and points to watch. Organize child pages with a `toctree`.
- **Figures and interactions.** Share the same figures between the Chinese and English pages. Use English text in figures and keep the font and weight consistent for comparable elements. Label axes and units. Use captions to explain the data source and what to look for. Distinguish measurements, analytical results, numerical results, and illustrations. At 100% browser zoom, axis titles and key annotations should be close to the size of the page body text. Tick labels and legends may be slightly smaller if they remain readable. Align figures within the page, leave adequate spacing, and place captions directly below. Use interactive figures and expandable sections where helpful.

## 5. Verification and Delivery

- Run the most relevant checks first. Expand coverage to the affected modules and pages when changing public interfaces, shared code, or navigation.
- **Keep files small.** Minimize file sizes while preserving readability, functionality, and reproducibility. Remove redundant text and keep the explanations readers need. Reuse existing images, videos, and data where possible. Generate intermediate artifacts as needed. If a change noticeably increases the repository size, state how much it adds and why in the PR.
- Build the documentation when adding or editing RST or public web content. Check language switching, navigation, links, and affected controls on the rendered pages. If a Sphinx version incompatibility is confirmed, adjust the version to match the project's dependencies and rebuild.
- Run these commands from the repository root as applicable. Use `git diff --cached --check` to check staged changes.

```bash
git diff --check
SPHINXOPTS="-W --keep-going" ./docs/make.sh
python3 -m unittest discover -s tests -p test_generate_contributors.py
python3 tools/generate_contributors.py --check
```

- Report the checks you ran, their results, and anything you could not verify. If a check fails, see whether it also fails on the target branch.

## 6. Pull Request Descriptions and Reviews

- Use the format `Number. Category: Details` to list the main changes, their effects on interfaces or behavior, and the verification results. For scientific results, include the cases, parameters, or test entry points needed to reproduce them.
- Verify the target repository, target branch, change scope, contributor names, timestamps, and contribution history. Check algorithm correctness, interface compatibility, verification coverage, and consistency between the Chinese and English content.
- Give the file location, conditions that trigger the issue, cause, and practical impact for each finding. Identify issues that need fixing before merge and suggestions that are optional.

<!-- Contribution history
2026-12-07 05:46 -08:00 | Zhongping Zhao | Codex-assisted
2026-12-07 05:59 -08:00 | Zhongping Zhao | Codex-assisted
2026-12-14 01:33 -08:00 | Zhongping Zhao | Codex-assisted
-->

<!-- Chinese translation for reference
# AlgoPlasma 开发与审查规则

本规则适用于 AlgoPlasma 的算法、测试、算例、文档和网页。开工前扫描已有的源码、README、文档和测试，并遵循模块已有的专项规则。

## 1. 仓库与改动范围

- 核对仓库、远程地址、当前分支和 PR 目标。日常开发从个人 fork 提交 PR，目标为 Gitee 组织库的 `develop`。
- 只改任务相关内容，保留工作区已有修改。沿用项目已有的文件命名和目录结构，提交前检查差异，排除本地配置、临时文件和无关输出。
- 仅改文档、测试或算例时，保持求解器行为和公开接口。改动公开接口时，在 PR 中说明对调用方的影响，并同步更新示例、文档和测试。

## 2. 贡献记录与来源

- 新增或修改文件时，沿用已有注释格式，保留历史并追加**实际贡献者的正式署名和时间**。每条记录写清署名和时间即可，可用 `YYYY-MM-DD HH:mm ±HH:mm | 贡献者英文署名`。使用 Codex 协助时，可注明 `Codex-assisted`。
- 图片、二进制、第三方资产，以及添加注释会影响解析或署名会被生成过程覆盖的文件，免记本次署名和时间。
- 保留原作者、来源和许可证。核对论文、代码、图表和数据的出处。更新基准数据时，说明来源、生成方式和变动原因，并同步校验记录。

## 3. 算法、测试与算例

- 保持模块独立、接口清晰、依赖明确。交代算法用途、适用条件和输入输出，核对公式、单位、归一化、坐标、精度、数组形状、索引和边界条件。涉及 MPI 时，说明子域归属和 `guard cells` 要求。
- 算法改动应在 PR 中说明是否改变数值行为。有变化时写清影响。新增算法应提供最小调用示例和可独立运行的验证入口。
- `tests/` 用于验证正确性，给出明确、可重复的通过判据。`examples/` 用于演示调用，写清依赖、输入、调用顺序和输出含义。模块页链接相关测试、算例和 API，缺少独立测试或算例时说明现状。

## 4. 文档与网页

- **写作简洁准确。** 围绕当前问题组织内容，由浅入深。术语、符号和单位在首次使用时解释。用专业术语说清楚问题，保留关键推导、假设和适用条件，避免堆砌术语或预先回应假设的质疑。
- **保证阅读连贯。** 可重述其他页面的必要内容，并附链接。同一篇文档集中说明参数和方法，避免反复交代。
- **README** 简要写清用途、主要入口和最小用法。按需补充文件职责、编译选项和关键参考。`README.md` 用英文，`README.zh-CN.md` 用简体中文，开头互链，技术内容一致。
- **Sphinx 和 Doxygen。** 详细公式、推导、参数表、边界情况和引用放在 Sphinx，公开例程页应能独立读懂。Fortran 接口的用途、参数、精度和单位写在源码的 Doxygen 注释中，算法或接口变化时同步更新。
- **双语页面** 沿用 `ap-language-switch`、`ap-lang-zh` 和 `ap-lang-en`。正文、公式、表格和代码放在对应语言块。`Generated API` 默认放在英文块，中文块说明用途、调用方式和注意事项。分组页用 `toctree` 组织子页面。
- **图表与互动。** 中英文页面共用同一张图，图内文字用英文，同类文字的字体和字重保持一致。标明坐标和单位，在图注中说明数据来源和读图重点，区分测量数据、解析结果、数值结果和示意图。以浏览器 100% 缩放时的显示为准，轴标题和关键标注的字号应与网页正文接近，刻度和图例可略小，以清晰易读为准。图表在页面内对齐、留白适当，图注紧随其后。按需使用互动图和折叠。

## 5. 验证与交付

- 先运行与改动最相关的检查。涉及公共接口、共享代码或导航时，扩大到受影响的模块和页面。
- **控制文件体积。** 在保证可读性、功能和结果可复现的前提下，尽量减小文件体积。文本删去冗余内容，保留阅读所需的说明。图片、视频和数据优先复用已有资源，中间产物按需生成。仓库体积明显增加时，在 PR 中说明增量和原因。
- 新增或修改 RST 或公开网页内容时，构建文档并检查生成页面的双语切换、目录、链接和受影响的控件。确认构建失败由 Sphinx 版本不兼容引起时，按项目依赖要求调整版本并重新构建。
- 常用命令从仓库根目录运行。已暂存的改动可用 `git diff --cached --check` 检查。

```bash
git diff --check
SPHINXOPTS="-W --keep-going" ./docs/make.sh
python3 -m unittest discover -s tests -p test_generate_contributors.py
python3 tools/generate_contributors.py --check
```

- 交付时报告实际执行的检查、结果和未验证项。遇到失败时，核对目标分支是否也存在同样的问题。

## 6. PR 说明与审查

- PR 说明按 `序号. 分类: 细节` 逐项写清主要改动、接口或行为影响及验证结果。涉及科学结果时，给出复现所需的工况、参数或测试入口。
- 审查时核对目标仓库、目标分支、改动范围，以及贡献者署名、时间和历史记录。检查算法正确性、接口兼容性、验证覆盖和双语一致性。
- 审查意见写明文件位置、触发条件、原因和实际影响，区分合并前需要修复的问题和可选改进。

-->
