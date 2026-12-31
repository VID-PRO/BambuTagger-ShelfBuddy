#include "web_assets.h"

const char WEB_INDEX_HTML[] PROGMEM = R"rawliteral(<!doctype html>
<html lang="de">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<meta name="theme-color" content="#101010">
<title>BambuTagger-ShelfBuddy</title>
<style>
:root{
  --bg:#101010; --bg-deep:#0b0c0c; --panel:#161818; --panel-2:#1b1e1d; --panel-3:#202524;
  --line:rgba(255,255,255,.08); --line-strong:rgba(255,255,255,.15);
  --text:#f5f5f5; --text-soft:#c7d1cd; --muted:#8c9a95; --muted-2:#69756f;
  --accent:#2bd1a7; --accent-strong:#46e3bd; --accent-ink:#071c17;
  --accent-soft:rgba(43,209,167,.11); --accent-line:rgba(43,209,167,.42);
  --warning:#f5b955; --danger:#ff6b7a; --success:#2bd1a7;
  --radius-xl:30px; --radius-lg:22px; --radius-md:16px; --radius-sm:12px;
  --font:'Poppins','Segoe UI',system-ui,-apple-system,sans-serif;
  --mono:ui-monospace,'Cascadia Code','SFMono-Regular',Consolas,monospace;
  --sidebar-w:252px; --preview-w:364px; --shadow-card:0 22px 54px rgba(0,0,0,.28);
}
*,*::before,*::after{box-sizing:border-box}
html{color-scheme:dark;scroll-behavior:smooth}
body{
  margin:0;min-height:100vh;font-family:var(--font);font-size:14px;line-height:1.5;color:var(--text);
  background:radial-gradient(900px 520px at 82% -8%,rgba(43,209,167,.08),transparent 62%),
             radial-gradient(700px 420px at 8% 108%,rgba(43,209,167,.045),transparent 60%),var(--bg);
  -webkit-font-smoothing:antialiased;text-rendering:optimizeLegibility;
}
::selection{background:rgba(43,209,167,.3)}
a{color:inherit}
button,input,select,textarea{font-family:inherit}
h1,h2,h3,h4,p{margin:0}
code{font-family:var(--mono);font-size:.92em;background:rgba(255,255,255,.07);padding:1px 6px;border-radius:6px;color:#d9e6e1}
::-webkit-scrollbar{width:10px;height:10px}::-webkit-scrollbar-track{background:transparent}
::-webkit-scrollbar-thumb{background:rgba(255,255,255,.12);border-radius:999px;border:3px solid transparent;background-clip:content-box}
.hidden{display:none!important}

/* App shell */
.app{display:flex;min-height:100vh}
.sidebar{
  width:var(--sidebar-w);flex-shrink:0;position:sticky;top:0;height:100vh;display:flex;flex-direction:column;
  padding:26px 18px 20px;border-right:1px solid var(--line);background:rgba(12,14,14,.72);backdrop-filter:blur(18px);z-index:20;
}
.brand{display:inline-flex;align-items:center;gap:11px;text-decoration:none;padding:2px 8px}
.brand-logo{width:38px;height:38px;object-fit:contain;flex-shrink:0;display:block;filter:drop-shadow(0 6px 16px rgba(43,209,167,.22))}
.brand-copy{display:flex;flex-direction:column;line-height:1.05}
.brand-name{font-size:16.5px;font-weight:600;letter-spacing:-.015em;color:var(--text)}
.brand-sub{margin-top:5px;font-size:9.5px;font-weight:700;letter-spacing:.24em;color:var(--accent)}
.nav{display:flex;flex-direction:column;gap:5px;margin-top:38px}
.nav-item{
  display:flex;align-items:center;gap:12px;padding:11px 16px;border-radius:999px;color:var(--muted);text-decoration:none;
  font-size:13.5px;font-weight:500;transition:background .18s ease,color .18s ease;cursor:pointer;
}
.nav-item svg{flex-shrink:0}
.nav-item:hover{color:var(--text);background:rgba(255,255,255,.05)}
.nav-item.is-active{background:var(--accent);color:var(--accent-ink);font-weight:600;box-shadow:0 10px 26px rgba(43,209,167,.22)}
.sidebar-foot{margin-top:auto;display:flex;flex-direction:column;gap:12px}
.device-card{display:flex;flex-direction:column;gap:7px;padding:14px;border-radius:18px;background:var(--panel);border:1px solid var(--line);font-size:12.5px}
.device-card-top{display:flex;align-items:center;gap:8px}
.conn-dot{width:8px;height:8px;border-radius:50%;background:var(--muted-2);flex-shrink:0}
.conn-dot.is-on{background:var(--accent);box-shadow:0 0 0 4px rgba(43,209,167,.16)}
.conn-dot.is-off{background:var(--danger);box-shadow:0 0 0 4px rgba(255,107,122,.16)}
.conn-dot.is-warn{background:var(--warning);box-shadow:0 0 0 4px rgba(245,185,85,.16)}
.device-card-title{font-weight:600;font-size:13px}
.device-card-sub{color:var(--muted);font-size:11.5px;overflow-wrap:anywhere}
.sidebar-credit{text-align:center;font-size:11px;color:var(--muted-2)}
.sidebar-credit a{color:var(--muted);text-decoration:none}
.sidebar-credit a:hover{color:var(--accent)}

.main-col{flex:1;min-width:0;display:flex;flex-direction:column}
.mobile-bar,.mobile-nav{display:none}
.content-wrap{width:100%;max-width:1460px;margin:0 auto;padding:30px 32px 22px;display:flex;align-items:flex-start;gap:26px;flex:1}
.content{flex:1;min-width:0;display:flex;flex-direction:column;gap:22px}
.preview-col{width:var(--preview-w);flex-shrink:0}
.preview-sticky{position:sticky;top:22px;display:flex;flex-direction:column;gap:16px}
.site-footer{display:flex;flex-wrap:wrap;justify-content:center;gap:6px 10px;padding:16px 24px 22px;font-size:11.5px;color:var(--muted-2)}
.site-footer a{color:var(--muted);text-decoration:none}.site-footer a:hover{color:var(--accent)}
.footer-sep{opacity:.5}

/* Pages & typography */
.page{display:flex;flex-direction:column;gap:22px;animation:pageIn .28s ease both}
@keyframes pageIn{from{opacity:0;transform:translateY(6px)}to{opacity:1;transform:none}}
.page-header{display:flex;align-items:flex-end;justify-content:space-between;gap:20px;padding:8px 2px 4px}
.page-header-copy{max-width:780px}
.eyebrow{font-size:11px;font-weight:700;letter-spacing:.17em;text-transform:uppercase;color:var(--accent)}
.page-title{margin-top:12px;font-size:clamp(30px,3.1vw,44px);line-height:1.08;font-weight:600;letter-spacing:-.025em;color:var(--text)}
.page-title .accent{color:var(--accent)}
.page-lead{margin-top:14px;max-width:680px;color:var(--text-soft);font-size:14.5px;line-height:1.65}
.muted{color:var(--muted)}.mono{font-family:var(--mono);font-size:12px;letter-spacing:-.01em}
.small{font-size:12px}.inline-flex{display:inline-flex;align-items:center;gap:8px}.gap-sm{gap:10px}

/* Cards */
.card{
  position:relative;padding:24px 26px;border-radius:var(--radius-lg);
  background:linear-gradient(180deg,rgba(255,255,255,.03),rgba(255,255,255,0) 140px),var(--panel);
  border:1px solid var(--line);box-shadow:var(--shadow-card);min-width:0;
}
.card.hero{background:linear-gradient(180deg,rgba(255,255,255,.035),rgba(255,255,255,0) 180px),linear-gradient(135deg,rgba(43,209,167,.055),rgba(22,24,24,.96) 42%),var(--panel)}
.card-head{display:flex;align-items:flex-start;justify-content:space-between;gap:16px;margin-bottom:18px}
.card-title{margin-top:6px;font-size:18px;font-weight:600;letter-spacing:-.015em}
.card-sub{margin-top:6px;max-width:640px;color:var(--muted);font-size:12.5px;line-height:1.6}
.card-action{flex-shrink:0}
.card-text{color:var(--text-soft);font-size:13.5px;line-height:1.65}
.two-col{display:grid;grid-template-columns:repeat(2,minmax(0,1fr));gap:22px;align-items:start}
.stack-col{display:flex;flex-direction:column;gap:22px;min-width:0}
.hero-top{display:flex;align-items:flex-start;justify-content:space-between;gap:16px}
.hero-title{margin-top:6px;font-size:23px;font-weight:600;letter-spacing:-.02em}
.hero-meta{margin-top:5px;color:var(--muted);font-size:12.5px}
.hero-actions{display:flex;gap:10px;flex-wrap:wrap;align-items:center;margin-top:18px}
.facts{display:grid;grid-template-columns:repeat(2,minmax(0,1fr));gap:0 30px;margin-top:16px}
.fact{display:flex;justify-content:space-between;align-items:baseline;gap:14px;padding:11px 0;border-top:1px solid var(--line);min-width:0}
.fact .k{color:var(--muted);font-size:12.5px;flex-shrink:0}
.fact .v{font-size:13px;font-weight:600;text-align:right;min-width:0;overflow-wrap:anywhere}
.fact.full{grid-column:1/-1}
.kv-table{display:grid;grid-template-columns:repeat(2,minmax(0,1fr));gap:0 30px}
.kv-row{display:flex;justify-content:space-between;align-items:baseline;gap:14px;padding:12px 0;border-top:1px solid var(--line);min-width:0}
.kv-row.full{grid-column:1/-1}
.kv-row .k{color:var(--muted);font-size:12.5px;flex-shrink:0}
.kv-row .v{font-size:13px;font-weight:600;text-align:right;min-width:0;overflow-wrap:anywhere}
.state{font-weight:600}.state.ok{color:var(--accent)}.state.warn{color:var(--warning)}.state.err{color:#ff9ba6}.state.busy{color:var(--warning)}

/* Stats */
.stat-grid{display:grid;grid-template-columns:repeat(4,minmax(0,1fr));gap:12px}
.stat-tile{padding:16px 18px;border-radius:var(--radius-md);background:linear-gradient(180deg,rgba(255,255,255,.035),rgba(255,255,255,.01)),var(--panel);border:1px solid var(--line);min-width:0;box-shadow:var(--shadow-card)}
.stat-label{font-size:10px;font-weight:700;letter-spacing:.11em;text-transform:uppercase;color:var(--muted-2)}
.stat-value{margin-top:5px;font-size:27px;font-weight:600;line-height:1.12;letter-spacing:-.02em;color:var(--accent);overflow-wrap:anywhere}
.stat-value.neutral{color:var(--text)}
.stat-sub{margin-top:4px;font-size:11.5px;color:var(--muted)}

/* Buttons */
.btn{
  display:inline-flex;align-items:center;justify-content:center;gap:8px;height:42px;padding:0 20px;border-radius:999px;
  border:1px solid transparent;font-size:13.5px;font-weight:600;line-height:1;color:var(--text);background:transparent;cursor:pointer;
  text-decoration:none;white-space:nowrap;transition:background .18s ease,border-color .18s ease,box-shadow .18s ease,color .18s ease;
}
.btn svg{flex-shrink:0}
.btn-sm{height:34px;padding:0 14px;font-size:12px;gap:6px}
.btn-primary{background:var(--accent);color:var(--accent-ink);border-color:var(--accent);box-shadow:0 8px 24px rgba(43,209,167,.2)}
.btn-primary:hover:not(:disabled){background:var(--accent-strong);border-color:var(--accent-strong)}
.btn-ghost{border-color:var(--line-strong);color:var(--text)}
.btn-ghost:hover:not(:disabled){background:rgba(255,255,255,.06)}
.btn-outline{border-color:rgba(43,209,167,.42);color:var(--text)}
.btn-outline:hover:not(:disabled){background:var(--accent-soft);border-color:var(--accent)}
.btn-danger-ghost{background:rgba(255,107,122,.08);border-color:rgba(255,107,122,.3);color:#ff9ba6}
.btn-danger-ghost:hover:not(:disabled){background:rgba(255,107,122,.16)}
.btn:disabled{opacity:.45;cursor:not-allowed}
.btnrow{display:flex;gap:10px;flex-wrap:wrap;align-items:center;margin-top:16px}

/* Badges */
.badge{display:inline-flex;align-items:center;gap:6px;padding:5px 11px;border-radius:999px;border:1px solid var(--line-strong);font-size:10px;font-weight:700;letter-spacing:.09em;text-transform:uppercase;white-space:nowrap;line-height:1.25;color:var(--text-soft);background:rgba(255,255,255,.03)}
.badge-dot{width:6px;height:6px;border-radius:50%;background:currentColor;flex-shrink:0}
.badge-accent{color:var(--accent);border-color:var(--accent-line);background:var(--accent-soft)}
.badge-warning{color:var(--warning);border-color:rgba(245,185,85,.35);background:rgba(245,185,85,.1)}
.badge-danger{color:#ff9ba6;border-color:rgba(255,107,122,.35);background:rgba(255,107,122,.1)}
.badge-muted{color:var(--muted);border-color:var(--line)}

/* Forms */
.field{display:flex;flex-direction:column;gap:6px;min-width:0;margin-bottom:14px}
.field:last-child{margin-bottom:0}
.field-label{display:block;font-size:12px;font-weight:500;color:var(--text-soft);margin:0}
.field-hint{margin:0;font-size:11.5px;line-height:1.55;color:var(--muted)}
.input{
  width:100%;padding:11px 14px;border-radius:12px;border:1px solid var(--line);background:#0d100f;color:var(--text);
  font-size:13.5px;outline:none;transition:border-color .18s ease,box-shadow .18s ease;min-width:0;
}
.input::placeholder{color:var(--muted-2)}
.input:focus{border-color:var(--accent);box-shadow:0 0 0 3px rgba(43,209,167,.14)}
.inline-row{display:flex;gap:8px;align-items:center;flex-wrap:wrap}
.inline-row .input{flex:1 1 180px}
.scan-list{display:flex;flex-direction:column;gap:6px;margin-top:8px;max-height:190px;overflow:auto}
.scan-item{background:var(--panel-2);border:1px solid var(--line);color:var(--text);border-radius:10px;padding:8px 11px;text-align:left;cursor:pointer;font-size:12.5px;display:flex;justify-content:space-between;gap:10px}
.scan-item:hover{border-color:var(--accent)}
.savebar{display:flex;align-items:center;gap:14px;flex-wrap:wrap}
.savebar .msg{font-size:12.5px;color:var(--muted);flex:1 1 180px;min-width:0;overflow-wrap:anywhere}
.savebar .msg.err{color:#ff9ba6}.savebar .msg.ok{color:var(--accent)}
.hint-box{margin-top:14px;padding:11px 13px;border-radius:12px;background:rgba(255,255,255,.03);border:1px solid var(--line);font-size:12px;line-height:1.6;color:var(--muted)}
.hint-box b{color:var(--text-soft);font-weight:600}

/* Shelves grid */
.tabs{display:flex;gap:8px;margin:0 0 14px;flex-wrap:wrap}
.tab{border:1px solid var(--line);background:var(--panel-2);color:var(--muted);padding:7px 14px;border-radius:999px;cursor:pointer;font-size:12.5px;font-weight:500}
.tab.active{border-color:var(--accent-line);color:var(--accent);background:var(--accent-soft)}
.tiles{display:grid;grid-template-columns:repeat(5,minmax(0,1fr));grid-auto-rows:minmax(104px,1fr);gap:10px}
.tile{background:var(--panel-2);border:1px solid var(--line);border-radius:var(--radius-sm);padding:10px 6px;text-align:center;min-height:104px;display:flex;flex-direction:column;align-items:center;justify-content:flex-start;gap:8px}
.tile.occupied{background:var(--panel-3);border-color:var(--line-strong)}
.tile .lbl{color:var(--muted);font-size:11px;width:100%;overflow:hidden;text-overflow:ellipsis;white-space:nowrap}
.tile.occupied .lbl{color:var(--text-soft)}
.swatches{display:flex;flex-wrap:wrap;gap:5px;align-items:center;justify-content:center;flex:1;align-content:center}
.sw{width:42px;height:42px;border-radius:50%;border:2px solid rgba(255,255,255,.28);display:inline-block;box-shadow:0 4px 12px rgba(0,0,0,.25)}
.tile.multi .sw{width:24px;height:24px}
.empty_circle{width:42px;height:42px;border-radius:50%;border:2px solid var(--line-strong);background:rgba(255,255,255,.02);display:inline-block}

/* Live status rail / display preview */
.preview-card{display:flex;flex-direction:column;gap:15px;padding:20px;border-radius:var(--radius-xl);background:linear-gradient(180deg,#1b1f1e,#141716);border:1px solid var(--line);box-shadow:0 30px 70px rgba(0,0,0,.35)}
.preview-head{display:flex;align-items:flex-start;justify-content:space-between;gap:10px}
.preview-kicker{font-size:9.5px;font-weight:700;letter-spacing:.2em;color:var(--muted-2);text-transform:uppercase}
.preview-title{margin-top:3px;font-size:16px;font-weight:600;letter-spacing:-.01em}
.preview-divider{height:1px;background:var(--line)}
.preview-note{font-size:11.5px;line-height:1.6;color:var(--muted)}
.preview-rows{display:flex;flex-direction:column;gap:9px}
.preview-row{display:flex;justify-content:space-between;gap:12px;align-items:baseline;font-size:12px;color:var(--muted)}
.preview-row b{color:var(--text);font-weight:600;text-align:right;overflow-wrap:anywhere}
.display-frame-wrap{display:flex;justify-content:center}
.display-frame{width:200px;height:300px;border-radius:22px;border:6px solid #2a2a2a;background:#141414;box-shadow:0 16px 34px rgba(0,0,0,.45);overflow:hidden;position:relative}
.disp{width:320px;height:480px;transform:scale(.5875);transform-origin:top left;background:#141414;color:#f5f5f5;position:absolute;top:0;left:0;font-family:'Poppins','Segoe UI',sans-serif}
.disp-head{height:90px;background:#1e1e1e;padding:10px 14px;display:flex;flex-direction:column;justify-content:space-between}
.disp-top{display:flex;align-items:center;gap:8px;color:#00c64d;font-size:12px;font-weight:600;letter-spacing:.08em}
.disp-top img{height:22px;width:auto}
.disp-icons{margin-left:auto;display:flex;gap:6px;align-items:center}
.disp-ico{display:inline-flex;width:20px;height:20px;color:#808080}
.disp-ico svg{width:20px;height:20px;display:block}
.disp-name-row{display:flex;align-items:baseline;justify-content:space-between;gap:8px}
.disp-name{font-size:28px;font-weight:600;white-space:nowrap;overflow:hidden;text-overflow:ellipsis;max-width:220px}
.disp-page{font-size:16px;color:#00c64d}
.disp-sub{font-size:12px;color:#a0a0a0}
.disp-grid{height:341px;margin:0 10px;padding:10px 0;display:grid;grid-auto-rows:minmax(0,1fr);gap:6px}
.disp-tile{background:#202020;border:1px solid #303030;border-radius:10px;display:flex;flex-direction:column;align-items:center;justify-content:center;gap:5px;padding:4px 2px}
.disp-tile.occupied{background:#262626;border-color:#404040}
.disp-tile .lbl{font-size:11px;color:#707070;max-width:100%;overflow:hidden;text-overflow:ellipsis;white-space:nowrap}
.disp-tile.occupied .lbl{color:#c8c8c8}
.disp-sw{width:34px;height:34px;border-radius:50%;border:2px solid #6a6a6a;display:inline-block}
.disp-tile.multi .disp-sw{width:22px;height:22px}
.disp-empty{width:34px;height:34px;border-radius:50%;border:2px solid #3d3d3d;background:#1a1a1a;display:inline-block}
.disp-foot{height:28px;background:#1e1e1e;display:flex;align-items:center;justify-content:center;font-size:12px;color:#707070}

/* Mobile */
@media (max-width:1100px){
  .content-wrap{flex-direction:column}
  .preview-col{width:100%}
  .preview-sticky{position:static;display:grid;grid-template-columns:repeat(2,minmax(0,1fr))}
}
@media (max-width:860px){
  .sidebar{display:none}
  .mobile-bar{display:flex;align-items:center;justify-content:space-between;gap:12px;padding:14px 18px;border-bottom:1px solid var(--line);background:rgba(12,14,14,.8);position:sticky;top:0;z-index:15}
  .mobile-bar .brand-logo{width:30px;height:30px}
  .mobile-nav{display:flex;gap:6px;overflow:auto;padding:10px 16px;border-bottom:1px solid var(--line);background:rgba(16,18,18,.8)}
  .mobile-nav .nav-item{padding:8px 13px;font-size:12px;white-space:nowrap}
  .content-wrap{padding:20px 16px 18px}
  .two-col{grid-template-columns:1fr}
  .stat-grid{grid-template-columns:repeat(2,minmax(0,1fr))}
  .facts,.kv-table{grid-template-columns:1fr}
  .preview-sticky{grid-template-columns:1fr}
  .page-title{font-size:30px}
}
</style>
</head>
<body>
<div class="app">
  <aside class="sidebar">
    <a class="brand" href="#/">
      <img class="brand-logo" src="data:image/png;base64,iVBORw0KGgoAAAANSUhEUgAAAYEAAAF7CAYAAAA0UDdbAAAA8HpUWHRSYXcgcHJvZmlsZSB0eXBlIGV4aWYAAHjajVFrbgYhCPzvKXoEeahwHPfxJb1Bj99ZxW73S5qURBhHFgY2nV+fr/RxGRsnLc2q15ph6urcASxP24anrMMPMwpETz61LSAjCqLMB+codoIHprh7NKGVvwotQB2o3A+9B789+S0Ksr0XCgVCs3M+4oMoJByKdN73UFTd2mO0Y89Ps/uoNK6lUlN45dxadWDjrA37PC6hr519FCpzoT/Euq9UhiY+hSTDi9hUKdep0hELPAknnnQXHZSOVIyCXwkJUO7RKEa9lvl7N/eO/rD/jJW+AZy5dvcCVXlDAAABhWlDQ1BJQ0MgcHJvZmlsZQAAeJx9kb9Lw0AcxV9TS0UqQu0g4pChOtlFRRxLFYtgobQVWnUwufQXNGlIUlwcBdeCgz8Wqw4uzro6uAqC4A8Q/wBxUnSREr+XFFrEeHDch3f3HnfvAKFVY6rZFwdUzTIyyYSYL6yKwVcEEEIYMYQlZuqp7GIOnuPrHj6+3sV4lve5P8egUjQZ4BOJ40w3LOIN4tlNS+e8TxxhFUkhPieeNOiCxI9cl11+41x2WOCZESOXmSeOEIvlHpZ7mFUMlXiGOKqoGuULeZcVzluc1VqDde7JXxgqaitZrtMcQxJLSCENETIaqKIGi/qqQiPFRIb2Ex7+UcefJpdMrioYORZQhwrJ8YP/we9uzdL0lJsUSgCBF9v+GAeCu0C7advfx7bdPgH8z8CV1vXXW8DcJ+nNrhY9Aoa2gYvrribvAZc7wMiTLhmSI/lpCqUS8H5G31QAhm+BgTW3t84+Th+AHHW1fAMcHAITZcpe93h3f29v/57p9PcDt7ZywhdWimUAAA12aVRYdFhNTDpjb20uYWRvYmUueG1wAAAAAAA8P3hwYWNrZXQgYmVnaW49Iu+7vyIgaWQ9Ilc1TTBNcENlaGlIenJlU3pOVGN6a2M5ZCI/Pgo8eDp4bXBtZXRhIHhtbG5zOng9ImFkb2JlOm5zOm1ldGEvIiB4OnhtcHRrPSJYTVAgQ29yZSA0LjQuMC1FeGl2MiI+CiA8cmRmOlJERiB4bWxuczpyZGY9Imh0dHA6Ly93d3cudzMub3JnLzE5OTkvMDIvMjItcmRmLXN5bnRheC1ucyMiPgogIDxyZGY6RGVzY3JpcHRpb24gcmRmOmFib3V0PSIiCiAgICB4bWxuczp4bXBNTT0iaHR0cDovL25zLmFkb2JlLmNvbS94YXAvMS4wL21tLyIKICAgIHhtbG5zOnN0RXZ0PSJodHRwOi8vbnMuYWRvYmUuY29tL3hhcC8xLjAvc1R5cGUvUmVzb3VyY2VFdmVudCMiCiAgICB4bWxuczpkYz0iaHR0cDovL3B1cmwub3JnL2RjL2VsZW1lbnRzLzEuMS8iCiAgICB4bWxuczpHSU1QPSJodHRwOi8vd3d3LmdpbXAub3JnL3htcC8iCiAgICB4bWxuczp0aWZmPSJodHRwOi8vbnMuYWRvYmUuY29tL3RpZmYvMS4wLyIKICAgIHhtbG5zOnhtcD0iaHR0cDovL25zLmFkb2JlLmNvbS94YXAvMS4wLyIKICAgeG1wTU06RG9jdW1lbnRJRD0iZ2ltcDpkb2NpZDpnaW1wOmVlNWNmMTQ2LTlkZTItNDBjMS05YzNkLTA4OGI1MTUzMmVkMiIKICAgeG1wTU06SW5zdGFuY2VJRD0ieG1wLmlpZDozMTg3OWFiOC1iYWJiLTQzNjMtYTMzMC0yOTcwODliZDcxNTIiCiAgIHhtcE1NOk9yaWdpbmFsRG9jdW1lbnRJRD0ieG1wLmRpZDpkNjA3YjVmNy0zNmViLTQ1OGUtYTM0Yi1iYzA3YjIzYWVhNWQiCiAgIGRjOkZvcm1hdD0iaW1hZ2UvcG5nIgogICBHSU1QOkFQST0iMi4wIgogICBHSU1QOlBsYXRmb3JtPSJXaW5kb3dzIgogICBHSU1QOlRpbWVTdGFtcD0iMTc3ODYxMTU0ODQ1MzA5OCIKICAgR0lNUDpWZXJzaW9uPSIyLjEwLjM4IgogICB0aWZmOk9yaWVudGF0aW9uPSIxIgogICB4bXA6Q3JlYXRvclRvb2w9IkdJTVAgMi4xMCIKICAgeG1wOk1ldGFkYXRhRGF0ZT0iMjAyNjowNToxMlQyMDo0NTo0OCswMjowMCIKICAgeG1wOk1vZGlmeURhdGU9IjIwMjY6MDU6MTJUMjA6NDU6NDgrMDI6MDAiPgogICA8eG1wTU06SGlzdG9yeT4KICAgIDxyZGY6U2VxPgogICAgIDxyZGY6bGkKICAgICAgc3RFdnQ6YWN0aW9uPSJzYXZlZCIKICAgICAgc3RFdnQ6Y2hhbmdlZD0iLyIKICAgICAgc3RFdnQ6aW5zdGFuY2VJRD0ieG1wLmlpZDo5NDI2ZmRjZS03YTEwLTQ4NDgtYmNkMS04ODUyNTdjOGE2NWYiCiAgICAgIHN0RXZ0OnNvZnR3YXJlQWdlbnQ9IkdpbXAgMi4xMCAoV2luZG93cykiCiAgICAgIHN0RXZ0OndoZW49IjIwMjYtMDUtMTJUMjA6NDU6NDgiLz4KICAgIDwvcmRmOlNlcT4KICAgPC94bXBNTTpIaXN0b3J5PgogIDwvcmRmOkRlc2NyaXB0aW9uPgogPC9yZGY6UkRGPgo8L3g6eG1wbWV0YT4KICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgIAogICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgCiAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAKICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgIAogICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgCiAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAKICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgIAogICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgCiAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAKICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgIAogICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgCiAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAKICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgIAogICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgCiAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAKICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgIAogICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgCiAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAKICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgIAogICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgCiAgICAgICAgICAgICAgICAgICAgICAgICAgIAo8P3hwYWNrZXQgZW5kPSJ3Ij8+jmPnfQAAAAZiS0dEAP8A/AD1Qi7w1AAAAAlwSFlzAAAuIwAALiMBeKU/dgAAAAd0SU1FB+oFDBItMOBsv9EAAAAZdEVYdENvbW1lbnQAQ3JlYXRlZCB3aXRoIEdJTVBXgQ4XAAAgAElEQVR42u2dPW8bW5KGi2aDIjGQIwYKJGAwgLL5Nwo2NRwtrqMF7s8QsJGFjQynG9x/s5mBxQJ24ECRhAtLBGVtcNmeVqtJ9sf5qKrzvPFcj83urqfet86HCEIIIYQQQgghhBAqSDN+AmRR95u7ubL39/l08faJJ4OsqeInQAYL/fzi8vxh82Oj5u+6WC3kfnO3FJEnQIGAAELTi/3eQv+0/Sm///Gbun/H+mz9MK/ejAUFgEBZRByEVBZ7rYV+qq6vbqQLFIvVQr5++dYEBFBAQAC5KvhFFfupgOiAAmBAQACZKfqvCj7FfrprwC0gIIC0Fv4XRZ+Cn8UtAAQEBFCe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" alt="BambuTagger Logo">
      <span class="brand-copy">
        <span class="brand-name">BambuTagger</span>
        <span class="brand-sub">SHELFBUDDY</span>
      </span>
    </a>
    <nav class="nav" aria-label="Hauptnavigation">
      <a class="nav-item" data-route="overview" href="#/">
        <svg width="18" height="18" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round" stroke-linejoin="round"><rect x="3" y="3" width="7" height="7" rx="1.5"/><rect x="14" y="3" width="7" height="7" rx="1.5"/><rect x="3" y="14" width="7" height="7" rx="1.5"/><rect x="14" y="14" width="7" height="7" rx="1.5"/></svg>
        <span>Übersicht</span>
      </a>
      <a class="nav-item" data-route="shelves" href="#/shelves">
        <svg width="18" height="18" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round" stroke-linejoin="round"><rect x="3" y="4" width="18" height="4" rx="1"/><rect x="3" y="10" width="18" height="4" rx="1"/><rect x="3" y="16" width="18" height="4" rx="1"/></svg>
        <span>Regale</span>
      </a>
      <a class="nav-item" data-route="settings" href="#/settings">
        <svg width="18" height="18" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round" stroke-linejoin="round"><line x1="4" y1="6" x2="20" y2="6"/><circle cx="9" cy="6" r="2" fill="currentColor"/><line x1="4" y1="12" x2="20" y2="12"/><circle cx="15" cy="12" r="2" fill="currentColor"/><line x1="4" y1="18" x2="20" y2="18"/><circle cx="9" cy="18" r="2" fill="currentColor"/></svg>
        <span>Einstellungen</span>
      </a>
      <a class="nav-item" data-route="system" href="#/system">
        <svg width="18" height="18" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round" stroke-linejoin="round"><rect x="6" y="6" width="12" height="12" rx="2"/><path d="M9 2v2M15 2v2M9 20v2M15 20v2M2 9h2M2 15h2M20 9h2M20 15h2"/></svg>
        <span>System</span>
      </a>
    </nav>
    <div class="sidebar-foot">
      <div class="device-card">
        <div class="device-card-top">
          <span id="sideDot" class="conn-dot"></span>
          <span id="sideTitle" class="device-card-title">ShelfBuddy</span>
        </div>
        <span id="sideSub" class="device-card-sub">Verbinde…</span>
      </div>
      <div class="sidebar-credit">by <a href="https://www.bambutagger.de" target="_blank" rel="noreferrer">BambuTagger</a></div>
    </div>
  </aside>

  <div class="main-col">
    <header class="mobile-bar">
      <a class="brand" href="#/">
        <img class="brand-logo" src="data:image/png;base64,iVBORw0KGgoAAAANSUhEUgAAAYEAAAF7CAYAAAA0UDdbAAAA8HpUWHRSYXcgcHJvZmlsZSB0eXBlIGV4aWYAAHjajVFrbgYhCPzvKXoEeahwHPfxJb1Bj99ZxW73S5qURBhHFgY2nV+fr/RxGRsnLc2q15ph6urcASxP24anrMMPMwpETz61LSAjCqLMB+codoIHprh7NKGVvwotQB2o3A+9B789+S0Ksr0XCgVCs3M+4oMoJByKdN73UFTd2mO0Y89Ps/uoNK6lUlN45dxadWDjrA37PC6hr519FCpzoT/Euq9UhiY+hSTDi9hUKdep0hELPAknnnQXHZSOVIyCXwkJUO7RKEa9lvl7N/eO/rD/jJW+AZy5dvcCVXlDAAABhWlDQ1BJQ0MgcHJvZmlsZQAAeJx9kb9Lw0AcxV9TS0UqQu0g4pChOtlFRRxLFYtgobQVWnUwufQXNGlIUlwcBdeCgz8Wqw4uzro6uAqC4A8Q/wBxUnSREr+XFFrEeHDch3f3HnfvAKFVY6rZFwdUzTIyyYSYL6yKwVcEEEIYMYQlZuqp7GIOnuPrHj6+3sV4lve5P8egUjQZ4BOJ40w3LOIN4tlNS+e8TxxhFUkhPieeNOiCxI9cl11+41x2WOCZESOXmSeOEIvlHpZ7mFUMlXiGOKqoGuULeZcVzluc1VqDde7JXxgqaitZrtMcQxJLSCENETIaqKIGi/qqQiPFRIb2Ex7+UcefJpdMrioYORZQhwrJ8YP/we9uzdL0lJsUSgCBF9v+GAeCu0C7advfx7bdPgH8z8CV1vXXW8DcJ+nNrhY9Aoa2gYvrribvAZc7wMiTLhmSI/lpCqUS8H5G31QAhm+BgTW3t84+Th+AHHW1fAMcHAITZcpe93h3f29v/57p9PcDt7ZywhdWimUAAA12aVRYdFhNTDpjb20uYWRvYmUueG1wAAAAAAA8P3hwYWNrZXQgYmVnaW49Iu+7vyIgaWQ9Ilc1TTBNcENlaGlIenJlU3pOVGN6a2M5ZCI/Pgo8eDp4bXBtZXRhIHhtbG5zOng9ImFkb2JlOm5zOm1ldGEvIiB4OnhtcHRrPSJYTVAgQ29yZSA0LjQuMC1FeGl2MiI+CiA8cmRmOlJERiB4bWxuczpyZGY9Imh0dHA6Ly93d3cudzMub3JnLzE5OTkvMDIvMjItcmRmLXN5bnRheC1ucyMiPgogIDxyZGY6RGVzY3JpcHRpb24gcmRmOmFib3V0PSIiCiAgICB4bWxuczp4bXBNTT0iaHR0cDovL25zLmFkb2JlLmNvbS94YXAvMS4wL21tLyIKICAgIHhtbG5zOnN0RXZ0PSJodHRwOi8vbnMuYWRvYmUuY29tL3hhcC8xLjAvc1R5cGUvUmVzb3VyY2VFdmVudCMiCiAgICB4bWxuczpkYz0iaHR0cDovL3B1cmwub3JnL2RjL2VsZW1lbnRzLzEuMS8iCiAgICB4bWxuczpHSU1QPSJodHRwOi8vd3d3LmdpbXAub3JnL3htcC8iCiAgICB4bWxuczp0aWZmPSJodHRwOi8vbnMuYWRvYmUuY29tL3RpZmYvMS4wLyIKICAgIHhtbG5zOnhtcD0iaHR0cDovL25zLmFkb2JlLmNvbS94YXAvMS4wLyIKICAgeG1wTU06RG9jdW1lbnRJRD0iZ2ltcDpkb2NpZDpnaW1wOmVlNWNmMTQ2LTlkZTItNDBjMS05YzNkLTA4OGI1MTUzMmVkMiIKICAgeG1wTU06SW5zdGFuY2VJRD0ieG1wLmlpZDozMTg3OWFiOC1iYWJiLTQzNjMtYTMzMC0yOTcwODliZDcxNTIiCiAgIHhtcE1NOk9yaWdpbmFsRG9jdW1lbnRJRD0ieG1wLmRpZDpkNjA3YjVmNy0zNmViLTQ1OGUtYTM0Yi1iYzA3YjIzYWVhNWQiCiAgIGRjOkZvcm1hdD0iaW1hZ2UvcG5nIgogICBHSU1QOkFQST0iMi4wIgogICBHSU1QOlBsYXRmb3JtPSJXaW5kb3dzIgogICBHSU1QOlRpbWVTdGFtcD0iMTc3ODYxMTU0ODQ1MzA5OCIKICAgR0lNUDpWZXJzaW9uPSIyLjEwLjM4IgogICB0aWZmOk9yaWVudGF0aW9uPSIxIgogICB4bXA6Q3JlYXRvclRvb2w9IkdJTVAgMi4xMCIKICAgeG1wOk1ldGFkYXRhRGF0ZT0iMjAyNjowNToxMlQyMDo0NTo0OCswMjowMCIKICAgeG1wOk1vZGlmeURhdGU9IjIwMjY6MDU6MTJUMjA6NDU6NDgrMDI6MDAiPgogICA8eG1wTU06SGlzdG9yeT4KICAgIDxyZGY6U2VxPgogICAgIDxyZGY6bGkKICAgICAgc3RFdnQ6YWN0aW9uPSJzYXZlZCIKICAgICAgc3RFdnQ6Y2hhbmdlZD0iLyIKICAgICAgc3RFdnQ6aW5zdGFuY2VJRD0ieG1wLmlpZDo5NDI2ZmRjZS03YTEwLTQ4NDgtYmNkMS04ODUyNTdjOGE2NWYiCiAgICAgIHN0RXZ0OnNvZnR3YXJlQWdlbnQ9IkdpbXAgMi4xMCAoV2luZG93cykiCiAgICAgIHN0RXZ0OndoZW49IjIwMjYtMDUtMTJUMjA6NDU6NDgiLz4KICAgIDwvcmRmOlNlcT4KICAgPC94bXBNTTpIaXN0b3J5PgogIDwvcmRmOkRlc2NyaXB0aW9uPgogPC9yZGY6UkRGPgo8L3g6eG1wbWV0YT4KICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgIAogICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgCiAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAKICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgIAogICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgCiAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAKICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgIAogICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgCiAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAKICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgIAogICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgCiAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAKICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgIAogICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgCiAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAKICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgIAogICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgCiAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAKICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgIAogICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgCiAgICAgICAgICAgICAgICAgICAgICAgICAgIAo8P3hwYWNrZXQgZW5kPSJ3Ij8+jmPnfQAAAAZiS0dEAP8A/AD1Qi7w1AAAAAlwSFlzAAAuIwAALiMBeKU/dgAAAAd0SU1FB+oFDBItMOBsv9EAAAAZdEVYdENvbW1lbnQAQ3JlYXRlZCB3aXRoIEdJTVBXgQ4XAAAgAElEQVR42u2dPW8bW5KGi2aDIjGQIwYKJGAwgLL5Nwo2NRwtrqMF7s8QsJGFjQynG9x/s5mBxQJ24ECRhAtLBGVtcNmeVqtJ9sf5qKrzvPFcj83urqfet86HCEIIIYQQQgghhBAqSDN+AmRR95u7ubL39/l08faJJ4OsqeInQAYL/fzi8vxh82Oj5u+6WC3kfnO3FJEnQIGAAELTi/3eQv+0/Sm///Gbun/H+mz9MK/ejAUFgEBZRByEVBZ7rYV+qq6vbqQLFIvVQr5++dYEBFBAQAC5KvhFFfupgOiAAmBAQACZKfqvCj7FfrprwC0gIIC0Fv4XRZ+Cn8UtAAQEBFCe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" alt="BambuTagger Logo">
        <span class="brand-copy">
          <span class="brand-name">BambuTagger</span>
          <span class="brand-sub">SHELFBUDDY</span>
        </span>
      </a>
      <span id="mobileBadge" class="badge badge-muted"><span class="badge-dot"></span><span>Verbinde…</span></span>
    </header>
    <nav class="mobile-nav" aria-label="Navigation">
      <a class="nav-item" data-route="overview" href="#/">Übersicht</a>
      <a class="nav-item" data-route="shelves" href="#/shelves">Regale</a>
      <a class="nav-item" data-route="settings" href="#/settings">Einstellungen</a>
      <a class="nav-item" data-route="system" href="#/system">System</a>
    </nav>

    <div class="content-wrap">
      <main class="content">
        <!-- Übersicht -->
        <section class="page" id="page-overview">
          <div class="page-header">
            <div class="page-header-copy">
              <div class="eyebrow">Übersicht · ShelfBuddy</div>
              <h1 class="page-title">Regal-<span class="accent">Belegung</span> auf einen Blick</h1>
              <p class="page-lead">Der WT32-SC01 Plus zeigt deine Bambuddy-Lagerorte im Portrait-Format: ein Regal pro Seite, Swipes wechseln das Regal, die Farbkreise zeigen die zugeordneten Spulen.</p>
            </div>
          </div>

          <div class="stat-grid">
            <div class="stat-tile"><div class="stat-label">IP-Adresse</div><div class="stat-value neutral" id="statIp" style="font-size:19px">–</div><div class="stat-sub" id="statHost">–</div></div>
            <div class="stat-tile"><div class="stat-label">Regale</div><div class="stat-value" id="statShelves">–</div><div class="stat-sub" id="statSlots">–</div></div>
            <div class="stat-tile"><div class="stat-label">Belegte Lagerorte</div><div class="stat-value" id="statFilled">–</div><div class="stat-sub">Spulen mit Lagerort</div></div>
            <div class="stat-tile"><div class="stat-label">Uptime</div><div class="stat-value neutral" id="statUptime" style="font-size:21px">–</div><div class="stat-sub" id="statFirmware">–</div></div>
          </div>

          <div class="card hero">
            <div class="hero-top">
              <div>
                <div class="eyebrow">ShelfBuddy</div>
                <h2 class="hero-title" id="heroTitle">ShelfBuddy</h2>
                <div class="hero-meta" id="heroMeta">–</div>
              </div>
              <span id="heroBadge" class="badge badge-muted"><span class="badge-dot"></span><span>Verbinde…</span></span>
            </div>
            <div class="facts">
              <div class="fact"><span class="k">WiFi</span><span class="v" id="factWifi">–</span></div>
              <div class="fact"><span class="k">Bambuddy</span><span class="v" id="factBuddy">–</span></div>
              <div class="fact"><span class="k">Hostname / mDNS</span><span class="v" id="factMdns">–</span></div>
              <div class="fact"><span class="k">Firmware</span><span class="v" id="factVer">–</span></div>
              <div class="fact full"><span class="k">Bambuddy URL</span><span class="v" id="factBuddyUrl">–</span></div>
            </div>
            <div class="hero-actions">
              <a class="btn btn-primary" href="#/shelves">Regale ansehen</a>
              <a class="btn btn-ghost" href="#/settings">Einstellungen öffnen</a>
            </div>
          </div>

          <div class="card">
            <div class="card-head">
              <div>
                <div class="eyebrow">Live-Vorschau</div>
                <h2 class="card-title">Aktuelles Regal</h2>
                <p class="card-sub">So sieht die aktuelle Seite auf dem Display aus (Portrait 320×480, Swipe links/rechts wechselt das Regal).</p>
              </div>
              <div class="card-action"><a class="btn btn-outline btn-sm" href="#/shelves">Alle Regale</a></div>
            </div>
            <div class="tiles" id="overviewTiles"><div class="muted small">Lade Regale…</div></div>
          </div>
        </section>

        <!-- Regale -->
        <section class="page hidden" id="page-shelves">
          <div class="page-header">
            <div class="page-header-copy">
              <div class="eyebrow">Regale · Bambuddy Lagerorte</div>
              <h1 class="page-title">Regale &amp; <span class="accent">Belegung</span></h1>
              <p class="page-lead">Alle Regale aus Bambuddy mit ihren Lagerorten und den Farb-Swatches der zugeordneten Spulen. Die Anzeige aktualisiert sich automatisch alle 5 Sekunden.</p>
            </div>
            <div class="card-action"><span class="badge badge-accent"><span class="badge-dot"></span><span id="shelfCountBadge">–</span></span></div>
          </div>
          <div class="card">
            <div class="tabs" id="shelfTabs"></div>
            <div class="tiles" id="tiles"><div class="muted small">Lade Regale…</div></div>
            <div class="msg small muted" id="shelfMsg" style="margin-top:12px"></div>
          </div>
        </section>

        <!-- Einstellungen -->
        <section class="page hidden" id="page-settings">
          <div class="page-header">
            <div class="page-header-copy">
              <div class="eyebrow">Einstellungen · Netzwerk &amp; Bambuddy</div>
              <h1 class="page-title">Verbindung <span class="accent">konfigurieren</span></h1>
              <p class="page-lead">WiFi und Bambuddy-Verbindung werden im Flash (NVS) gespeichert. Dieselben Einstellungen stehen auf dem Touchscreen unter <b>Settings</b> (nach unten wischen) bereit.</p>
            </div>
          </div>
          <form id="formSettings" autocomplete="off">
            <div class="two-col">
              <div class="card">
                <div class="card-head">
                  <div>
                    <div class="eyebrow">WLAN</div>
                    <h2 class="card-title">WiFi</h2>
                    <p class="card-sub">Netzwerk auswählen oder SSID eingeben; das Passwort wird nur bei Bedarf geändert.</p>
                  </div>
                  <div class="card-action"><button type="button" class="btn btn-outline btn-sm" id="btnScan">Scan</button></div>
                </div>
                <div class="field">
                  <label class="field-label" for="wifiSsid">WiFi SSID</label>
                  <input class="input" type="text" id="wifiSsid" maxlength="64" placeholder="WLAN-Name">
                </div>
                <div class="field">
                  <label class="field-label" for="wifiPass">WiFi Passwort <span id="passState" class="muted"></span></label>
                  <input class="input" type="password" id="wifiPass" maxlength="128" placeholder="leer lassen = unverändert">
                  <p class="field-hint">Leer lassen, um das gespeicherte Passwort zu behalten.</p>
                </div>
                <div id="scanList" class="scan-list"></div>
              </div>
              <div class="card">
                <div class="card-head">
                  <div>
                    <div class="eyebrow">BAMBUDDY</div>
                    <h2 class="card-title">Backend-Verbindung</h2>
                    <p class="card-sub">ShelfBuddy liest Lagerorte und Spulen direkt aus Bambuddy.</p>
                  </div>
                </div>
                <div class="field">
                  <label class="field-label" for="bambuddyUrl">Bambuddy URL</label>
                  <input class="input" type="text" id="bambuddyUrl" maxlength="160" placeholder="http://192.168.1.50:8000">
                  <p class="field-hint">Mit <code>http://</code> oder <code>https://</code> beginnen.</p>
                </div>
                <div class="field">
                  <label class="field-label" for="apiKey">Bambuddy API-Key <span id="keyState" class="muted"></span></label>
                  <input class="input" type="password" id="apiKey" maxlength="160" placeholder="leer lassen = unverändert">
                  <p class="field-hint">API-Key aus Bambuddy unter Einstellungen → API.</p>
                </div>
              </div>
            </div>
            <div class="card" style="margin-top:22px">
              <div class="savebar">
                <button type="submit" class="btn btn-primary" id="btnSave">Speichern &amp; Neustart</button>
                <span class="msg" id="settingsMsg">Änderungen werden gespeichert und das Gerät startet neu.</span>
              </div>
            </div>
          </form>
        </section>

        <!-- System -->
        <section class="page hidden" id="page-system">
          <div class="page-header">
            <div class="page-header-copy">
              <div class="eyebrow">System · Gerät &amp; Firmware</div>
              <h1 class="page-title">Gerät &amp; <span class="accent">Status</span></h1>
              <p class="page-lead">Hardware-, Netzwerk- und Speicherinformationen des WT32-SC01 Plus.</p>
            </div>
          </div>
          <div class="two-col">
            <div class="card">
              <div class="card-head"><div><div class="eyebrow">GERÄT</div><h2 class="card-title">ShelfBuddy</h2></div><span class="badge badge-accent">WT32-SC01 Plus</span></div>
              <div class="kv-table">
                <div class="kv-row"><span class="k">Firmware</span><span class="v" id="sysVer">–</span></div>
                <div class="kv-row"><span class="k">Uptime</span><span class="v" id="sysUptime">–</span></div>
                <div class="kv-row"><span class="k">IP-Adresse</span><span class="v" id="sysIp">–</span></div>
                <div class="kv-row"><span class="k">RSSI</span><span class="v" id="sysRssi">–</span></div>
                <div class="kv-row full"><span class="k">Hostname</span><span class="v" id="sysHost">–</span></div>
                <div class="kv-row full"><span class="k">mDNS</span><span class="v" id="sysMdns">–</span></div>
                <div class="kv-row"><span class="k">Heap frei</span><span class="v" id="sysHeap">–</span></div>
                <div class="kv-row"><span class="k">PSRAM frei</span><span class="v" id="sysPsram">–</span></div>
              </div>
            </div>
            <div class="stack-col">
              <div class="card">
                <div class="card-head"><div><div class="eyebrow">Verbindung</div><h2 class="card-title">Bambuddy &amp; WiFi</h2></div></div>
                <div class="kv-table">
                  <div class="kv-row full"><span class="k">WiFi</span><span class="v" id="sysWifi">–</span></div>
                  <div class="kv-row full"><span class="k">Bambuddy</span><span class="v" id="sysBuddy">–</span></div>
                  <div class="kv-row full"><span class="k">Letzter Fehler</span><span class="v" id="sysError">–</span></div>
                </div>
              </div>
              <div class="card">
                <div class="card-head"><div><div class="eyebrow">Wartung</div><h2 class="card-title">Neustart</h2><p class="card-sub">Startet den ShelfBuddy neu; Einstellungen bleiben erhalten.</p></div></div>
                <button type="button" class="btn btn-danger-ghost" id="btnReboot">Gerät neu starten</button>
                <div class="msg small muted" id="rebootMsg" style="margin-top:10px"></div>
              </div>
            </div>
          </div>
          <div class="card">
            <div class="hint-box"><b>OTA-Update:</b> Firmware-Updates gehen per PlatformIO/ArduinoOTA über <code>bambutagger-shelfbuddy.local</code> (Passwort aus <code>include/secrets.h</code>).</div>
          </div>
        </section>
      </main>

      <!-- Live status rail -->
      <aside class="preview-col">
        <div class="preview-sticky">
          <div class="preview-card">
            <div class="preview-head">
              <div>
                <div class="preview-kicker">Live-Status</div>
                <div class="preview-title">ShelfBuddy</div>
              </div>
              <span id="railBadge" class="badge badge-muted"><span class="badge-dot"></span><span>–</span></span>
            </div>
            <div class="preview-divider"></div>
            <div class="preview-rows">
              <div class="preview-row"><span>WiFi</span><b id="railWifi">–</b></div>
              <div class="preview-row"><span>Bambuddy</span><b id="railBuddy">–</b></div>
              <div class="preview-row"><span>Regal</span><b id="railShelf">–</b></div>
              <div class="preview-row"><span>Belegt</span><b id="railFilled">–</b></div>
            </div>
            <div class="preview-divider"></div>
            <div class="display-frame-wrap">
              <div class="display-frame">
                <div class="disp">
                  <div class="disp-head">
                    <div class="disp-top">
                      <img src="data:image/png;base64,iVBORw0KGgoAAAANSUhEUgAAAYEAAAF7CAYAAAA0UDdbAAAA8HpUWHRSYXcgcHJvZmlsZSB0eXBlIGV4aWYAAHjajVFrbgYhCPzvKXoEeahwHPfxJb1Bj99ZxW73S5qURBhHFgY2nV+fr/RxGRsnLc2q15ph6urcASxP24anrMMPMwpETz61LSAjCqLMB+codoIHprh7NKGVvwotQB2o3A+9B789+S0Ksr0XCgVCs3M+4oMoJByKdN73UFTd2mO0Y89Ps/uoNK6lUlN45dxadWDjrA37PC6hr519FCpzoT/Euq9UhiY+hSTDi9hUKdep0hELPAknnnQXHZSOVIyCXwkJUO7RKEa9lvl7N/eO/rD/jJW+AZy5dvcCVXlDAAABhWlDQ1BJQ0MgcHJvZmlsZQAAeJx9kb9Lw0AcxV9TS0UqQu0g4pChOtlFRRxLFYtgobQVWnUwufQXNGlIUlwcBdeCgz8Wqw4uzro6uAqC4A8Q/wBxUnSREr+XFFrEeHDch3f3HnfvAKFVY6rZFwdUzTIyyYSYL6yKwVcEEEIYMYQlZuqp7GIOnuPrHj6+3sV4lve5P8egUjQZ4BOJ40w3LOIN4tlNS+e8TxxhFUkhPieeNOiCxI9cl11+41x2WOCZESOXmSeOEIvlHpZ7mFUMlXiGOKqoGuULeZcVzluc1VqDde7JXxgqaitZrtMcQxJLSCENETIaqKIGi/qqQiPFRIb2Ex7+UcefJpdMrioYORZQhwrJ8YP/we9uzdL0lJsUSgCBF9v+GAeCu0C7advfx7bdPgH8z8CV1vXXW8DcJ+nNrhY9Aoa2gYvrribvAZc7wMiTLhmSI/lpCqUS8H5G31QAhm+BgTW3t84+Th+AHHW1fAMcHAITZcpe93h3f29v/57p9PcDt7ZywhdWimUAAA12aVRYdFhNTDpjb20uYWRvYmUueG1wAAAAAAA8P3hwYWNrZXQgYmVnaW49Iu+7vyIgaWQ9Ilc1TTBNcENlaGlIenJlU3pOVGN6a2M5ZCI/Pgo8eDp4bXBtZXRhIHhtbG5zOng9ImFkb2JlOm5zOm1ldGEvIiB4OnhtcHRrPSJYTVAgQ29yZSA0LjQuMC1FeGl2MiI+CiA8cmRmOlJERiB4bWxuczpyZGY9Imh0dHA6Ly93d3cudzMub3JnLzE5OTkvMDIvMjItcmRmLXN5bnRheC1ucyMiPgogIDxyZGY6RGVzY3JpcHRpb24gcmRmOmFib3V0PSIiCiAgICB4bWxuczp4bXBNTT0iaHR0cDovL25zLmFkb2JlLmNvbS94YXAvMS4wL21tLyIKICAgIHhtbG5zOnN0RXZ0PSJodHRwOi8vbnMuYWRvYmUuY29tL3hhcC8xLjAvc1R5cGUvUmVzb3VyY2VFdmVudCMiCiAgICB4bWxuczpkYz0iaHR0cDovL3B1cmwub3JnL2RjL2VsZW1lbnRzLzEuMS8iCiAgICB4bWxuczpHSU1QPSJodHRwOi8vd3d3LmdpbXAub3JnL3htcC8iCiAgICB4bWxuczp0aWZmPSJodHRwOi8vbnMuYWRvYmUuY29tL3RpZmYvMS4wLyIKICAgIHhtbG5zOnhtcD0iaHR0cDovL25zLmFkb2JlLmNvbS94YXAvMS4wLyIKICAgeG1wTU06RG9jdW1lbnRJRD0iZ2ltcDpkb2NpZDpnaW1wOmVlNWNmMTQ2LTlkZTItNDBjMS05YzNkLTA4OGI1MTUzMmVkMiIKICAgeG1wTU06SW5zdGFuY2VJRD0ieG1wLmlpZDozMTg3OWFiOC1iYWJiLTQzNjMtYTMzMC0yOTcwODliZDcxNTIiCiAgIHhtcE1NOk9yaWdpbmFsRG9jdW1lbnRJRD0ieG1wLmRpZDpkNjA3YjVmNy0zNmViLTQ1OGUtYTM0Yi1iYzA3YjIzYWVhNWQiCiAgIGRjOkZvcm1hdD0iaW1hZ2UvcG5nIgogICBHSU1QOkFQST0iMi4wIgogICBHSU1QOlBsYXRmb3JtPSJXaW5kb3dzIgogICBHSU1QOlRpbWVTdGFtcD0iMTc3ODYxMTU0ODQ1MzA5OCIKICAgR0lNUDpWZXJzaW9uPSIyLjEwLjM4IgogICB0aWZmOk9yaWVudGF0aW9uPSIxIgogICB4bXA6Q3JlYXRvclRvb2w9IkdJTVAgMi4xMCIKICAgeG1wOk1ldGFkYXRhRGF0ZT0iMjAyNjowNToxMlQyMDo0NTo0OCswMjowMCIKICAgeG1wOk1vZGlmeURhdGU9IjIwMjY6MDU6MTJUMjA6NDU6NDgrMDI6MDAiPgogICA8eG1wTU06SGlzdG9yeT4KICAgIDxyZGY6U2VxPgogICAgIDxyZGY6bGkKICAgICAgc3RFdnQ6YWN0aW9uPSJzYXZlZCIKICAgICAgc3RFdnQ6Y2hhbmdlZD0iLyIKICAgICAgc3RFdnQ6aW5zdGFuY2VJRD0ieG1wLmlpZDo5NDI2ZmRjZS03YTEwLTQ4NDgtYmNkMS04ODUyNTdjOGE2NWYiCiAgICAgIHN0RXZ0OnNvZnR3YXJlQWdlbnQ9IkdpbXAgMi4xMCAoV2luZG93cykiCiAgICAgIHN0RXZ0OndoZW49IjIwMjYtMDUtMTJUMjA6NDU6NDgiLz4KICAgIDwvcmRmOlNlcT4KICAgPC94bXBNTTpIaXN0b3J5PgogIDwvcmRmOkRlc2NyaXB0aW9uPgogPC9yZGY6UkRGPgo8L3g6eG1wbWV0YT4KICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgIAogICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgCiAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAKICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgIAogICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgCiAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAKICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgIAogICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgCiAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAKICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgIAogICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgCiAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAKICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgIAogICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgCiAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAKICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgIAogICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgCiAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAKICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgIAogICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgICAgCiAgICAgICAgICAgICAgICAgICAgICAgICAgIAo8P3hwYWNrZXQgZW5kPSJ3Ij8+jmPnfQAAAAZiS0dEAP8A/AD1Qi7w1AAAAAlwSFlzAAAuIwAALiMBeKU/dgAAAAd0SU1FB+oFDBItMOBsv9EAAAAZdEVYdENvbW1lbnQAQ3JlYXRlZCB3aXRoIEdJTVBXgQ4XAAAgAElEQVR42u2dPW8bW5KGi2aDIjGQIwYKJGAwgLL5Nwo2NRwtrqMF7s8QsJGFjQynG9x/s5mBxQJ24ECRhAtLBGVtcNmeVqtJ9sf5qKrzvPFcj83urqfet86HCEIIIYQQQgghhBAqSDN+AmRR95u7ubL39/l08faJJ4OsqeInQAYL/fzi8vxh82Oj5u+6WC3kfnO3FJEnQIGAAELTi/3eQv+0/Sm///Gbun/H+mz9MK/ejAUFgEBZRByEVBZ7rYV+qq6vbqQLFIvVQr5++dYEBFBAQAC5KvhFFfupgOiAAmBAQACZKfqvCj7FfrprwC0gIIC0Fv4XRZ+Cn8UtAAQEBFCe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" alt=""><span>SHELFBUDDY</span>
                      <span class="disp-icons">
                        <span id="dispWifi" class="disp-ico"><svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2.2" stroke-linecap="round"><path d="M2.5 8.5a15 15 0 0 1 19 0"/><path d="M5.5 12a10.5 10.5 0 0 1 13 0"/><path d="M8.5 15.5a6 6 0 0 1 7 0"/><circle cx="12" cy="19" r="1.2" fill="currentColor" stroke="none"/></svg></span>
                        <span id="dispBuddy" class="disp-ico"><svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round" stroke-linejoin="round"><path d="M7 18h10a4 4 0 0 0 .7-7.94A6 6 0 0 0 6.2 8.7 4.5 4.5 0 0 0 7 18z"/><path d="M12 12v4"/><path d="M10 14l2-2 2 2"/></svg></span>
                      </span>
                    </div>
                    <div class="disp-name-row"><span class="disp-name" id="dispName">ShelfBuddy</span><span class="disp-page" id="dispPage"></span></div>
                    <div class="disp-sub" id="dispSub">Loading...</div>
                  </div>
                  <div class="disp-grid" id="dispGrid"></div>
                  <div class="disp-foot" id="dispHint">Swipe down: Settings · Swipe left/right: Shelf</div>
                </div>
              </div>
            </div>
            <div class="preview-note">Display-Vorschau 320×480 · Swipe links/rechts wechselt das Regal, Swipe nach unten öffnet die Einstellungen.</div>
          </div>
        </div>
      </aside>
    </div>

    <footer class="site-footer">
      <span>BambuTagger ShelfBuddy</span><span class="footer-sep">·</span>
      <a href="https://www.bambutagger.de" target="_blank" rel="noreferrer">bambutagger.de</a><span class="footer-sep">·</span>
      <a href="https://ko-fi.com/bambutagger" target="_blank" rel="noreferrer">Ko-fi</a>
    </footer>
  </div>
</div>

<script>
const $ = id => document.getElementById(id);
const ROUTES = ['overview', 'shelves', 'settings', 'system'];
let shelves = [];
let shelfIndex = 0;
const dispShelfIndex = 0;

function parseRoute() {
  const raw = (location.hash || '#/').replace(/^#\/?/, '').split('?')[0].toLowerCase();
  return ROUTES.includes(raw) ? raw : 'overview';
}
function applyRoute() {
  const route = parseRoute();
  ROUTES.forEach(r => $('page-' + r).classList.toggle('hidden', r !== route));
  document.querySelectorAll('.nav-item').forEach(el => {
    el.classList.toggle('is-active', el.dataset.route === route);
  });
  window.scrollTo({ top: 0, behavior: 'instant' });
}
window.addEventListener('hashchange', applyRoute);

function escapeHtml(s) {
  return String(s || '').replace(/[&<>"']/g, c => ({'&':'&amp;','<':'&lt;','>':'&gt;','"':'&quot;',"'":'&#39;'}[c]));
}
function hexColor(rgb) { return '#' + (Number(rgb) >>> 0).toString(16).padStart(6, '0'); }
function compactName(name) {
  const m = /^Row\s+(\d+)\s+Col\s+(\d+)$/.exec(name || '');
  return m ? `R${m[1]} C${m[2]}` : (name || '?');
}
function computeGrid(slots) {
  const n = slots.length;
  const parsed = slots.map(s => {
    const m = /^Row\s+(\d+)\s+Col\s+(\d+)$/i.exec(s.name || '');
    return m ? { r: Number(m[1]), c: Number(m[2]) } : null;
  });
  if (n > 0 && parsed.every(Boolean)) {
    let rows = 0, cols = 0;
    parsed.forEach(p => { rows = Math.max(rows, p.r); cols = Math.max(cols, p.c); });
    if (rows > 0 && cols > 0) return { rows, cols, cells: parsed };
  }
  let cols = 1;
  while (cols < 5 && cols * cols < n) cols++;
  const rows = Math.max(1, Math.ceil(n / cols));
  return { rows, cols, cells: slots.map((_, i) => ({ r: Math.floor(i / cols) + 1, c: (i % cols) + 1 })) };
}
function fmtUptime(sec) {
  sec = Number(sec) || 0;
  const d = Math.floor(sec / 86400), h = Math.floor(sec % 86400 / 3600), m = Math.floor(sec % 3600 / 60);
  if (d > 0) return `${d}d ${h}h`;
  if (h > 0) return `${h}h ${m}m`;
  return `${m}m ${sec % 60}s`;
}
function fmtBytes(n) {
  n = Number(n) || 0;
  if (n > 1048576) return (n / 1048576).toFixed(1) + ' MB';
  if (n > 1024) return Math.round(n / 1024) + ' KB';
  return n + ' B';
}
async function getJson(url, opts) {
  const r = await fetch(url, opts);
  if (!r.ok) throw new Error('HTTP ' + r.status);
  return await r.json();
}

function tileHtml(slot, cell) {
  const sw = slot.swatches || [];
  const label = escapeHtml(compactName(slot.name));
  const title = escapeHtml(slot.path || slot.name || '');
  const place = cell ? ` style="grid-row:${cell.r};grid-column:${cell.c}"` : '';
  let inner = '';
  if (!sw.length) inner = '<span class="empty_circle"></span>';
  else inner = sw.slice(0, 8).map(s => `<span class="sw" style="background:${hexColor(s.rgb)}" title="${escapeHtml([s.material, s.color_name, s.brand].filter(Boolean).join(' · ') || ('Spule #' + s.spool_id))}"></span>`).join('');
  return `<div class="tile ${sw.length ? 'occupied' : ''} ${sw.length > 2 ? 'multi' : ''}"${place}><div class="lbl" title="${title}">${label}</div><div class="swatches">${inner}</div></div>`;
}
function dispTileHtml(slot, cell) {
  const sw = slot.swatches || [];
  const label = escapeHtml(compactName(slot.name));
  const place = cell ? ` style="grid-row:${cell.r};grid-column:${cell.c}"` : '';
  let inner = '';
  if (!sw.length) inner = '<span class="disp-empty"></span>';
  else inner = sw.slice(0, 4).map(s => `<span class="disp-sw" style="background:${hexColor(s.rgb)}"></span>`).join('');
  return `<div class="disp-tile ${sw.length ? 'occupied' : ''} ${sw.length > 2 ? 'multi' : ''}"${place}><div class="lbl">${label}</div>${inner}</div>`;
}

let lastStatus = null;
function renderRail(status) {
  const wifiOk = status && status.wifi_connected;
  const buddyOk = status && status.bambuddy_connected;
  const buddyLoaded = status && status.bambuddy_loaded;
  const railCls = (wifiOk && buddyOk) ? 'badge-accent' : ((wifiOk && buddyLoaded) ? 'badge-warning' : 'badge-danger');
  const railText = (wifiOk && buddyOk) ? 'Online' : (wifiOk ? (buddyLoaded ? 'Bambuddy veraltet' : 'Bambuddy getrennt') : 'WiFi getrennt');
  $('railBadge').className = 'badge ' + railCls;
  $('railBadge').innerHTML = '<span class="badge-dot"></span><span>' + railText + '</span>';
  $('railWifi').textContent = wifiOk ? `${status.wifi_ssid} · ${status.rssi} dBm` : 'nicht verbunden';
  $('railBuddy').textContent = buddyOk ? 'verbunden' : (buddyLoaded ? 'veraltet' : (status.buddy_error || 'nicht verbunden'));
  $('dispWifi').style.color = wifiOk ? '#00c64d' : '#ffb74d';
  $('dispBuddy').style.color = buddyOk ? '#00c64d' : (buddyLoaded ? '#ffb74d' : (status.buddy_error ? '#ff8888' : '#808080'));
}

function renderShelfViews() {
  const tabs = $('shelfTabs');
  tabs.innerHTML = '';
  if (!shelves.length) {
    $('tiles').innerHTML = '<div class="muted small">Keine Regale/Lagerorte in Bambuddy gefunden.</div>';
    $('overviewTiles').innerHTML = '<div class="muted small">Keine Regale/Lagerorte in Bambuddy gefunden.</div>';
    $('dispGrid').innerHTML = '';
    $('dispName').textContent = 'No shelves';
    $('dispSub').textContent = 'No storage locations in Bambuddy';
    $('dispPage').textContent = '';
    $('railShelf').textContent = '–';
    $('railFilled').textContent = '–';
    $('shelfCountBadge').textContent = '0 Regale';
    return;
  }
  if (shelfIndex >= shelves.length) shelfIndex = shelves.length - 1;
  shelves.forEach((sh, idx) => {
    const b = document.createElement('button');
    b.type = 'button';
    b.className = 'tab' + (idx === shelfIndex ? ' active' : '');
    b.textContent = sh.name || sh.path || `Shelf ${idx + 1}`;
    b.onclick = () => { shelfIndex = idx; renderShelfViews(); };
    tabs.appendChild(b);
  });
  const sh = shelves[shelfIndex];
  const slots = sh.slots || [];
  const filled = slots.filter(s => (s.swatches || []).length > 0).length;
  const grid = computeGrid(slots);
  const tilesHtml = slots.length
    ? slots.map((slot, i) => tileHtml(slot, grid.cells[i])).join('')
    : '<div class="muted small">Keine Lagerorte auf diesem Regal.</div>';
  for (const id of ['tiles', 'overviewTiles']) {
    const el = $(id);
    el.style.gridTemplateColumns = `repeat(${grid.cols}, minmax(0, 1fr))`;
    el.style.gridTemplateRows = `repeat(${grid.rows}, minmax(0, 1fr))`;
    el.innerHTML = tilesHtml;
  }
  $('shelfCountBadge').textContent = `${shelves.length} Regal${shelves.length === 1 ? '' : 'e'} · ${filled} / ${slots.length} belegt`;
  $('railShelf').textContent = sh.name || sh.path || '–';
  $('railFilled').textContent = `${filled} / ${slots.length}`;

  // Display preview (320x480 grid, positioned by Row/Col)
  const disp = shelves[Math.min(dispShelfIndex, shelves.length - 1)];
  const dslots = disp.slots || [];
  const dfilled = dslots.filter(s => (s.swatches || []).length > 0).length;
  $('dispName').textContent = disp.name || disp.path || 'Shelf';
  $('dispPage').textContent = `${Math.min(dispShelfIndex, shelves.length - 1) + 1} / ${shelves.length}`;
  $('dispSub').textContent = `${dfilled} / ${dslots.length} filled`;
  const dgrid = computeGrid(dslots);
  $('dispGrid').style.gridTemplateColumns = `repeat(${dgrid.cols}, minmax(0, 1fr))`;
  $('dispGrid').style.gridTemplateRows = `repeat(${dgrid.rows}, minmax(0, 1fr))`;
  $('dispGrid').innerHTML = dslots.map((slot, i) => dispTileHtml(slot, dgrid.cells[i])).join('');
  $('dispHint').textContent = shelves.length <= 1 ? 'Swipe down: Settings' : 'Swipe down: Settings · Swipe left/right: Shelf';
}

async function refreshStatus() {
  try {
    const s = await getJson('/api/status');
    lastStatus = s;
    const wifiOk = !!s.wifi_connected;
    const buddyOk = !!s.bambuddy_connected;
    const buddyLoaded = !!s.bambuddy_loaded;
    $('statIp').textContent = s.ip || '–';
    $('statHost').textContent = (s.hostname || 'bambutagger-shelfbuddy') + '.local';
    $('statShelves').textContent = s.shelf_count ?? '–';
    $('statSlots').textContent = `${s.slot_count ?? 0} Lagerorte`;
    $('statFilled').textContent = `${s.filled_slots ?? 0} / ${s.slot_count ?? 0}`;
    $('statUptime').textContent = fmtUptime(s.uptime_s);
    $('statFirmware').textContent = `v${s.version || '–'}`;

    $('sideDot').className = 'conn-dot ' + (wifiOk ? 'is-on' : 'is-off');
    $('sideTitle').textContent = wifiOk ? 'ShelfBuddy online' : 'ShelfBuddy offline';
    $('sideSub').textContent = `v${s.version || '–'} · ${s.ip || s.hostname || '–'}`;

    const heroCls = (wifiOk && buddyOk) ? 'badge-accent' : ((wifiOk && buddyLoaded) ? 'badge-warning' : 'badge-danger');
    const heroText = (wifiOk && buddyOk) ? 'Verbunden' : (wifiOk ? (buddyLoaded ? 'Bambuddy veraltet' : 'Bambuddy getrennt') : 'WiFi getrennt');
    $('heroBadge').className = 'badge ' + heroCls;
    $('heroBadge').innerHTML = '<span class="badge-dot"></span><span>' + heroText + '</span>';
    $('mobileBadge').className = 'badge ' + heroCls;
    $('mobileBadge').innerHTML = '<span class="badge-dot"></span><span>' + (wifiOk ? 'Online' : 'Offline') + '</span>';
    $('heroTitle').textContent = (s.hostname || 'bambutagger-shelfbuddy');
    $('heroMeta').textContent = `BambuTagger ShelfBuddy v${s.version || '–'} · ${s.ip || '–'} · Uptime ${fmtUptime(s.uptime_s)}`;
    $('factWifi').innerHTML = wifiOk ? `<span class="state ok">${escapeHtml(s.wifi_ssid || '')}</span> · ${s.rssi ?? '?'} dBm` : '<span class="state err">nicht verbunden</span>';
    $('factBuddy').innerHTML = buddyOk ? '<span class="state ok">verbunden</span>' : (buddyLoaded ? '<span class="state warn">veraltet</span>' : '<span class="state err">nicht verbunden</span>');
    $('factMdns').textContent = (s.hostname || 'bambutagger-shelfbuddy') + '.local';
    $('factVer').textContent = 'v' + (s.version || '–');
    $('factBuddyUrl').textContent = s.bambuddy_url || '–';

    $('sysVer').textContent = 'v' + (s.version || '–');
    $('sysUptime').textContent = fmtUptime(s.uptime_s);
    $('sysIp').textContent = s.ip || '–';
    $('sysRssi').textContent = wifiOk ? `${s.rssi ?? '?'} dBm` : '–';
    $('sysHost').textContent = s.hostname || '–';
    $('sysMdns').textContent = (s.hostname || 'bambutagger-shelfbuddy') + '.local';
    $('sysHeap').textContent = fmtBytes(s.heap_free);
    $('sysPsram').textContent = fmtBytes(s.psram_free);
    $('sysWifi').innerHTML = wifiOk ? `<span class="state ok">${escapeHtml(s.wifi_ssid || '')}</span> · ${escapeHtml(s.ip || '')}` : '<span class="state err">nicht verbunden</span>';
    $('sysBuddy').innerHTML = buddyOk ? `<span class="state ok">verbunden</span> · ${escapeHtml(s.bambuddy_url || '')}` : (buddyLoaded ? '<span class="state warn">veraltet</span>' : '<span class="state err">nicht verbunden</span>');
    $('sysError').textContent = s.buddy_error || '–';
    renderRail(s);
  } catch (e) {
    $('sideDot').className = 'conn-dot is-off';
    $('sideTitle').textContent = 'ShelfBuddy nicht erreichbar';
    $('sideSub').textContent = 'Verbindung wird wiederhergestellt…';
    $('heroBadge').className = 'badge badge-danger';
    $('heroBadge').innerHTML = '<span class="badge-dot"></span><span>Offline</span>';
    $('railBadge').className = 'badge badge-danger';
    $('railBadge').innerHTML = '<span class="badge-dot"></span><span>Offline</span>';
  }
}

async function refreshShelves() {
  try {
    const d = await getJson('/api/shelves');
    shelves = d.shelves || [];
    if (shelfIndex >= shelves.length) shelfIndex = Math.max(0, shelves.length - 1);
    renderShelfViews();
    $('shelfMsg').textContent = d.error ? ('Fehler: ' + d.error) : '';
  } catch (e) {
    $('shelfMsg').textContent = 'Regale konnten nicht geladen werden: ' + e.message;
  }
}

async function loadSettings() {
  try {
    const s = await getJson('/api/settings');
    $('wifiSsid').value = s.wifi_ssid || '';
    $('bambuddyUrl').value = s.bambuddy_url || '';
    $('wifiPass').placeholder = s.wifi_password_set ? 'leer lassen = unverändert' : 'kein Passwort gesetzt';
    $('apiKey').placeholder = s.bambuddy_api_key_set ? 'leer lassen = unverändert' : 'API-Key eingeben';
    $('passState').textContent = s.wifi_password_set ? '· gesetzt' : '· nicht gesetzt';
    $('keyState').textContent = s.bambuddy_api_key_set ? '· gesetzt' : '· nicht gesetzt';
  } catch (e) {
    $('settingsMsg').textContent = 'Einstellungen konnten nicht geladen werden: ' + e.message;
    $('settingsMsg').className = 'msg err';
  }
}

$('btnScan').onclick = async () => {
  const list = $('scanList');
  list.innerHTML = '<div class="muted small">Suche WLAN-Netze…</div>';
  $('btnScan').disabled = true;
  try {
    const d = await getJson('/api/wifi/scan', { method: 'POST' });
    const nets = d.networks || [];
    list.innerHTML = '';
    if (!nets.length) {
      list.innerHTML = '<div class="muted small">Keine WLAN-Netze gefunden.</div>';
      return;
    }
    nets.forEach(n => {
      const item = document.createElement('button');
      item.type = 'button';
      item.className = 'scan-item';
      item.innerHTML = `<span>${escapeHtml(n.ssid)}${n.secure ? ' 🔒' : ''}</span><span class="muted">${n.rssi} dBm</span>`;
      item.onclick = () => { $('wifiSsid').value = n.ssid; list.innerHTML = ''; $('wifiPass').focus(); };
      list.appendChild(item);
    });
  } catch (e) {
    list.innerHTML = '<div class="small" style="color:#ff9ba6">Scan fehlgeschlagen: ' + escapeHtml(e.message) + '</div>';
  } finally {
    $('btnScan').disabled = false;
  }
};

$('formSettings').onsubmit = async (ev) => {
  ev.preventDefault();
  const msg = $('settingsMsg');
  const btn = $('btnSave');
  msg.textContent = '';
  msg.className = 'msg';
  const payload = {
    wifi_ssid: $('wifiSsid').value.trim(),
    bambuddy_url: $('bambuddyUrl').value.trim()
  };
  const pass = $('wifiPass').value;
  const key = $('apiKey').value.trim();
  if (pass.length > 0) payload.wifi_password = pass;
  if (key.length > 0) payload.bambuddy_api_key = key;
  btn.disabled = true;
  try {
    const r = await getJson('/api/settings', {
      method: 'POST',
      headers: { 'Content-Type': 'application/json' },
      body: JSON.stringify(payload)
    });
    msg.textContent = r.message || 'Gespeichert – Gerät startet neu…';
    msg.className = 'msg ok';
    setTimeout(() => location.reload(), 7000);
  } catch (e) {
    msg.textContent = 'Speichern fehlgeschlagen: ' + e.message;
    msg.className = 'msg err';
    btn.disabled = false;
  }
};

$('btnReboot').onclick = async () => {
  const msg = $('rebootMsg');
  if (!confirm('ShelfBuddy wirklich neu starten?')) return;
  $('btnReboot').disabled = true;
  msg.textContent = 'Neustart wird ausgelöst…';
  try {
    await getJson('/api/reboot', { method: 'POST' });
    msg.textContent = 'Gerät startet neu…';
    setTimeout(() => location.reload(), 6000);
  } catch (e) {
    msg.textContent = 'Neustart fehlgeschlagen: ' + e.message;
    $('btnReboot').disabled = false;
  }
};

applyRoute();
refreshStatus();
refreshShelves();
loadSettings();
setInterval(refreshStatus, 4000);
setInterval(refreshShelves, 5000);
</script>
</body>
</html>
)rawliteral";
