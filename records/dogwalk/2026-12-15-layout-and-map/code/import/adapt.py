from pathlib import Path
import sys, re

root = Path(sys.argv[1])

def adapted(file):
    s = (root / file).read_text()
    s = re.sub(r"^import (SwiftData|UIKit)\n", "", s, flags=re.M)
    s = s.replace(r"@Environment(\.modelContext) private var context", "private let context = 0")
    s = re.sub(r"^ +\.(navigationBarTitleDisplayMode|textInputAutocapitalization|scrollDismissesKeyboard)\(.*\)\n", "", s, flags=re.M)
    return s

def track(s, prefix, key):
    lines = s.splitlines()
    found = [i for i, line in enumerate(lines) if line.strip().startswith(prefix)]
    assert len(found) == 1, (prefix, found)
    i, = found
    lines[i] += f'.track("{key}")'
    return '\n'.join(lines) + '\n'

# Restrict compilation to the real parent page. Stub out unused navigation destinations.
name = "ThemeAndLayoutSettingsView.swift"
s = adapted(name).split("// MARK: - 二级编排页 C")[0]
s = s.replace("EditButton().font(.caption)", "EmptyView()")
s = re.sub(r"^ +@Query\(.*\n", "    private let socialItems: [Int] = []\n", s, flags=re.M)
s = s.replace(".sheet(isPresented:", ".testSheet(isPresented:")
s = track(s, ".pickerStyle(.segmented)", "mode")
s = track(s, 'LabeledContent("快捷操作"', 'quickPin')
s = track(s, 'Toggle(moduleTitle', r'module-\(mod.kind.rawValue)')
s = track(s, 'Text("常驻保留")', r'pin-\(tab.kind.rawValue)')
s = s.replace('.labelsHidden()\n                        }\n                    }\n                }\n            } footer:', r""".labelsHidden().track("tab-\(tab.kind.rawValue)")
                        }
                    }
                }
            } footer:""")
s = track(s, 'Label(copiedPrompt', 'copy')
s = track(s, 'Label("粘贴并预览"', 'open')
s = track(s, 'Label("撤销上次主题', 'undo')
Path(name).write_text(s)

# Keep the actual editor Binding, production parse / debounce / preview / commit and file reader.
# Present inline and replace the file chooser and pasteboard with process-local fixtures.
name = "AgentLayoutImportSheet.swift"
s = adapted(name)
s = s.replace(r"@Environment(\.dismiss)", r"@Environment(\.testDismiss)")
s = s.replace(".fileImporter(isPresented:", ".testImporter(isPresented:")
s = re.sub(r" +ToolbarItem\(placement: \.keyboard\) \{.*?\n                \}", "", s, flags=re.S)
s = track(s, 'Label("粘贴 AI 回复"', 'paste')
s = track(s, 'Button("配色示例"', 'sample')
s = track(s, 'Button("布局示例"', 'layoutSample')
s = track(s, 'Button("选文件"', 'file')
s = track(s, 'Button("清空"', 'clear')
s = s.replace('        .font(.caption2)\n        .foregroundStyle(palette.primaryText)\n    }\n\n    private func card',
              '        .font(.caption2)\n        .foregroundStyle(palette.primaryText)\n        .onChange(of: rows, initial: true) { _, value in Probe.grid = value.map { $0.map(\\.kind) } }\n    }\n\n    private func card')
s = track(s, 'PhoneLayoutPreview(layout:', 'layout')
s = track(s, 'Text(parseError)', 'error')
s = track(s, 'previewSection(result)', 'preview')
s = track(s, 'Label(showsLayout || changesWatch', 'apply')
s = s.replace('.task(id: rawText)', '''.onChange(of: rawText, initial: true) { _, text in Probe.input = text }
            .onChange(of: parseError, initial: true) { _, message in Probe.message = message }
            .task(id: rawText)''')
Path(name).write_text(s)
