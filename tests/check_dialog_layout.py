"""检查 MFC 按控件序号绑定的布局表，防止新增控件导致后续规则错位。"""
from pathlib import Path
import re

text = (Path(__file__).resolve().parents[1] / 'TrafficMonitor/TrafficMonitor.rc').read_text(encoding='utf-16')
def section(key):
    start = text.index(key)
    return text[start:text.index('\nEND', start)]

controls = re.findall(r'^\s*(?:GROUPBOX|LTEXT|PUSHBUTTON|CONTROL|COMBOBOX|EDITTEXT)\s+(?:"[^"]*",)?(\w+)',
                      section('IDD_TASKBAR_SETTINGS_DIALOG DIALOGEX'), re.M)
rules = [tuple(map(int, match)) for match in re.findall(r'^\s*(\d+),\s*(\d+),\s*(\d+),\s*(\d+),?\s*$',
                      section('IDD_TASKBAR_SETTINGS_DIALOG AFX_DIALOG_LAYOUT'), re.M)]
assert len(controls) == len(rules), (len(controls), len(rules))
expected = {
    'IDC_AUTO_SWITCH_DISPLAY_PROFILE': (0, 0, 70, 0),
    'IDC_SINGLE_DISPLAY_SETTINGS': (0, 0, 35, 0),
    'IDC_MULTI_DISPLAY_SETTINGS': (35, 0, 35, 0),
    'IDC_UNIT_COMBO': (70, 0, 0, 0),
    'IDC_DIGIT_NUMBER_COMBO': (0, 0, 0, 0),
}
for name, rule in expected.items():
    assert rules[controls.index(name)] == rule, (name, rules[controls.index(name)])
print(f'PASS: {len(controls)} controls match layout records; profile and unit rules remain aligned')

