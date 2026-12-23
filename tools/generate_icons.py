from pathlib import Path
out=Path(__file__).resolve().parents[1]/'ui/assets/icons'
out.mkdir(parents=True,exist_ok=True)
paths={
'home':'<path d="M3 11 12 3l9 8v10h-6v-7H9v7H3z" fill="currentColor" stroke="none"/>',
'library':'<path d="M4 5v15h5V5H4zm8-1 4 2v14l-4-2V4zm6 1 3 2v13l-3-1"/>',
'playlist':'<path d="M3 6h15M3 11h15M3 16h8"/><circle cx="17" cy="17" r="3"/>',
'heart':'<path d="M12 20 4.5 12.5C-1 7 6 1 12 7c6-6 13 0 7.5 5.5z"/>',
'settings':'<path d="m9 3 1-1h4l1 3 3 1 3-1 2 4-2 2v3l2 2-2 4-3-1-3 1-1 3h-4l-1-3-3-1-3 1-2-4 2-2v-3L1 9l2-4 3 1 3-1z"/><circle cx="12" cy="12" r="3"/>',
'search':'<circle cx="10.5" cy="10.5" r="6.5"/><path d="m16 16 5 5"/>',
'play':'<path d="m7 4 14 8-14 8z" fill="currentColor" stroke="none"/>',
'pause':'<path d="M7 4v16M17 4v16" stroke-width="4"/>',
'next':'<path d="m5 5 12 7-12 7z" fill="currentColor" stroke="none"/><path d="M19 5v14" stroke-width="3"/>',
'prev':'<path d="m19 5-12 7 12 7z" fill="currentColor" stroke="none"/><path d="M5 5v14" stroke-width="3"/>',
'shuffle':'<path d="M3 6h3c5 0 7 12 12 12h3m-4-4 4 4-4 4M3 18h3c2 0 4-3 5-5m3-5c1-1 2-2 4-2h3m-4-4 4 4-4 4"/>',
'repeat':'<path d="M4 9a7 7 0 0 1 7-5h8m-3-3 4 3-4 4M20 15a7 7 0 0 1-7 5H5m3 3-4-3 4-4"/>',
'volume':'<path d="M3 9h4l5-4v14l-5-4H3zM16 8a6 6 0 0 1 0 8m3-11a10 10 0 0 1 0 14"/>',
'mute':'<path d="M3 9h4l5-4v14l-5-4H3zM16 9l6 6m0-6-6 6"/>',
'queue':'<path d="M3 5h17M3 10h17M3 15h9m4-1v6l6-3z"/>',
'arrow':'<path d="M3 12h17m-6-6 6 6-6 6"/>',
'more':'<circle cx="12" cy="5" r="1.6" fill="currentColor"/><circle cx="12" cy="12" r="1.6" fill="currentColor"/><circle cx="12" cy="19" r="1.6" fill="currentColor"/>',
'folder':'<path d="M3 6h7l2 3h9v11H3z"/>',
'music':'<path d="M9 18V6l11-3v12M9 9l11-3"/><ellipse cx="6" cy="19" rx="3" ry="2"/><ellipse cx="17" cy="16" rx="3" ry="2"/>',
'close':'<path d="m5 5 14 14M19 5 5 19"/>',
'min':'<path d="M4 12h16"/>',
'max':'<rect x="5" y="5" width="14" height="14" rx="1"/>',
'chevron':'<path d="m5 9 7 7 7-7"/>',
'logo':'<path d="m10 5-7 7 7 7m10-12c-1-2-6-2-7 1s2 4 4 5 3 3 1 5-5 1-7-1m6-14-3 19" stroke-width="2.3"/>'
}
for name,body in paths.items():
 for label,color in [('muted','#a3a3a3'),('white','#f2f2f2'),('red','#f0000c'),('dark','#080808')]:
  body2=body.replace('currentColor',color)
  (out/f'{name}-{label}.svg').write_text(f'<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 24 24" fill="none" stroke="{color}" stroke-width="1.8" stroke-linecap="round" stroke-linejoin="round">{body2}</svg>')
