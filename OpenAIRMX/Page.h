#pragma once
static constexpr char page[] = R"HTML(<!doctype html>
<html lang="zh-CN"><head><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1">
<title>OpenAIRMX</title></head><body>
<div id="airmx-weekly">
  <main id="oa-dashboard" class="oa-phone" aria-label="OpenAIRMX 本地控制">
    <header class="oa-header">
      <div><span class="oa-wordmark">OpenAIRMX</span><h2 id="oa-model">AirWater A3S</h2></div>
      <span class="oa-demo" id="oa-connection" role="status">正在连接</span>
    </header>
    <div id="oa-strip" hidden>
      <nav id="oa-devices" aria-label="选择设备"></nav>
      <a href="#devices" id="oa-manage" aria-label="管理设备">
        <svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="1.8" stroke-linecap="round" aria-hidden="true">
          <path d="M3 6h18M3 12h18M3 18h18"/>
        </svg>
      </a>
    </div>

    <section class="oa-hero" aria-label="主要读数">
      <div><p id="oa-reading">当前湿度</p><strong id="oa-current"><span id="oa-current-value">—</span><small id="oa-current-unit" hidden>%</small></strong><small id="oa-source"></small></div>
      <button type="button" id="oa-power"><span class="oa-icon oa-icon-power" aria-hidden="true"></span><span>电源</span></button>
    </section>

    <section class="oa-card oa-climate" aria-label="设备读数">
      <div class="oa-temp"><p><span class="oa-icon oa-icon-temp" aria-hidden="true"></span><span id="oa-temp-label">室温</span></p><b id="oa-temperature">—</b></div>
      <div class="oa-water"><p><span class="oa-icon oa-icon-water" aria-hidden="true"></span><span id="oa-secondary">水位</span></p><b id="oa-water">—</b></div>
    </section>

    <section id="oa-pro-info" class="oa-card" hidden>
      <div class="oa-line"><h3>滤网读数</h3><span class="oa-muted">AirPro · 实验支持</span></div>
      <div class="oa-filters"><div>初效<b id="oa-g4"></b></div><div>活性炭<b id="oa-carbon"></b></div><div>HEPA<b id="oa-hepa"></b></div></div>
      <p class="oa-muted" id="oa-monitor" hidden></p>
      <div class="oa-line"><span id="oa-heat"></span><button id="oa-denoise" type="button">降噪</button></div>
    </section>
    <p id="oa-device-message" role="status" hidden></p>
    <section class="oa-card oa-mode" aria-labelledby="oa-mode-title">
      <h3 id="oa-mode-title">运行模式</h3>
      <div class="oa-segments" role="group" aria-label="运行模式">
        <button type="button" data-mode="auto" aria-pressed="true">智能</button>
        <button type="button" data-mode="sleep" aria-pressed="false">静音</button>
        <button type="button" data-mode="manual" aria-pressed="false">手动</button>
        <button type="button" data-mode="turbo" hidden aria-pressed="false">强力</button>
      </div>
      <div data-mode-panel="auto" hidden>
        <p class="oa-range-label">目标湿度 <output id="oa-target-current"></output></p>
        <div class="oa-levels" role="group" aria-label="目标湿度">
          <button type="button" data-target="40" aria-pressed="false">40%</button>
          <button type="button" data-target="45" aria-pressed="false">45%</button>
          <button type="button" data-target="50" aria-pressed="false">50%</button>
          <button type="button" data-target="55" aria-pressed="false">55%</button>
          <button type="button" data-target="60" aria-pressed="false">60%</button>
        </div>
      </div>
      <div data-mode-panel="sleep" hidden><p class="oa-muted">风量由设备自动调节</p></div>
      <div data-mode-panel="manual" hidden>
        <p class="oa-range-label">风速档位 <output id="oa-fan-current"></output></p>
        <div class="oa-levels" role="group" aria-label="风速档位">
          <button type="button" data-fan="20" aria-pressed="false" aria-label="1档，风量 20%">1档</button>
          <button type="button" data-fan="40" aria-pressed="false" aria-label="2档，风量 40%">2档</button>
          <button type="button" data-fan="60" aria-pressed="false" aria-label="3档，风量 60%">3档</button>
          <button type="button" data-fan="80" aria-pressed="false" aria-label="4档，风量 80%">4档</button>
          <button type="button" data-fan="100" aria-pressed="false" aria-label="5档，风量 100%">5档</button>
        </div>
      </div>
    </section>

    <section class="oa-plans" aria-labelledby="oa-title">
      <div class="oa-line oa-plans-head">
        <h3 id="oa-title">每周定时</h3>
        <button type="button" id="oa-add" disabled aria-label="新增定时"><i class="oa-cross" aria-hidden="true"></i></button>
      </div>

      <dialog id="oa-dialog" aria-labelledby="oa-editor-title">
        <form class="oa-editor" id="oa-editor">
          <div class="oa-editor-header">
            <button type="button" id="oa-cancel" aria-label="取消"><i class="oa-cross" aria-hidden="true"></i></button>
            <h4 id="oa-editor-title">新增定时</h4>
            <button type="submit" class="oa-save" aria-label="保存"><i class="oa-tick" aria-hidden="true"></i></button>
          </div>
          <div class="oa-wheels" role="group" aria-label="执行时间">
            <div role="spinbutton" tabindex="0" aria-label="时段" id="oa-period"></div>
            <div role="spinbutton" tabindex="0" aria-label="小时" id="oa-hour"></div>
            <div role="spinbutton" tabindex="0" aria-label="分钟" id="oa-minute"></div>
          </div>
          <div class="oa-settings">
            <button type="button" id="oa-repeat" class="oa-setting"><span>重复</span><span class="oa-choice"></span></button>
            <fieldset id="oa-days" hidden><legend>每周重复</legend></fieldset>
          </div>
          <div class="oa-settings">
            <button type="button" id="oa-action" class="oa-setting"><span>执行动作</span><span class="oa-choice"></span></button>
            <button type="button" id="oa-start-mode" class="oa-setting"><span>开机模式</span><span class="oa-choice"></span></button>
            <button type="button" id="oa-start-value" class="oa-setting" hidden><span id="oa-start-value-label">目标湿度</span><span class="oa-choice"></span></button>
          </div>
          <div class="oa-menu" id="oa-menu" role="group" hidden></div>
          <p id="oa-error" role="alert" hidden></p>
          <div class="oa-form-actions">
            <button type="button" id="oa-remove" hidden>删除定时</button>
          </div>
        </form>
      </dialog>

      <p id="oa-weekly-state" role="status">正在读取定时</p>
      <p id="oa-feedback" role="status" hidden></p>
      <div class="oa-list" id="oa-list" aria-label="定时列表"></div>
    </section>
    <section class="oa-card oa-countdown">
      <div class="oa-line">
        <label for="oa-countdown">倒计时关机</label>
        <span class="oa-select">
          <select id="oa-countdown">
            <option value="">未设定</option>
            <option value="30">30 分钟后</option>
            <option value="60">1 小时后</option>
            <option value="120">2 小时后</option>
          </select>
        </span>
      </div>
      <div class="oa-countdown-readout">
        <span id="oa-countdown-label" role="status">剩余时间</span>
        <output id="oa-countdown-clock" role="timer" aria-live="off" aria-labelledby="oa-countdown-label">--:--:--</output>
      </div>
    </section>
    <details class="oa-card oa-settings">
      <summary>设备设置</summary>
      <a href="#devices" id="oa-single-manage" hidden>修改设备名称<span aria-hidden="true">›</span></a>
      <div class="oa-line oa-edit-line"><label for="oa-water-type">水箱用水</label>
        <span class="oa-select">
          <select id="oa-water-type"><option value="">请选择</option><option value="1">过滤水</option><option value="2">自来水</option></select>
        </span>
        <button type="button" id="oa-save-water">保存</button>
      </div>
      <div class="oa-line oa-edit-line"><button type="button" id="oa-lock">童锁</button>
        <button type="button" id="oa-anion">负离子</button></div>
    </details>
    <details class="oa-card oa-settings">
      <summary>家庭 Wi-Fi</summary>
      <p id="oa-home-state" role="status">正在读取</p>
      <p id="oa-home-error" role="alert" hidden></p>
      <p id="oa-home-address" hidden><a id="oa-home-link"></a></p>
      <form id="oa-home-form" hidden>
        <div class="oa-line oa-edit-line"><label for="oa-ssid">Wi-Fi 名称</label><input id="oa-ssid" required maxlength="32" autocomplete="off"></div>
        <div class="oa-line oa-edit-line"><label for="oa-wifi-key">Wi-Fi 密码</label><input id="oa-wifi-key" type="password" maxlength="63" autocomplete="off"></div>
        <div class="oa-line oa-edit-line"><button id="oa-home-clear" type="button">断开家庭 Wi-Fi</button><button type="submit">连接</button></div>
      </form>
    </details>
    <details class="oa-card oa-settings" id="oa-update">
      <summary>固件升级 <span id="oa-version"></span></summary>
      <p class="oa-note">仅在可信的家庭网络中使用。请选择 OpenAIRMX 的 OTA 应用文件。升级时会短暂断开，请保持供电。</p>
      <form id="oa-ota-form">
        <input id="oa-file" type="file" required accept=".bin" aria-label="OTA 固件">
        <div class="oa-line oa-edit-line"><label for="oa-key">升级码</label><input id="oa-key" type="password" required maxlength="32" minlength="32" autocomplete="off">
        <button type="submit">升级</button></div>
      </form>
      <p id="oa-upgrade-status" role="status" class="oa-note">升级码保存在安装时生成的本地文件里，可通过 USB 找回。</p>
    </details>
  </main>
  <section id="oa-manager" class="oa-phone" aria-labelledby="oa-manager-title" hidden>
    <form id="oa-layout" autocomplete="off">
      <header class="oa-manage-head">
        <button type="button" id="oa-return" aria-label="返回">
          <svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round" stroke-linejoin="round" aria-hidden="true"><path d="m15 4-8 8 8 8"/></svg>
        </button>
        <h3 id="oa-manager-title">管理设备</h3>
        <button id="oa-layout-save" type="submit">保存</button>
      </header>
      <p id="oa-layout-hint"></p>
      <div id="oa-arrange"></div>
      <p id="oa-layout-error" role="alert" hidden></p>
      <p id="oa-layout-help">清空名称并保存，可恢复默认名称。</p>
    </form>
  </section>
  <template id="oa-device-row">
    <div class="oa-device-row">
      <label><input type="text" maxlength="12" spellcheck="false" enterkeyhint="done"><small></small></label>
      <div class="oa-move">
        <button type="button" data-up><svg viewBox="0 0 24 24" aria-hidden="true"><path d="m5 15 7-7 7 7"/></svg></button>
        <button type="button" data-down><svg viewBox="0 0 24 24" aria-hidden="true"><path d="m5 9 7 7 7-7"/></svg></button>
      </div>
    </div>
  </template>
  <template id="oa-rule-template">
    <article class="oa-rule">
      <button type="button" data-edit class="oa-edit">
        <time></time>
        <span data-kind></span>
        <span data-repeat></span>
      </button>
      <label class="oa-switch"><input type="checkbox" role="switch"><span aria-hidden="true"></span></label>
    </article>
  </template>
</div>
<style>
body {margin:0;background:#030304}
#airmx-weekly details.oa-settings {padding:16px var(--oa-inset);background:var(--oa-glass)}
#airmx-weekly details.oa-settings summary {min-height:32px}
#airmx-weekly .oa-edit-line {margin-top:8px}
#airmx-weekly .oa-edit-line input {width:min(130px,48%);min-height:44px;padding:4px 8px;border:1px solid #514a69;border-radius:10px;color:#fff;background:#191624}
#airmx-weekly #oa-home-link {color:#b6c0ff}
#airmx-weekly #oa-device-message,#airmx-weekly #oa-weekly-state {margin:6px 0;color:#c7c7d0;font-size:13px}
#airmx-weekly #oa-source {color:#ebedff}
#airmx-weekly .oa-range-label output {color:#b9b8cd;font-size:13px}
#airmx-weekly button:disabled {opacity:.48}
#airmx-weekly {padding:12px;}
#airmx-weekly [hidden] {display:none !important;}
#airmx-weekly .oa-phone {
  color-scheme:dark; max-width:420px; margin:auto; box-sizing:border-box;
  --oa-inset:clamp(14px,4vw,18px);
  --oa-glass:linear-gradient(160deg,rgba(255,255,255,.090),rgba(255,255,255,.065));
  --oa-control:linear-gradient(155deg,rgba(255,255,255,.14),rgba(255,255,255,.065));
  --oa-rim:inset 0 1px 1px rgba(255,255,255,.22),inset 0 -1px 1px rgba(255,255,255,.065);
  padding:clamp(12px,4vw,24px); border-radius:30px; color:#f8f8fa;
  background:radial-gradient(ellipse 88% 220px at 42% 140px,#20213e 0%,#0b0c19 60%,transparent 100%),#030304;
  font:15px/1.45 system-ui,-apple-system,sans-serif;
}
#airmx-weekly h2,#airmx-weekly h3,#airmx-weekly h4,#airmx-weekly p {margin:0}
#airmx-weekly h2 {font-size:27px;letter-spacing:-.025em;line-height:1.14}
#airmx-weekly h3 {font-size:18px}
#airmx-weekly h4 {font-size:17px}
#airmx-weekly button,#airmx-weekly input,#airmx-weekly select {font:inherit; box-sizing:border-box}
#airmx-weekly button {color:inherit;min-height:44px;border:0;border-radius:13px;background:var(--oa-control);padding:5px 9px}
#airmx-weekly button:focus-visible,#airmx-weekly input:focus-visible,#airmx-weekly select:focus-visible {outline:2px solid #b4abff;outline-offset:2px}
#airmx-weekly .oa-line,#airmx-weekly .oa-header,#airmx-weekly .oa-hero {display:flex;align-items:center;justify-content:space-between;gap:10px}
#airmx-weekly .oa-muted {color:#b9b8cd}
#airmx-weekly .oa-demo {color:#aaaab5;white-space:nowrap;font-size:13px}
#airmx-weekly .oa-hero {margin-top:19px;padding:17px var(--oa-inset);border-radius:24px;background:linear-gradient(110deg,#7588f4 0%,#555dd7 48%,#3f30b7 100%);color:#fff}
#airmx-weekly .oa-hero strong {font-size:53px;line-height:1;font-variant-numeric:tabular-nums;display:block}
#airmx-weekly .oa-hero strong small {font-size:25px;font-weight:600;margin-left:3px}
#airmx-weekly #oa-power {
  display:inline-flex;align-items:center;justify-content:center;gap:7px;flex:none;
  margin-inline-start:auto;white-space:nowrap;padding:0 14px;border-radius:999px;
  background:linear-gradient(155deg,rgba(255,255,255,.18),rgba(255,255,255,.045)),rgba(31,23,101,.21);
  border:1px solid rgba(255,255,255,.15);box-shadow:var(--oa-rim),0 2px 5px rgba(23,14,85,.12);
}
#airmx-weekly #oa-power:active {background-color:rgba(26,20,81,.42)}
#airmx-weekly svg {width:16px;height:16px}
#airmx-weekly .oa-card {background:var(--oa-glass);border:0;border-radius:23px;padding:16px var(--oa-inset)}
#airmx-weekly .oa-climate {display:grid;grid-template-columns:1fr 1fr;gap:12px;margin-top:12px}
#airmx-weekly .oa-climate p {font-size:13px;color:#b9b8cd}
#airmx-weekly .oa-climate b {font-size:19px}
#airmx-weekly .oa-mode {margin-top:12px}
#airmx-weekly .oa-segments {display:grid;grid-template-columns:repeat(3,minmax(0,1fr));gap:2px;margin:10px 0 13px;padding:3px;background:rgba(255,255,255,.05);border-radius:16px}
#airmx-weekly .oa-segments button {background:transparent;color:#c7c7cd}
#airmx-weekly .oa-segments button[aria-pressed="true"] {background:var(--oa-control);box-shadow:var(--oa-rim);color:white;font-weight:600}
#airmx-weekly .oa-range-label {display:flex;justify-content:space-between}
#airmx-weekly .oa-plans {margin-top:16px}
#airmx-weekly .oa-plans-head {margin-bottom:7px}
#airmx-weekly .oa-list {display:grid;gap:8px}
#airmx-weekly .oa-rule {display:flex;align-items:center;justify-content:space-between;gap:6px;padding:6px 13px 6px 9px}
#airmx-weekly .oa-rule .oa-edit {min-width:0;flex:1;display:grid;text-align:left;gap:1px;background:transparent;border-color:transparent;padding:5px 6px}
#airmx-weekly [data-kind] {font-size:13px;color:#bec6ff;font-weight:600}
#airmx-weekly .oa-rule time {font-size:34px;line-height:1.05;font-variant-numeric:tabular-nums;font-weight:650}
#airmx-weekly [data-repeat] {font-size:13px;color:#b9b8cd}
#airmx-weekly .oa-rule[data-enabled="false"] time {color:#a6a1b9}
#airmx-weekly .oa-switch {position:relative;display:grid;place-items:center;width:52px;height:44px;flex:none}
#airmx-weekly .oa-switch input {position:absolute;inset:0;margin:0;opacity:0;width:100%;height:100%}
#airmx-weekly .oa-switch span {display:block;width:43px;height:25px;border-radius:20px;background:#504962;pointer-events:none}
#airmx-weekly .oa-switch span::after {content:"";display:block;width:19px;height:19px;margin:3px;border-radius:50%;background:#f6f6ff}
#airmx-weekly .oa-switch input:checked + span {background:#7764d3}
#airmx-weekly .oa-switch input:checked + span::after {transform:translateX(18px)}
#airmx-weekly .oa-switch input:focus-visible + span,#airmx-weekly .oa-days input:focus-visible + span {outline:2px solid #b4abff;outline-offset:2px}
#airmx-weekly .oa-countdown {margin-top:10px}
#airmx-weekly .oa-countdown-readout {margin-top:6px}
#airmx-weekly #oa-countdown-label {display:block;color:#b9b8cd;font-size:13px}
#airmx-weekly #oa-countdown-clock {display:block;font-size:34px;line-height:1.15;font-weight:650;font-variant-numeric:tabular-nums;color:#f4f4f8}
#airmx-weekly .oa-select {position:relative;display:inline-flex;flex:none}
#airmx-weekly .oa-select select {
  appearance:none;min-height:44px;padding:4px 34px 4px 12px;
  border:0;border-radius:12px;color:#fff;background:#2a2a2e;
}
#airmx-weekly .oa-select::after {
  content:"";pointer-events:none;position:absolute;right:14px;top:50%;
  width:6px;height:6px;border:solid currentColor;border-width:0 1.5px 1.5px 0;
  transform:translateY(-72%) rotate(45deg);
}
#airmx-weekly .oa-select:has(select:disabled)::after {opacity:.45}
#airmx-weekly #oa-error,#airmx-weekly #oa-feedback {color:#ffc1ce;font-size:13px;margin:6px 0}
#airmx-weekly .oa-wordmark {display:block;margin:0 0 5px;color:#fff;font-size:13px;font-weight:650;letter-spacing:.08em}
#airmx-weekly .oa-climate p {display:flex;align-items:center;gap:6px;font-size:14px;font-weight:650}
#airmx-weekly .oa-temp p {color:#c7f675}
#airmx-weekly .oa-water p {color:#91aaff}
#airmx-weekly .oa-climate b {display:block;margin-top:4px;font-size:25px;line-height:1.15;font-weight:600;font-variant-numeric:tabular-nums}
#airmx-weekly .oa-icon {position:relative;display:inline-block;width:16px;height:16px;flex:none;box-sizing:border-box}
#airmx-weekly .oa-icon-power::before {content:"";position:absolute;inset:2px 1px 0;border:2px solid currentColor;border-top-color:transparent;border-radius:50%}
#airmx-weekly .oa-icon-power::after {content:"";position:absolute;width:2px;height:8px;top:0;left:7px;border-radius:2px;background:currentColor}
#airmx-weekly .oa-icon-temp::before {content:"";position:absolute;top:0;left:6px;width:4px;height:11px;box-sizing:border-box;border:1.5px solid currentColor;border-radius:4px}
#airmx-weekly .oa-icon-temp::after {content:"";position:absolute;width:7px;height:7px;bottom:0;left:4.5px;border-radius:50%;background:currentColor}
#airmx-weekly .oa-icon-water::before {content:"";position:absolute;width:11px;height:11px;top:3px;left:2.5px;background:currentColor;border-radius:1px 65% 65%;transform:rotate(45deg)}
#airmx-weekly .oa-levels {display:grid;grid-template-columns:repeat(5,minmax(0,1fr));gap:4px;margin-top:6px}
#airmx-weekly .oa-levels button {padding:3px 1px;color:#d6d6dc;background:rgba(255,255,255,.055)}
#airmx-weekly .oa-levels button[aria-pressed="true"] {background:rgba(135,150,255,.21);color:#c2cbff;box-shadow:inset 0 1px rgba(191,200,255,.16);font-weight:650}
#airmx-weekly #oa-add,#airmx-weekly .oa-editor-header button {
  border-radius:50%;width:44px;height:44px;display:grid;place-items:center;padding:0;flex:none;
  color:#fff;background:linear-gradient(150deg,#39393c,#2b2b2d);
  box-shadow:inset 0 1px 1px #ffffff2d,inset 0 -1px 1px #ffffff12,0 1px 3px #0003;
}
#airmx-weekly .oa-cross {position:relative;width:20px;height:20px}
#airmx-weekly .oa-cross::before,#airmx-weekly .oa-cross::after {
  content:"";position:absolute;left:0;top:9px;width:20px;height:2px;border-radius:2px;background:currentColor;
}
#airmx-weekly .oa-cross::after {transform:rotate(90deg)}
#airmx-weekly #oa-cancel .oa-cross {transform:rotate(45deg)}
#airmx-weekly .oa-editor-header .oa-save {background:#ee9a49}
#airmx-weekly .oa-tick {width:9px;height:18px;border:solid currentColor;border-width:0 2px 2px 0;transform:translateY(-2px) rotate(38deg)}
#airmx-weekly #oa-dialog {
  box-sizing:border-box;width:min(380px,calc(100% - 32px));max-height:calc(100% - 32px);
  margin:auto;padding:0;overflow:auto;overscroll-behavior:contain;
  border:1px solid rgba(255,255,255,.12);border-radius:26px;
  color:inherit;background:#1c1c1e;box-shadow:0 18px 55px rgba(0,0,0,.48);
}
#airmx-weekly #oa-dialog::backdrop {
  background:rgba(0,0,0,.55);-webkit-backdrop-filter:blur(2px);backdrop-filter:blur(2px);
}
body:has(#airmx-weekly #oa-dialog[open]) {overflow:hidden}
#airmx-weekly .oa-editor {
  position:relative;box-sizing:border-box;padding:18px clamp(14px,4vw,20px) 22px;
  color:#f5f5f7;
}
#airmx-weekly .oa-editor-header {display:grid;grid-template-columns:44px 1fr 44px;align-items:center;text-align:center;gap:5px}
#airmx-weekly .oa-editor-header h4 {font-size:17px;font-weight:600}
#airmx-weekly .oa-wheels {
  --step:32px;position:relative;display:flex;justify-content:center;height:180px;
  margin:20px 0 26px;isolation:isolate;
}
#airmx-weekly .oa-wheels::before {content:"";position:absolute;z-index:-1;inset:calc(50% - 16px) 0;border-radius:12px;background:#2d2d30}
#airmx-weekly .oa-wheels [role=spinbutton] {
  width:clamp(46px,15%,62px);height:100%;overflow-y:auto;overscroll-behavior:contain;scroll-snap-type:y mandatory;
  scrollbar-width:none;touch-action:pan-y;mask-image:linear-gradient(transparent,#000 24%,#000 76%,transparent);
  font-size:23px;line-height:var(--step);font-weight:400;font-variant-numeric:tabular-nums;text-align:center;
}
#airmx-weekly .oa-wheels [role=spinbutton]::-webkit-scrollbar {display:none}
#airmx-weekly .oa-wheels [role=spinbutton]::before,#airmx-weekly .oa-wheels [role=spinbutton]::after {content:"";display:block;height:calc(50% - 16px)}
#airmx-weekly .oa-wheels [role=spinbutton]:focus-visible {outline:2px solid #ffbb72;outline-offset:-2px;border-radius:9px}
#airmx-weekly .oa-wheel-row {height:var(--step);display:block;scroll-snap-align:center;user-select:none}
#airmx-weekly .oa-wheel-row span {display:block}
#airmx-weekly .oa-settings {background:#2c2c2e;border-radius:18px;padding:0 16px;margin-top:16px}
#airmx-weekly button.oa-setting {
  position:relative;display:flex;align-items:center;justify-content:space-between;gap:10px;width:100%;min-height:52px;
  background:transparent;padding:0;border:0;border-radius:0;text-align:left;font-size:16px;font-weight:400;
}
#airmx-weekly .oa-setting + .oa-setting {border-top:1px solid #ffffff17}
#airmx-weekly .oa-choice {display:flex;align-items:center;gap:9px;color:#c4c4ca}
#airmx-weekly .oa-choice::after {
  content:"";display:block;width:8px;height:11px;flex:none;
  background:currentColor;clip-path:polygon(0 30%,50% 0,100% 30%,87% 41%,50% 18%,13% 41%,0 30%,0 70%,13% 59%,50% 82%,87% 59%,100% 70%,50% 100%,0 70%);
}
#airmx-weekly .oa-menu {
  position:absolute;z-index:3;right:24px;width:min(205px,75%);box-sizing:border-box;padding:6px 0;border-radius:21px;
  color:#fff;background:rgba(62,62,65,.95);-webkit-backdrop-filter:blur(18px);backdrop-filter:blur(18px);
  border:1px solid #ffffff1c;box-shadow:0 10px 30px #0005,inset 0 1px 1px #ffffff16;
}
#airmx-weekly .oa-menu button {position:relative;display:block;width:100%;min-height:44px;padding:8px 14px 8px 41px;border-radius:0;background:transparent;text-align:left;font-size:16px}
#airmx-weekly .oa-menu button[aria-pressed=true]::before,#airmx-weekly #oa-days input:checked + span::after {
  content:"";position:absolute;left:21px;top:50%;width:5px;height:11px;border:solid currentColor;border-width:0 1.8px 1.8px 0;transform:translateY(-62%) rotate(38deg);
}
#airmx-weekly .oa-menu button:hover {background:#ffffff0b}
#airmx-weekly #oa-days {padding:0;margin:0;border:0;min-width:0}
#airmx-weekly #oa-days legend {position:absolute;clip-path:inset(100%);width:1px;height:1px;overflow:hidden}
#airmx-weekly #oa-days label {position:relative;display:block}
#airmx-weekly #oa-days input {position:absolute;inset:0;width:100%;height:100%;margin:0;opacity:0}
#airmx-weekly #oa-days span {display:flex;align-items:center;min-height:44px;border-top:1px solid #ffffff15}
#airmx-weekly #oa-days input:checked + span::after {right:5px;left:auto;color:#ffae58}
#airmx-weekly #oa-days input:focus-visible + span {outline:2px solid #ffbb72}
#airmx-weekly #oa-remove {width:100%;min-height:50px;margin-top:24px;border-radius:17px;background:#2c2c2e;color:#ff6962;font-size:16px}
#airmx-weekly .oa-list {gap:0}
#airmx-weekly .oa-rule {border-bottom:1px solid rgba(255,255,255,.13);padding:7px 2px 7px 0}
#airmx-weekly .oa-rule time {font-size:40px;letter-spacing:-.035em;font-weight:500;margin-bottom:3px}
#airmx-weekly #oa-strip {display:flex;align-items:center;gap:4px;margin:8px -8px 0 0}
#airmx-weekly #oa-strip:not([hidden]) + .oa-hero {margin-top:6px}
#airmx-weekly #oa-devices {display:flex;align-items:center;flex:1;min-width:0;gap:clamp(11px,calc(8vw - 15px),20px);overflow-x:auto;scrollbar-width:none;overscroll-behavior-x:contain}
#airmx-weekly #oa-devices::-webkit-scrollbar {display:none}
#airmx-weekly #oa-devices a,#airmx-weekly #oa-manage,#airmx-weekly #oa-single-manage {display:flex;align-items:center;flex:none;min-height:44px;text-decoration:none;white-space:nowrap;color:#fff}
#airmx-weekly #oa-devices a {font-size:clamp(13px,3.85vw,16px);font-weight:500;color:rgba(255,255,255,.5)}
#airmx-weekly #oa-devices [aria-current=page] {color:#fff}
#airmx-weekly #oa-devices a:focus-visible {outline:2px solid #b4abff;outline-offset:-2px}
#airmx-weekly #oa-manage {width:44px;justify-content:center}
#airmx-weekly #oa-manage svg {width:22px;height:22px}
#airmx-weekly #oa-single-manage {justify-content:space-between}
#airmx-weekly #oa-single-manage span {color:#aaaab5;font-size:23px}
#airmx-weekly .oa-manage-head {display:grid;grid-template-columns:1fr auto 1fr;align-items:center}
#airmx-weekly #oa-manager button {background:none;padding:0;min-width:44px;display:grid;place-items:center}
#airmx-weekly #oa-return {justify-self:start;margin-left:-11px}
#airmx-weekly #oa-return svg {width:23px;height:23px}
#airmx-weekly #oa-layout-save {justify-self:end;margin-right:-5px;font-size:16px;font-weight:600;color:#aab7ff}
#airmx-weekly #oa-layout-hint,#airmx-weekly #oa-layout-help {margin:22px 0 10px 4px;color:#b9b9c5;font-size:14px}
#airmx-weekly #oa-layout-help {font-size:13px;margin-top:12px;color:#9797a4}
#airmx-weekly #oa-arrange {border-radius:22px;padding:0 var(--oa-inset);background:var(--oa-glass)}
#airmx-weekly .oa-device-row {display:flex;align-items:center;padding:14px 0;gap:8px}
#airmx-weekly .oa-device-row + .oa-device-row {border-top:1px solid #ffffff16}
#airmx-weekly .oa-device-row label {flex:1;min-width:0}
#airmx-weekly .oa-device-row input {appearance:none;background:none;border:0;outline:0;display:block;width:100%;padding:0;font-size:17px;font-weight:500;color:#fff;caret-color:#aab7ff}
#airmx-weekly .oa-device-row input::placeholder {color:#fff;opacity:1}
#airmx-weekly .oa-device-row input:focus::placeholder {opacity:.4}
#airmx-weekly .oa-device-row small {display:block;font-size:12px;margin-top:3px;color:#a1a1ae}
#airmx-weekly .oa-device-row:focus-within small {color:#acb9ff}
#airmx-weekly .oa-move {display:flex;margin-right:-10px;color:#dedee8}
#airmx-weekly .oa-move button:disabled {opacity:.18}
#airmx-weekly .oa-move button:active:not(:disabled) {color:#aab7ff}
#airmx-weekly .oa-move svg {width:19px;height:19px;fill:none;stroke:currentColor;stroke-width:2;stroke-linecap:round;stroke-linejoin:round}
#airmx-weekly #oa-layout-error {color:#ff9587;margin:12px 4px 0}
#airmx-weekly #oa-pro-info {margin-top:12px;font-size:14px}
#airmx-weekly .oa-filters {display:grid;grid-template-columns:repeat(3,1fr);color:#bcbcdc;gap:6px;margin:12px 0}
#airmx-weekly .oa-filters b {display:block;font-size:21px;color:#fff}
#airmx-weekly .oa-note {color:#bebecd;font-size:13px;margin:10px 0}
#airmx-weekly #oa-file {max-width:100%;padding:10px 0}
#airmx-weekly #oa-version {color:#aaaab8;font-size:13px;margin-left:5px}
#airmx-weekly .is-pro .oa-segments {grid-template-columns:repeat(4,minmax(0,1fr))}
#airmx-weekly .is-pro .oa-segments button {padding:4px}
#airmx-weekly .is-pro .oa-icon-water {display:none}
#airmx-weekly .is-pro .oa-hero {background:linear-gradient(112deg,#3497ad,#366dc6 55%,#3448ab)}
#airmx-weekly .oa-header div {min-width:0}
#airmx-weekly #oa-model {overflow-wrap:anywhere}
@media(max-width:370px){#airmx-weekly .oa-hero strong {font-size:41px} #airmx-weekly .oa-edit-line input {width:40%} #airmx-weekly .oa-climate b {font-size:21px}}
</style>
<script>
(() => {
  const root = document.getElementById('airmx-weekly');
  const find = selector => root.querySelector(selector);
  const rulesView = find('#oa-list');
  const dialog = find('#oa-dialog');
  const editor = find('#oa-editor');
  const add = find('#oa-add');
  const remove = find('#oa-remove');
  const repeat = find('#oa-repeat');
  const action = find('#oa-action');
  const startMode = find('#oa-start-mode');
  const startValue = find('#oa-start-value');
  const fans = [...root.querySelectorAll('[data-fan]')];
  const fanLevels = fans.map(button => Number(button.dataset.fan));
  const selectedUnit = new URLSearchParams(location.search).get('unit') ?? '1';
  const modes = {manual:0,auto:1,sleep:2,turbo:3};
  let pro = false, upgrading = false, inventoryKey = '';
  const modeNames = ['manual','auto','sleep','turbo'];
  const startModes = {previous:'沿用当前',auto:'智能',sleep:'静音',manual:'手动'};
  const repeatChoices = {'0123456':'每天','01234':'周一至周五','56':'周末',custom:'自定义'};
  const actionChoices = {on:'开机',off:'关机'};
  const menu = find('#oa-menu');
  let menuOwner = null;
  function optionsFor(button){
    if (button === repeat) return repeatChoices;
    if (button === action) return actionChoices;
    if (button === startMode) return startModes;
    const auto = startMode.value === 'auto';
    if (auto) return {keep:'沿用当前',40:'40%',45:'45%',50:'50%',55:'55%',60:'60%'};
    const levels = Object.fromEntries(fanLevels.map((value,index) => [value,(index+1)+' 档']));
    if (button.value && !Object.hasOwn(levels,button.value)) levels[button.value] = button.value+'%';
    return levels;
  }
  function refreshSettings(){
    startMode.hidden = action.value === 'off';
    startValue.hidden = startMode.hidden || (pro && startMode.value==='auto') || !['auto','manual'].includes(startMode.value);
    find('#oa-start-value-label').textContent = startMode.value === 'auto' ? '目标湿度' : '风速档位';
    find('#oa-days').hidden = repeat.value !== 'custom';
    for (const button of [repeat,action,startMode,startValue]){
      if (!button.hidden) button.lastElementChild.textContent = optionsFor(button)[button.value];
    }
  }
  function closeMenu(restore = false){
    if (!menuOwner) return;
    menuOwner.setAttribute('aria-expanded','false');
    menu.hidden = true;
    if (restore) menuOwner.focus({preventScroll:true});
    menuOwner = null;
  }
  function openMenu(owner){
    if (menuOwner === owner) {closeMenu(true);return;}
    closeMenu();
    menuOwner = owner;
    owner.setAttribute('aria-expanded','true');
    menu.setAttribute('aria-label',owner.firstElementChild.textContent);
    const options = optionsFor(owner);
    const entries = owner === repeat ? ['0123456','01234','56','custom'] :
      owner === startValue && startMode.value === 'auto' ? ['keep','40','45','50','55','60'] : Object.keys(options);
    menu.replaceChildren(...entries.map(value => {
      const option = document.createElement('button');
      option.type = 'button';
      option.textContent = options[value];
      option.setAttribute('aria-pressed',String(owner.value === value));
      option.addEventListener('click',() => {
        if (owner === startMode && owner.value !== value) startValue.value = value === 'auto' ? 'keep' : '40';
        if (owner === repeat && value !== 'custom') days.forEach(day => {day.checked = value.includes(day.value);});
        owner.value = value;
        refreshSettings();
        tell(error,'');
        closeMenu(true);
      });
      return option;
    }));
    menu.hidden = false;
    const top = owner.getBoundingClientRect().top - editor.getBoundingClientRect().top;
    const bottom = Math.min(editor.clientHeight,dialog.scrollTop+dialog.clientHeight);
    menu.style.top = Math.max(dialog.scrollTop+6,Math.min(top+4,bottom-menu.offsetHeight-8))+'px';
    menu.querySelector('[aria-pressed=true]')?.focus({preventScroll:true});
  }
  for (const button of [repeat,action,startMode,startValue]){
    button.setAttribute('aria-expanded','false');
    button.setAttribute('aria-controls','oa-menu');
    button.addEventListener('click',() => openMenu(button));
  }
  document.addEventListener('pointerdown',event => {
    if (menuOwner && !menu.contains(event.target) && !menuOwner.contains(event.target)) closeMenu();
  });
  editor.addEventListener('keydown',event => {
    if (event.key === 'Escape' && menuOwner) {
      event.preventDefault();
      closeMenu(true);
    }
    if (menu.contains(event.target) && ['ArrowDown','ArrowUp'].includes(event.key)){
      event.preventDefault();
      const buttons = Array.from(menu.children);
      const step = event.key === 'ArrowDown' ? 1 : -1;
      buttons[(buttons.indexOf(event.target)+step+buttons.length)%buttons.length].focus();
    }
  });

  function createWheel(element,labels,first,loop,onChange){
    const count = labels.length;
    const rows = Array.from({length:count*(loop?3:1)},(_,i) => {
      const row = document.createElement('div');
      row.className = 'oa-wheel-row';
      row.setAttribute('aria-hidden','true');
      const text = document.createElement('span');
      text.textContent = labels[i%count];
      row.append(text);
      element.append(row);
      return row;
    });
    const step = parseFloat(getComputedStyle(find('.oa-wheels')).getPropertyValue('--step'));
    const index = () => Math.max(0,Math.min(rows.length-1,Math.round(element.scrollTop/step)));
    let previousValue;
    function paint(notify = true){
      if (!dialog.open) return;
      const current = index();
      const value = first+current%count;
      element.setAttribute('aria-valuenow',String(value));
      element.setAttribute('aria-valuetext',String(labels[current%count]));
      for (let i=Math.max(0,current-4);i<=Math.min(rows.length-1,current+4);i++){
        const distance = Math.min(3,Math.abs(element.scrollTop/step-i));
        rows[i].style.opacity = String(1/(1+1.45*distance));
        rows[i].firstChild.style.transform = 'scaleY('+(1-0.10*distance*distance)+')';
      }
      if (previousValue !== value){
        previousValue = value;
        if (notify) onChange?.(value);
      }
    }
    function moveTo(i,notify = true){
      const limited = Math.max(0,Math.min(rows.length-1,i));
      element.scrollTop = limited*step;
      paint(notify);
    }
    element.setAttribute('aria-valuemin',String(first));
    element.setAttribute('aria-valuemax',String(first+count-1));
    element.addEventListener('scroll',() => paint(),{passive:true});
    element.addEventListener('scrollend',() => {
      if (!dialog.open || !loop) return;
      const i = index();
      if (i<count || i>=2*count) moveTo(count+i%count);
    });
    element.addEventListener('click',event => {
      const row = event.target.closest('.oa-wheel-row');
      if (row) moveTo(rows.indexOf(row));
    });
    element.addEventListener('keydown',event => {
      const i = index();
      const targets = {ArrowDown:i+1,ArrowUp:i-1,Home:loop?count:0,End:(loop?2:1)*count-1};
      if (Object.hasOwn(targets,event.key)) {event.preventDefault();moveTo(targets[event.key]);}
    });
    return {set(value){moveTo((loop?count:0)+value-first,false);},get(){return first+index()%count;}};
  }
  const pad = value => String(value).padStart(2,'0');
  const periods = ['凌晨','早上','上午','中午','下午','晚上'];
  const starts = [0,5,9,12,14,18];
  const periodOf = hour => starts.filter(start => start <= hour).length-1;
  const periodWheel = createWheel(find('#oa-period'),periods,0,false,period => {
    const hour = hourWheel.get();
    if (periodOf(hour) === period) return;
    const equivalent = (hour+12)%24;
    hourWheel.set(periodOf(equivalent) === period ? equivalent : starts[period]);
  });
  const hourWheel = createWheel(find('#oa-hour'),Array.from({length:24},(_,i)=>i%12 || 12),0,true,hour => {
    periodWheel.set(periodOf(hour));
  });
  const minuteWheel = createWheel(find('#oa-minute'),Array.from({length:60},(_,i)=>pad(i)),0,true);
  function setTime(value){
    const [h,m] = value.split(':').map(Number);
    periodWheel.set(periodOf(h));
    hourWheel.set(h);
    minuteWheel.set(m);
  }
  function readTime(){
    return pad(hourWheel.get())+':'+pad(minuteWheel.get());
  }
  const error = find('#oa-error');
  const feedback = find('#oa-feedback');
  const dayNames = ['一','二','三','四','五','六','日'];
  const days = dayNames.map((name,i) => {
    const label = document.createElement('label');
    const check = document.createElement('input');
    check.type = 'checkbox';
    check.value = String(i);
    const text = document.createElement('span');
    text.textContent = '周'+name;
    label.append(check,text);
    find('#oa-days').append(label);
    return check;
  });
  let rules = [], nextId = 1, loaded = false, saving = false;
  let editing = null;
  let opener = null;

  const actionLabel = rule => rule.action === 'on' ? '开机' : '关机';
  function dayLabel(selected){
    const code = selected.join('');
    if (code === '0123456') return '每天';
    if (code === '01234') return '周一至周五';
    if (code === '56') return '周六、周日';
    return selected.map(day => '周'+dayNames[day]).join('、');
  }
  function tell(element,message){
    element.textContent = message;
    element.hidden = !message;
  }
  async function api(path,body){
    const options = {cache:'no-store'};
    if (body !== undefined){
      options.method = 'POST';
      options.headers = {'X-OpenAIRMX':'1','Content-Type':'text/plain'};
      options.body = body;
    }
    const suffix = ['time','home','layout'].includes(path) ? '' : '?unit='+encodeURIComponent(selectedUnit);
    const response = await fetch('/api/'+path+suffix,options);
    if (!response.ok){
      const message = await response.text();
      throw new Error(message && message.length<90 ? message : '操作未完成，请稍后重试');
    }
    return response.json();
  }
  async function persist(updated){
    if (saving) return false;
    const wire = updated.map(rule => {
      const entry = {
        minute: Number(rule.time.slice(0,2))*60 + Number(rule.time.slice(3)),
        days: rule.days.reduce((mask,day) => mask | (1<<day),0),
        on: rule.action === 'on', enabled:rule.enabled
      };
      if (entry.on && Object.hasOwn(modes,rule.startMode)) {
        entry.mode = modes[rule.startMode];
        if (Number.isInteger(rule.startValue)) entry.value = rule.startValue;
      }
      return entry;
    });
    saving = true;
    try {
      await api('weekly',JSON.stringify(wire));
      rules = updated;
      render();
      return true;
    } catch (e) {tell(dialog.open ? error : feedback,e.message);return false;}
    finally {saving = false;}
  }
  async function loadRules(){
    if (loaded) return;
    const wire = await api('weekly');
    rules = wire.map(rule => ({
      id:nextId++,
      time: String(Math.floor(rule.minute/60)).padStart(2,'0')+':'+String(rule.minute%60).padStart(2,'0'),
      days:dayNames.map((_,day)=>day).filter(day=>rule.days & (1<<day)),
      action:rule.on?'on':'off', enabled:rule.enabled,
      startMode:modeNames[rule.mode] ?? 'previous', startValue:rule.value
    }));
    loaded = true;
    add.disabled = false;
    render();
  }
  function conflicts(candidate){
    return candidate.enabled && rules.some(rule => rule.id !== candidate.id && rule.enabled &&
      rule.time === candidate.time && rule.days.some(day => candidate.days.includes(day)) &&
      (rule.action !== candidate.action || (rule.startMode ?? 'previous') !== (candidate.startMode ?? 'previous') ||
       rule.startValue !== candidate.startValue));
  }
  const conflictMessage = '同一天的这个时间已有不同设置，请错开时间。';

  function render(){
    rulesView.replaceChildren();
    const sorted = [...rules].sort((a,b) => a.time.localeCompare(b.time) || a.id - b.id);
    for (const rule of sorted){
      const item = find('#oa-rule-template').content.firstElementChild.cloneNode(true);
      item.dataset.enabled = String(rule.enabled);
      const edit = item.querySelector('[data-edit]');
      edit.dataset.id = rule.id;
      const mode = rule.startMode ?? 'previous';
      const gear = fanLevels.indexOf(rule.startValue);
      const detail = Number.isInteger(rule.startValue) ?
        (mode === 'manual' && gear >= 0 ? ' '+(gear+1)+'档' : ' '+rule.startValue+'%') : '';
      item.querySelector('[data-kind]').textContent = '定时'+actionLabel(rule) +
        (rule.action === 'on' && mode !== 'previous' ? ' · '+startModes[mode]+detail : '');
      const displayTime = item.querySelector('time');
      displayTime.dateTime = rule.time;
      displayTime.textContent = rule.time;
      item.querySelector('[data-repeat]').textContent = dayLabel(rule.days);
      edit.addEventListener('click',() => showEditor(rule,edit));
      const toggle = item.querySelector('input');
      toggle.checked = rule.enabled;
      toggle.setAttribute('aria-label',rule.time+' 定时'+actionLabel(rule));
      toggle.addEventListener('change',async () => {
        if (conflicts({...rule,enabled:toggle.checked})){
          toggle.checked = false;
          tell(feedback,conflictMessage);
          return;
        }
        tell(feedback,'');
        if (!await persist(rules.map(entry => entry.id === rule.id ? {...entry,enabled:toggle.checked} : entry))){
          toggle.checked = rule.enabled;
        }
      });
      rulesView.append(item);
    }
    if (!sorted.length){
      const empty = document.createElement('p');
      empty.className = 'oa-muted';
      empty.textContent = '还没有定时';
      rulesView.append(empty);
    }
  }
  function showEditor(rule,trigger){
    if (saving) return;
    editing = rule?.id ?? null;
    opener = trigger;
    action.value = rule?.action ?? 'on';
    startMode.value = rule?.startMode ?? 'previous';
    startValue.value = String(rule?.startValue ?? (startMode.value === 'auto' ? 'keep' : 40));
    const selected = rule?.days ?? [0,1,2,3,4,5,6];
    const pattern = selected.join('');
    repeat.value = Object.hasOwn(repeatChoices,pattern) ? pattern : 'custom';
    days.forEach(day => {day.checked = selected.includes(Number(day.value));});
    refreshSettings();
    find('#oa-editor-title').textContent = rule ? '编辑定时' : '新增定时';
    remove.hidden = !rule;
    tell(error,'');
    tell(feedback,'');
    dialog.showModal();
    dialog.scrollTop = 0;
    setTime(rule?.time ?? '07:00');
    find('#oa-cancel').focus({preventScroll:true});
  }
  function closeEditor(savedId){
    if (saving) return;
    closeMenu();
    dialog.close();
    const savedButton = savedId != null ? rulesView.querySelector('[data-id="'+savedId+'"]') : null;
    (savedButton ?? (opener?.isConnected ? opener : add)).focus({preventScroll:true});
    editing = null;
  }
  dialog.addEventListener('cancel',event => {
    event.preventDefault();
    if (menuOwner) closeMenu(true); else closeEditor();
  });

  add.addEventListener('click',() => showEditor(null,add));
  find('#oa-cancel').addEventListener('click',() => closeEditor());
  remove.addEventListener('click',async () => {
    if (await persist(rules.filter(rule => rule.id !== editing))) closeEditor();
  });
  editor.addEventListener('change',() => tell(error,''));
  editor.addEventListener('submit',async event => {
    event.preventDefault();
    const selected = days.filter(day => day.checked).map(day => Number(day.value));
    if (!selected.length){tell(error,'至少选择一天。');days[0].focus();return;}
    const previous = rules.find(rule => rule.id === editing);
    const rule = {id:editing ?? nextId,time:readTime(),action:action.value,days:selected,enabled:previous?.enabled ?? true};
    if (rule.action === 'on') {
      rule.startMode = startMode.value;
      if (rule.startMode === 'manual' || (!pro && rule.startMode === 'auto' && startValue.value !== 'keep')) {
        rule.startValue = Number(startValue.value);
      }
    }
    if (conflicts(rule)){tell(error,conflictMessage);return;}
    const updated = previous ? rules.map(item => item.id === rule.id ? rule : item) : [...rules,rule];
    if (await persist(updated)) {
      if (!previous) nextId++;
      closeEditor(rule.id);
    }
  });

  const power = find('#oa-power');
  const countdown = find('#oa-countdown');
  const clock = find('#oa-countdown-clock');
  const clockLabel = find('#oa-countdown-label');
  const message = find('#oa-device-message');
  const waterPicker = find('#oa-water-type');
  const settings = root.querySelector('details');
  const homeForm = find('#oa-home-form');
  homeForm.hidden = location.hostname !== '192.168.4.1';
  const targets = [...root.querySelectorAll('[data-target]')];
  const modeButtons = [...root.querySelectorAll('[data-mode]')];
  const lock = find('#oa-lock');
  const anion = find('#oa-anion');
  let state = null, sending = false, polling = false, lastError = '';
  let settingsPrompted = false, countdownEnd = 0, selectedDuration = '';
  let countdownChanged = false;
  let homeSubmitting = false;
  const homeMessages = {
    unconfigured: '还未配置家庭 Wi-Fi',
    connecting: '正在连接家庭 Wi-Fi，请等待约 25 秒',
    connected: '已连上。记下地址，切回家庭 Wi-Fi 后打开',
    conflict: '家庭网络与控制器热点的地址冲突',
    not_found: '未找到这个网络。检查 Wi-Fi 名称及 2.4 GHz 是否开启',
    rejected: '家庭 Wi-Fi 拒绝连接。检查密码和路由器设置',
    timeout: '未能连上家庭 Wi-Fi。检查网络名称、2.4 GHz 和密码'
  };

  function renderClock(){
    if (!state || (!countdownEnd && state.countdown === null)){
      clock.textContent = state?.countdownResult ? '00:00:00' : '--:--:--';
      return;
    }
    const remaining = Math.max(0,Math.ceil((countdownEnd-performance.now())/1000));
    clock.textContent = [Math.floor(remaining/3600),Math.floor(remaining/60)%60,remaining%60]
      .map(part=>String(part).padStart(2,'0')).join(':');
  }

  function controlState(){
    const ready = Boolean(state?.canControl && !state.pending && !sending);
    const recovery = Boolean(state?.canRecover && !state.pending && !sending);
    power.disabled = !(ready || recovery);
    modeButtons.forEach(button=>button.disabled=!(ready || recovery));
    find('#oa-denoise').disabled = !ready || !pro;
    lock.disabled = !ready;
    anion.disabled = !ready;
    targets.forEach(button => {button.disabled = !ready || !state.canSetTarget;});
    fans.forEach(button => {button.disabled = !ready;});
    countdown.disabled = sending || (!(ready && state.power) && state?.countdown == null) || state?.countdownResult === 'waiting';
  }

  async function operate(path,body){
    if (sending || upgrading) return false;
    sending = true;
    lastError = '';
    controlState();
    try {await api(path,body);return true;}
    catch(e){lastError = e.message;return false;}
    finally {sending = false;await refresh();}
  }
  function showLevel(buttons,kind,value){
    for (const button of buttons) button.setAttribute('aria-pressed',String(Number(button.dataset[kind]) === value));
    find('#oa-'+kind+'-current').textContent = value == null ? '' : '当前 '+value+'%';
  }

  const manager = find('#oa-manager'), dashboard = find('#oa-dashboard');
  const rows = find('#oa-arrange'), layoutForm = find('#oa-layout');
  const layoutSave = find('#oa-layout-save'), layoutError = find('#oa-layout-error');
  const openLayout = location.hash === '#devices';
  let layoutBusy = false;
  function defaultName(d,devices){
    const number = devices.filter(peer=>peer.model===d.model && peer.unit<=d.unit).length;
    return (d.model==='AirPro' ? '新风机 ' : '加湿器 ')+number;
  }
  function revealTab(){
    const list = find('#oa-devices'), active = list.querySelector('[aria-current]');
    if (!active || !list.clientWidth) return;
    const item = active.getBoundingClientRect(), bar = list.getBoundingClientRect();
    if (item.left<bar.left) list.scrollLeft += item.left-bar.left;
    else if (item.right>bar.right) list.scrollLeft += item.right-bar.right;
  }
  window.addEventListener('resize',revealTab);
  function updateMoves(){
    for (const row of rows.children) {
      row.querySelector('[data-up]').disabled = !row.previousElementSibling;
      row.querySelector('[data-down]').disabled = !row.nextElementSibling;
    }
  }
  rows.addEventListener('click',e=>{
    const button = e.target.closest('button');
    if (!button || layoutBusy) return;
    const row = button.closest('.oa-device-row');
    if (button.hasAttribute('data-up')) row.previousElementSibling?.before(row);
    else row.nextElementSibling?.after(row);
    updateMoves();
    if (!button.disabled) button.focus({preventScroll:true});
    row.scrollIntoView({block:'nearest'});
  });
  function showRoute(){
    const managing = location.hash==='#devices';
    if (managing) {
      const devices = state?.devices;
      if (!devices?.length || !manager.hidden) return;
      const multi = devices.length>1;
      find('#oa-manager-title').textContent = multi ? '管理设备' : '修改设备名称';
      find('#oa-layout-hint').textContent = multi ? '点按名称修改，用右侧箭头调整顺序。' : '点按下方名称修改。';
      tell(layoutError,'');
      rows.replaceChildren(...devices.map(d=>{
        const row = find('#oa-device-row').content.firstElementChild.cloneNode(true);
        const input = row.querySelector('input'), name = defaultName(d,devices);
        row.dataset.unit = d.unit;
        input.setAttribute('aria-label',name+'的名称');
        input.value = d.name || '';
        input.placeholder = name;
        row.querySelector('small').textContent = d.model+' · '+name.split(' ')[1];
        row.querySelector('.oa-move').hidden = !multi;
        row.querySelector('[data-up]').setAttribute('aria-label','上移'+name);
        row.querySelector('[data-down]').setAttribute('aria-label','下移'+name);
        return row;
      }));
      updateMoves();
      dashboard.hidden = true;
      manager.hidden = false;
      document.title = find('#oa-manager-title').textContent+' · OpenAIRMX';
      window.scrollTo(0,0);
    } else if (!manager.hidden) {
      manager.hidden = true;
      dashboard.hidden = false;
      revealTab();
      refresh();
    }
  }
  function exitManager(){
    if (!openLayout && history.state?.fromDashboard) history.back();
    else {
      history.replaceState(null,'',location.pathname+location.search);
      showRoute();
    }
  }
  for (const link of root.querySelectorAll('a[href="#devices"]')) link.addEventListener('click',e=>{
    if (e.metaKey || e.ctrlKey || e.shiftKey) return;
    e.preventDefault();
    if (upgrading || layoutBusy || !state?.devices?.length) return;
    history.pushState({fromDashboard:true},'','#devices');
    showRoute();
  });
  window.addEventListener('hashchange',showRoute);
  find('#oa-return').addEventListener('click',exitManager);
  layoutForm.addEventListener('submit',async e=>{
    e.preventDefault();
    if (layoutBusy) return;
    const items = [...rows.children].map(row=>({
      unit:Number(row.dataset.unit), name:row.querySelector('input').value.trim()
    }));
    layoutBusy = layoutSave.disabled = true;
    layoutForm.inert = true;
    tell(layoutError,'');
    try {
      await api('layout',JSON.stringify(items));
      if (!manager.hidden) exitManager();
    } catch(err){tell(layoutError,err.message);}
    finally {layoutForm.inert = layoutBusy = layoutSave.disabled = false;}
  });

  function renderFleet(){
    const devices = state.devices ?? [];
    const current = devices.find(d => String(d.unit) === selectedUnit);
    const model = state.model ?? 'AirWater A3S';
    pro = model === 'AirPro';
    find('#oa-model').textContent = devices.length>1 ? model : current?.name || model;
    document.title = (current?.name || model)+' · OpenAIRMX';
    find('#oa-version').textContent = state.version ? 'v'+state.version : '';
    const key = JSON.stringify(devices.map(d=>[d.unit,d.model,d.name]));
    if (key!==inventoryKey) {
      inventoryKey = key;
      const list = find('#oa-devices');
      find('#oa-strip').hidden = devices.length<2;
      find('#oa-single-manage').hidden = devices.length!==1;
      list.replaceChildren(...(devices.length>1 ? devices : []).map(d => {
        const link = document.createElement('a');
        link.href = '?unit='+encodeURIComponent(d.unit);
        if (d===current) link.setAttribute('aria-current','page');
        link.textContent = d.name || defaultName(d,devices);
        return link;
      }));
      revealTab();
    }
    if (location.hash==='#devices' && manager.hidden) showRoute();
    find('.oa-phone').classList.toggle('is-pro',pro);
    find('#oa-reading').textContent = pro ? '当前风量' : '当前湿度';
    find('#oa-secondary').textContent = pro ? '转速' : '水位';
    find('[data-mode=turbo]').hidden = !pro;
    if (pro) startModes.turbo = '强力'; else delete startModes.turbo;
    find('#oa-pro-info').hidden = !pro;
    waterPicker.closest('.oa-edit-line').hidden = pro;
    lock.closest('.oa-edit-line').hidden = pro;
    if (!pro) return;
    const metric = (v,unit) => v == null ? '—' : v+unit;
    find('#oa-temp-label').textContent = '进风温度';
    find('#oa-current-value').textContent = metric(state.fan,'');
    find('#oa-current-unit').hidden = state.fan==null;
    find('#oa-source').textContent = 'AirPro 新风机';
    find('#oa-water').textContent = metric(state.rpm,' rpm');
    for (const field of ['carbon','hepa','g4']) find('#oa-'+field).textContent = metric(state[field],'%');
    find('#oa-heat').textContent = '电辅热 · '+(state.heat==null?'—':state.heat?'开':'关');
    find('#oa-denoise').textContent = '降噪 · '+(state.denoise==null?'—':state.denoise?'开':'关');
    tell(find('#oa-monitor'), [state.pm25!=null?'PM2.5 '+state.pm25:'',state.co2!=null?'CO₂ '+state.co2+' ppm':'',state.tvoc!=null?'TVOC '+state.tvoc+' ppb':''].filter(Boolean).join(' · '));
  }

  function display(){
    if (!homeSubmitting) find('#oa-home-state').textContent = homeMessages[state.homeStatus] || '正在读取连接结果';
    const homeLink = find('#oa-home-link');
    const address = state.homeIP && /^\d{1,3}(\.\d{1,3}){3}$/.test(state.homeIP) ? 'http://'+state.homeIP+'/' : '';
    homeLink.href = address;
    homeLink.textContent = address;
    find('#oa-home-address').hidden = homeSubmitting || !address;
    find('#oa-current-value').textContent = state.humidity == null ? '—' : Number(state.humidity).toFixed(1);
    find('#oa-current-unit').hidden = state.humidity == null;
    find('#oa-source').textContent = state.humidity == null ? '' : (state.externalHumidity ? '外置传感器' : '机内传感器');
    find('#oa-temperature').textContent = state.temperature == null ? '—' : Number(state.temperature).toFixed(1)+' °C';
    find('#oa-temp-label').textContent = state.externalTemperature ? '室温 · 外置' : '室温 · 机内';
    const water = state.water;
    find('#oa-water').textContent = water == null ? '—' : water === 0 ? '水位低' :
      water <= 100 ? water+'%' : '高水位';
    find('#oa-connection').textContent = state.online ? '设备在线' : state.paired ? '等待状态' : '未配对';
    power.lastElementChild.textContent = !state.online ? '电源' : state.power ? '关机' : '开机';
    renderFleet();
    const mode = modeNames[state.mode];
    modeButtons.forEach(button => button.setAttribute('aria-pressed',String(button.dataset.mode===mode)));
    root.querySelectorAll('[data-mode-panel]').forEach(panel => { panel.hidden = panel.dataset.modePanel !== mode || (pro && mode==='auto'); });
    showLevel(targets,'target',state.target);
    showLevel(fans,'fan',state.fan);
    lock.textContent = state.lock ? '童锁已开' : '童锁';
    anion.textContent = state.anion ? '负离子已开' : '负离子';
    if (!waterPicker.matches(':focus') && state.waterType && !waterPicker.value) waterPicker.value = String(state.waterType);
    if (!settingsPrompted && state.paired && state.refreshSupported && !state.waterType){settings.open = true;settingsPrompted = true;}
    tell(message,lastError || (!state.paired ? '等待设备接入控制器热点。' : !state.waterType && state.refreshSupported ? '选好水箱用水并保存，设备才会持续上报。' :
      state.pending ? '等待设备确认…' :
      state.mode === 4 ? '设备正在清洁，完成后再操作。' :
      state.mode === 5 && !state.canRecover ? '请检查水位和机身提示，等待设备恢复。' :
      state.mode === 5 ? '设备提示异常，请先检查水量和机身。确认正常后可尝试重新开机或切换模式。' :
      state.result === 'timeout' ? '未收到设备确认，请查看机身。' : state.needsCleaning ? '设备提醒清洁。' :
      !pro && mode === 'auto' && !state.canSetTarget && state.online ? '等待设备上报完整设置后可调整目标湿度。' : ''));
    const weekly = find('#oa-weekly-state');
    weekly.textContent = !state.clock ? '等待校时，暂不执行每周定时' :
      state.weeklyResult === 'waiting' ? '定时到点，等待设备就绪' :
      state.weeklyResult === 'missed' ? '上次定时未执行，设备当时不可用' :
      state.weeklyResult === 'failed' ? '上次定时未收到设备确认' : '按北京时间执行';

    if (state.countdown == null){
      countdownEnd = 0;
      if (!countdownChanged) selectedDuration = '';
    } else {
      countdownEnd = performance.now()+state.countdown*1000;
      if (!countdownChanged && state.countdownMinutes) selectedDuration = String(state.countdownMinutes);
    }
    if (!countdownChanged) countdown.value = selectedDuration;
    clockLabel.textContent = ({done:'倒计时结束，设备已关机',waiting:'已到时间，等待确认关机',failed:'倒计时结束，未确认关机'})[state.countdownResult] || '剩余时间';
    renderClock();
    controlState();
  }

  async function refresh(){
    if (polling || upgrading || !manager.hidden) return;
    polling = true;
    try {
      state = await api('state');
      if (state.unit!=null && String(state.unit)!==selectedUnit) throw new Error('设备编号不匹配');
      if (!state.clock && Date.now()>=1700000000000){
        await api('time',String(Math.floor(Date.now()/1000)));
        state = await api('state');
      }
      display();
      try {if(state.paired) await loadRules();} catch(e) {tell(feedback,'暂时无法读取定时规则');}
    } catch(e) {
      state = null; countdownEnd = 0;
      find('#oa-connection').textContent = '控制器不可达';
      if (!homeSubmitting) find('#oa-home-state').textContent = '暂时无法读取连接结果，请保持手机连接 miaoxin';
      tell(message,'暂时无法读取控制器状态');
      clock.textContent='--:--:--';
      controlState();
    } finally {polling = false;}
  }
  const adjust = (kind,value) => operate('adjust',JSON.stringify({kind,value}));
  power.addEventListener('click',() => {if(state)operate('power',state.power?'0':'1');});
  modeButtons.forEach(button=>button.addEventListener('click',()=>adjust('mode',modes[button.dataset.mode])));
  targets.forEach(button => button.addEventListener('click',() => adjust('target',Number(button.dataset.target))));
  fans.forEach(button => button.addEventListener('click',() => adjust('fan',Number(button.dataset.fan))));
  lock.addEventListener('click',()=>adjust('lock',state?.lock?0:1));
  anion.addEventListener('click',()=>adjust('anion',state?.anion?0:1));
  find('#oa-save-water').addEventListener('click',()=>{
    if(waterPicker.value) operate('reports',waterPicker.value);
    else tell(message,'请先选择水箱用水');
  });
  countdown.addEventListener('change',async () => {
    const selected = countdown.value;
    countdownChanged = true;
    if (await operate('countdown',selected || '0')) selectedDuration = selected;
    countdownChanged = false;
    countdown.value = selectedDuration;
  });

  async function submitHome(body){
    if (homeSubmitting) return false;
    homeSubmitting = true;
    const homeError = find('#oa-home-error');
    tell(homeError,'');
    find('#oa-home-address').hidden = true;
    find('#oa-home-state').textContent = body === 'clear' ? '正在断开家庭 Wi-Fi' : '正在提交，等待连接结果';
    const buttons = [...homeForm.querySelectorAll('button')];
    buttons.forEach(button=>button.disabled=true);
    try {
      await api('home',body);
      find('#oa-home-state').textContent = body === 'clear' ? homeMessages.unconfigured : homeMessages.connecting;
      return true;
    } catch(e){tell(homeError,e.message);return false;}
    finally {homeSubmitting = false;buttons.forEach(button=>button.disabled=false);refresh();}
  }
  homeForm.addEventListener('submit',async event=>{
    event.preventDefault();
    const ssid = find('#oa-ssid');
    const key = find('#oa-wifi-key');
    if (await submitHome(JSON.stringify({ssid:ssid.value,password:key.value}))) key.value = '';
  });
  find('#oa-home-clear').addEventListener('click',()=>submitHome('clear'));

  find('#oa-denoise').addEventListener('click',()=>adjust('denoise',state?.denoise?0:1));
  find('#oa-ota-form').addEventListener('submit',async e=>{
    e.preventDefault();
    const file = find('#oa-file').files[0], code = find('#oa-key');
    const status = find('#oa-upgrade-status'), button = find('#oa-ota-form button');
    if (!file || upgrading) return;
    if (file.size < 65536 || file.size > 3145728 || !file.name.endsWith('.bin')) {
      status.textContent='请选择正确的 OTA 应用文件。';return;
    }
    if (!confirm('确认升级控制器？期间会短暂断开，不能断电。')) return;
    upgrading = button.disabled = true;
    status.textContent='正在上传和校验，请保持供电…';
    try {
      const response = await fetch('/api/ota',{method:'POST',headers:{
        'X-OpenAIRMX':'1','X-OTA-Key':code.value.trim(),'Content-Type':'application/octet-stream'
      },body:file});
      if (response.status!==202) throw new Error((await response.text()).slice(0,90) || '升级未完成');
      status.textContent='校验通过，控制器正在重启。稍后自动刷新。';
      setTimeout(()=>location.reload(),12000);
    } catch(err) {
      status.textContent=err.message || '连接中断，请刷新页面核对固件版本。';
      upgrading = button.disabled = false;
    } finally {code.value='';}
  });

  controlState();
  refresh();
  setInterval(refresh,1000);
  setInterval(renderClock,250);
})();
</script>
</body></html>)HTML";
