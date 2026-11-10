import json, html, uuid
from pathlib import Path
uid=lambda label:str(uuid.uuid5(uuid.NAMESPACE_URL,'https://folimere.test/ui-edge-cases/'+label))
def para(s): return '<p>'+html.escape(s)+'</p>'
def doc(s): return '<html><head><meta charset="utf-8"></head><body style="font-family:Georgia;font-size:14pt">'+s+'</body></html>'
long='The chapter whose title continues beyond the comfortable width of the manuscript sidebar and should remain identifiable when the window becomes narrow'
chapters=[{'id':uid('chapter'+str(i)), 'title':t} for i,t in enumerate(['00 · Start here — testing guide','01 · '+long,'02 · Formatting & selection','03 · Languages — 日本語 · العربية · हिन्दी','04 · Long prose and scrolling','05 · Empty chapter — add your first scene','06 · Duplicate names','07 · Inspector pressure','08 · Many scenes','09 · Symbols & punctuation','10 · Alternate endings','11 · Final empty chapter'])]
characters=[]
for i in range(20):
    name=['Mira','Mira','Alexandria-of-the-Extremely-Long-Character-Name-That-Should-Not-Break-The-Profile-Tabs','ليلى — Layla','葵 — Aoi','अनन्या — Ananya'][i%6]
    characters.append(dict(id=uid('character'+str(i)),name=name+(f' {i+1}' if i>5 else ''),aliases='The Cartographer; M.; '+('AliasWithoutBreaks'*12 if i==2 else 'North'),pronouns='they/them',role='Supporting character' if i else 'Protagonist',group='Travellers of the northern line',description=('Synthetic profile. This character exists only to exercise layout, wrapping and search.\n'*20 if i==2 else 'A fictional passenger in a UI test project.'),motivation='Find the missing platform before dawn.',notes='CHARACTER-ONLY-NEEDLE — this should be searchable, but absent from manuscript export.\n'+('Notes with long lines and ordinary spaces. '*40 if i==2 else 'Synthetic notes.')))
scenes=[]; occurrences=[]
def add(title,body,chapter=0,synopsis='',notes='',status='Draft',cast=None):
    i=len(scenes); scene=dict(id=uid('scene'+str(i)),title=title,html=doc(body),synopsis=synopsis,notes=notes,status=status,characters=cast or [])
    scenes.append(scene); occurrences.append(dict(scene=scene['id'],chapter=chapters[chapter]['id'])); return scene['id']
guide='''<h1 style="font-size:22pt;font-weight:normal">Folimere UI edge-case playground</h1>
<p>All content is synthetic. Use Save As to create a disposable working copy before destructive checks.</p>
<h2 style="font-size:18pt;font-weight:normal">A suggested lap</h2>
<ol><li>Resize the window to its minimum and back; collapse and expand chapters and the inspector.</li><li>Open scenes 01–12 to crowd the document tabs. Scroll tabs, reorder and split them.</li><li>Visit Formatting &amp; selection. Try H1/H2/Body both with selected text and with only a caret. Existing unselected text must remain unchanged.</li><li>Try zoom at 50%, 100% and 200%, then light and dark appearances.</li><li>Visit Languages and Inspector pressure; inspect long labels, descriptions and notes.</li><li>Switch reading paths and open Characters. Duplicate display names represent distinct records.</li><li>Find UI-SEARCH-NEEDLE; search NOTE-ONLY-NEEDLE and CHARACTER-ONLY-NEEDLE separately.</li><li>Export the selected reading path; private notes and profiles must be absent.</li><li>Save, close and reopen your working copy. Check text, formatting and workspace restoration.</li></ol>
<p>Empty scenes and chapters are intentional. Very long tokens, tables, and mixed scripts are exploratory stress cases, not a claim that every layout already works perfectly.</p>'''
add('00 · Read me first — one-session UI checklist',guide)
add('01 · '+('A deliberately long scene title with spaces — '*5),para('Long title, ordinary prose. Hover the sidebar entry to read the complete title.'),1)
add('02 · '+('SceneTitleWithoutAnyBreaks_'*14),para('The sidebar should elide this title without widening the window.'),1)
add('03 · One huge unbroken word',para('Start → '+('Supercalifragilisticexpialidocious'*50)+' ← End')+para('Following paragraph must remain reachable.'),1)
add('04 · Long URL and path',para('https://example.invalid/'+('/segment-with-a-long-name'*40))+para('C:\\Synthetic\\'+('VeryLongFolderName\\'*35)+'manuscript.txt'),1)
add('05 · Mixed inline formats', '<p>Regular text. <b>Bold stays bold.</b> <i>Italic stays italic.</i> <u>Underline.</u> <s>Struck text.</s> <b><i>Bold italic.</i></b></p><p><span style="color:#c62828">Explicit red</span> · theme-default text · <span style="background-color:#ffe082;color:#212121">explicit highlight</span>.</p><p>H<sub>2</sub>O and x<sup>2</sup>. <a href="https://example.invalid/">Synthetic link</a>.</p>'+para('Select part of this sentence and apply a size preset; the surrounding text should stay unchanged.'),2)
add('06 · Heading sizes without automatic bold','<h1 style="font-size:22pt;font-weight:normal">Regular-weight H1 — 22 pt</h1><h2 style="font-size:18pt;font-weight:normal">Regular-weight H2 — 18 pt</h2><p style="font-size:14pt">Body — 14 pt. <b>Bold is an independent choice.</b></p><p><span style="font-size:8pt">8 pt small</span> / <span style="font-size:36pt">36 pt large</span> / <span style="font-size:20px">20 px fixed-size text</span>.</p>',2)
add('07 · Lists and alignment','<ul><li>First bullet</li><li>Long bullet '+('wrapping text '*50)+'</li><li>Last bullet</li></ul><ol><li>First numbered item</li><li>Second item</li></ol><p align="left">Left aligned</p><p align="center">Centered</p><p align="right">Right aligned</p><p align="justify">'+('Justified prose with ordinary word spacing. '*30)+'</p>',2)
add('08 · Empty scene — start typing','<p></p>',2,status='Planned')
add('09 · Blank paragraphs and whitespace','<p>Top line</p>'+('<p><br></p>'*12)+'<p>    Leading spaces; A&nbsp;&nbsp;&nbsp;B; no-break&nbsp;pair; thin space; em space.</p><pre>Column A\tColumn B\n    Indented line\nTrailing spaces     </pre><p>Bottom line</p>',2)
add('10 · Multiple scripts',para('Latin: The last train carried a letter. Café, naïve, façade — déjà vu.')+para('日本語：夜行列車の窓に、小さな灯りが映っていた。'*8)+para('中文：她打开信封，窗外的河流仍然向北延伸。'*8)+para('한국어: 그녀는 기차가 도시를 떠난 뒤 편지를 열었다. '*6)+para('हिन्दी: शहर से बाहर निकलने के बाद उसने चिट्ठी खोली। '*6),3)
add('11 · RTL and mixed direction','<p dir="rtl">العربية: فتحت الرسالة بعد أن غادر القطار المدينة. الأرقام 12345، Mira، ثم عاد النص العربي.</p><p dir="rtl">עברית: הרכבת יצאה מהעיר והיא פתחה את המכתב. 12345 — Mira.</p>'+para('Mixed English / العربية / עברית / 12345 / punctuation (brackets).'),3)
add('12 · Emoji, combining marks and punctuation',para('🧑🏽‍💻 👩‍🚀 👨‍👩‍👧‍👦 🏳️‍🌈 🚂 🌙 ✉️ — emoji fallback may differ by system.')+para('Combining: e\u0301 a\u0308 n\u0303; precomposed: é ä ñ. Quotes “double” ‘single’, dash — en – ellipsis … < > & " \' / \\'),3)
longprose='The train crossed the valley while the moon hung above the river. Mira counted the windows reflected in the dark water, then folded the letter and returned it to her pocket. '
add('13 · Long scene — 300 numbered paragraphs',''.join(para(f'{i:03d}. '+longprose*3) for i in range(1,301)),4)
add('14 · Single very long paragraph',para(longprose*120),4)
add('The same scene title',para('Duplicate display name, distinct scene A.'),6)
add('The same scene title',para('Duplicate display name, distinct scene B.'),6)
add('15 · Inspector fields filled to overflow',para('Open the inspector. Title, synopsis, notes and a large cast exercise scrolling and wrapping.'),7,synopsis=('SYNOPSIS-ONLY-NEEDLE. '+longprose)*15,notes='NOTE-ONLY-NEEDLE\n'+(('A long inspector note that should wrap without widening the panel. '*8)+'\n')*35,cast=[c['id'] for c in characters])
for i in range(1,25): add(f'Crowded tabs {i:02d} — '+('A longer tab label' if i%3==0 else 'Short scene'),para(f'Synthetic scene {i}. Open many of these to test tab scrolling, close buttons and docking.'),8,status=['Planned','Draft','Revised'][i%3])
add('16 · Search, symbols & escaping',para('UI-SEARCH-NEEDLE appears in manuscript prose. Literal symbols: <tag> & entity; "quotes"; apostrophe\'.')+para('Filename-like title characters are ordinary story text: / \\ : * ? " < > |'),9)
add('17 · Pasted table — exploratory boundary','<p>Check a table at narrow pane widths and 200% zoom. Record any clipping or oversized layout.</p><table border="1" cellpadding="6"><tr><th>Short</th><th>Long wrapping content</th><th>Value</th></tr><tr><td>A</td><td>'+html.escape(longprose*5)+'</td><td>1234567890</td></tr><tr><td>B</td><td>Final cell</td><td>—</td></tr></table><p>Text after the table must remain reachable.</p>',9)
ending=add('18 · Main ending',para('This scene is the final scene on the main path.'),10,status='Revised')
branch=add('19 · Alternate ending — only on the alternate path',para('This replaces the final scene on the alternate path. It should not appear in main-path exports.'),10)
occurrences.pop()
paths=[dict(id=uid('path-main'),title='Main manuscript',scenes=occurrences),dict(id=uid('path-alt'),title='Alternate route — '+('long reading path name '*8),scenes=occurrences[:-1]+[dict(scene=branch,chapter=chapters[10]['id'])]),dict(id=uid('path-short'),title='Short route — start and ending',scenes=[occurrences[0],occurrences[-1]]),dict(id=uid('path-empty'),title='Empty route — intentional',scenes=[])]
root=dict(format='folimere-project',version=2,id=uid('project'),title='Folimere UI playground — '+('A deliberately long project name to test title-bar elision and available search space — '*3),chapters=chapters,scenes=scenes,paths=paths,characters=characters)
import argparse
parser=argparse.ArgumentParser(description='Generate a synthetic Folimere UI test project; never overwrite an existing file.')
parser.add_argument('--output', default='fixtures/ui-edge-cases.folimere')
args=parser.parse_args()
out=Path(args.output)
if out.exists(): parser.error('Output already exists. Choose a new --output path; existing projects are never overwritten.')
out.parent.mkdir(exist_ok=True);
with out.open('x', encoding='utf-8') as generated:
    generated.write(json.dumps(root,ensure_ascii=False,indent=2)+'\n')
print(f'{out}: {len(scenes)} scenes, {len(chapters)} chapters, {len(characters)} characters, {len(paths)} paths, {out.stat().st_size} bytes')
